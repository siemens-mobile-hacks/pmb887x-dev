#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use lib dirname(__FILE__).'/lib';
use List::Util qw(min max);
use Sie::CpuMetadata;
use Sie::Utils;

# Pad control value of the pads that hardware tests read as a pulled-down manual input after reset.
my $GPIO_RESET_DEFAULT = 0xC100;

my %GPIO_DIRECTIONS = (
	I	=> "PMB887X_GPIO_DIR_IN",
	O	=> "PMB887X_GPIO_DIR_OUT",
	IO	=> "PMB887X_GPIO_DIR_IN | PMB887X_GPIO_DIR_OUT",
);

my %GPIO_PULLS = (
	""			=> "PMB887X_GPIO_PULL_NONE",
	pullup		=> "PMB887X_GPIO_PULL_UP",
	pulldown	=> "PMB887X_GPIO_PULL_DOWN",
);

my %ICACHE_SIZES = (
	"8K"	=> 8,
	"16K"	=> 16,
);

die "Usage: $0 CHIPS_SOURCE DSP_CONFIGS_SOURCE\n" if @ARGV != 2;
my ($chips_file, $dsp_configs_file) = @ARGV;

my @chips = grep { $_->{soc}->{icache} } map { Sie::CpuMetadata->new($_) } @{Sie::CpuMetadata::getCpus()};
die "No CPU config describes a QEMU SoC" if !@chips;

my $chips = "#include \"qemu/osdep.h\"\n#include \"chip.h\"\n\n";
$chips .= genChip($_) for @chips;
writeFile($chips_file, tabsToSpaces($chips =~ s/\n+\z/\n/r));

my $dsp_configs = "#include \"qemu/osdep.h\"\n#include \"config.h\"\n#include \"peripheral/regs.h\"\n\n";
$dsp_configs .= genDspConfig($_) for @chips;
$dsp_configs .= "const IfxDspConfig *ifx_dsp_config_find(uint16_t hardware_version) {\n";
$dsp_configs .= "\tswitch (hardware_version) {\n";
for my $cpu_meta (@chips) {
	$dsp_configs .= sprintf("\t\tcase 0x%04X:\n\t\t\treturn &%s_dsp_config;\n", $cpu_meta->dspHardwareVersion(), $cpu_meta->{name});
}
$dsp_configs .= "\t\tdefault:\n\t\t\treturn NULL;\n\t}\n}\n";
writeFile($dsp_configs_file, tabsToSpaces($dsp_configs));

sub writeFile {
	my ($file, $data) = @_;
	open my $fp, ">", $file or die "open($file): $!";
	print $fp $data;
	close $fp;
}

sub socValue {
	my ($cpu_meta, $key, $count) = @_;
	my $value = $cpu_meta->{soc}->{$key};
	die "Missing .$key in $cpu_meta->{name}.cfg" if !$value;
	die "Invalid .$key in $cpu_meta->{name}.cfg" if defined($count) && @$value != $count;
	return $value;
}

sub cString {
	my ($value) = @_;
	return '"'.($value // "").'"';
}

sub parseEndpoint {
	my ($cpu_meta, $endpoint, $realized) = @_;
	die "Invalid endpoint $endpoint in $cpu_meta->{name}.cfg" if $endpoint !~ /^(\w+):([\w-]+)(?:\[(\d+)\])?$/;
	my ($device, $line, $n) = ($1, $2, $3 // 0);
	die "Unknown device $device in $cpu_meta->{name}.cfg" if $device ne "CPU" && !$realized->{$device};
	return ($device, $line, $n);
}

sub genChip {
	my ($cpu_meta) = @_;
	my $cpu = $cpu_meta->{name};
	my $str = "";

	my %wrappers = map { $_->[1] => $_->[0] } @{$cpu_meta->{soc_wiring}->{kernel} // []};
	my @order = getRealizeOrder($cpu_meta, \%wrappers);
	my %realized = map { $_ => 1 } @order;
	for my $kernel_name (sort keys %wrappers) {
		die "$cpu.cfg: .kernel names unknown module $kernel_name" if !$cpu_meta->{modules}->{$kernel_name};
		my $wrapper = $cpu_meta->{modules}->{$wrappers{$kernel_name}};
		my $region = $wrapper->{regions}->{KERNEL};
		die "$cpu.cfg: wrapper $wrapper->{name} has no KERNEL region" if !$region;
		die "$cpu.cfg: kernel $kernel_name is not at the KERNEL region of $wrapper->{name}"
			if $cpu_meta->{modules}->{$kernel_name}->{base} != $wrapper->{base} + $region->{start};
	}

	my @modules;
	for my $name (@order) {
		my $module = $cpu_meta->{modules}->{$name};
		my $var = lc("${cpu}_$module->{name}");

		my @irqs = map { $module->{irqs}->{$_} } grep { exists $module->{irqs}->{$_} } @{$module->{irqs_needed}};
		if (@irqs) {
			$str .= "static const int ${var}_irqs[] = { ".join(", ", @irqs)." };\n\n";
		}

		my @functions;
		for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
			my $gpio = $cpu_meta->gpios()->{$gpio_name};
			for my $alt (@{$gpio->{alt}}) {
				next if $alt->{name} !~ /:/;
				my ($alt_module_name, $line) = split(/:/, $alt->{name});
				my $alt_module = $cpu_meta->{modules}->{$alt_module_name};
				die "Unknown module $alt_module_name" if !$alt_module;
				die "GPIO line $line not found in $alt_module_name" if !grep { $_ eq $line } @{$alt_module->{gpio_lines}};
				next if $alt_module_name ne $module->{name};

				push @functions, [
					cString($line).",",
					$gpio->{id}.",",
					($alt->{id} - 1).",",
					$GPIO_DIRECTIONS{$alt->{flags}}.",",
					$GPIO_PULLS{$alt_module->{gpio_line_pulls}->{$line} // ""},
				];
			}
		}
		if (@functions) {
			$str .= "static const Pmb887xChipGpioFunction ${var}_gpios[] = {\n";
			$str .= printTable(\@functions, "\t{ ", " },");
			$str .= "};\n\n";
		}

		my @dma;
		for my $dma (@{$cpu_meta->{dma}->{$module->{name}} // []}) {
			push @dma, [cString($dma->{channel}).",", $dma->{request}.",", $dma->{sel}];
		}
		if (@dma) {
			$str .= "static const Pmb887xChipDma ${var}_dma[] = {\n";
			$str .= printTable(\@dma, "\t{ ", " },");
			$str .= "};\n\n";
		}

		push @modules, [
			cString($module->{name}).",",
			cString($module->{qemu}).",",
			sprintf("0x%08X,", $module->{id}),
			sprintf("0x%08X,", $module->{base}),
			cString($module->{clock}).",",
			cString($module->{bus}).",",
			cString($wrappers{$name}).",",
			@irqs ? "${var}_irqs," : "NULL,",
			@irqs ? "ARRAY_SIZE(${var}_irqs)," : "0,",
			@functions ? "${var}_gpios," : "NULL,",
			@functions ? "ARRAY_SIZE(${var}_gpios)," : "0,",
			@dma ? "${var}_dma," : "NULL,",
			@dma ? "ARRAY_SIZE(${var}_dma)" : "0",
		];
	}
	$str .= "static const Pmb887xChipModule ${cpu}_modules[] = {\n";
	$str .= printTable(\@modules, "\t{ ", " },");
	$str .= "};\n\n";

	my @pads;
	for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
		my $gpio = $cpu_meta->gpios()->{$gpio_name};
		die "$cpu.cfg: GPIO ids must be contiguous from 0" if $gpio->{id} != @pads;
		push @pads, [cString($gpio_name).",", sprintf("0x%04X", $gpio->{reset} // $GPIO_RESET_DEFAULT)];
	}
	$str .= "static const Pmb887xChipPad ${cpu}_pads[] = {\n";
	$str .= printTable(\@pads, "\t{ ", " },");
	$str .= "};\n\n";

	my @dedicated_pins;
	for my $pin_name (sort keys %{$cpu_meta->dedicatedPins()}) {
		my ($module_name, $line) = split(/:/, $cpu_meta->dedicatedPins()->{$pin_name});
		my $module = $cpu_meta->{modules}->{$module_name};
		die "Unknown module $module_name for pin $pin_name" if !$module;
		die "GPIO line $line not found in $module_name" if !grep { $_ eq $line } @{$module->{gpio_lines}};
		push @dedicated_pins, [cString($pin_name).",", cString($module_name).",", cString($line)];
	}
	$str .= "static const Pmb887xChipDedicatedPin ${cpu}_dedicated_pins[] = {\n";
	$str .= printTable(\@dedicated_pins, "\t{ ", " },");
	$str .= "};\n\n";

	my %irq_names;
	for my $module (values %{$cpu_meta->{modules}}) {
		for my $irq_name (keys %{$module->{irqs}}) {
			$irq_names{$module->{irqs}->{$irq_name}} = $module->{name}.($irq_name ? "_$irq_name" : "");
		}
	}
	my $irq_count = max(keys %irq_names) + 1;
	$str .= "static const char *const ${cpu}_irq_names[] = {\n";
	$str .= join("", map { "\t".cString($irq_names{$_}).",\n" } 0..($irq_count - 1));
	$str .= "};\n\n";

	my @wires;
	for my $kind (qw(connect clock link)) {
		for my $wire (@{$cpu_meta->{soc_wiring}->{$kind} // []}) {
			die "Invalid .$kind in $cpu.cfg: @$wire" if @$wire != 2;
			my ($out_device, $out_line, $out_n) = parseEndpoint($cpu_meta, $wire->[0], \%realized);
			my ($in_device, $in_line, $in_n);
			if ($kind eq "link") {
				($in_device) = parseEndpoint($cpu_meta, "$wire->[1]:-", \%realized);
				($in_line, $in_n) = ("", 0);
			} else {
				($in_device, $in_line, $in_n) = parseEndpoint($cpu_meta, $wire->[1], \%realized);
			}
			push @wires, [
				"PMB887X_CHIP_".uc($kind).",",
				cString($out_device).",", cString($out_line).",", "$out_n,",
				cString($in_device).",", cString($in_line).",", $in_n,
			];
		}
	}
	$str .= "static const Pmb887xChipWire ${cpu}_wires[] = {\n";
	$str .= printTable(\@wires, "\t{ ", " },");
	$str .= "};\n\n";

	my @mmio;
	for my $mmio (@{$cpu_meta->{soc_wiring}->{mmio} // []}) {
		die "Invalid .mmio in $cpu.cfg: @$mmio" if @$mmio != 3 || !$realized{$mmio->[0]};
		push @mmio, [cString($mmio->[0]).",", parseAnyInt($mmio->[1]).",", sprintf("0x%08X", parseAnyInt($mmio->[2]))];
	}
	if (@mmio) {
		$str .= "static const Pmb887xChipMmio ${cpu}_mmio[] = {\n";
		$str .= printTable(\@mmio, "\t{ ", " },");
		$str .= "};\n\n";
	}

	my $icache = $ICACHE_SIZES{socValue($cpu_meta, "icache", 1)->[0]};
	die "Invalid .icache in $cpu.cfg" if !$icache;
	my ($sram_base, $sram_size) = map { parseAnyInt($_) } @{socValue($cpu_meta, "sram", 2)};
	my ($mirror_start, $mirror_end, $mirror_step) = map { parseAnyInt($_) } @{socValue($cpu_meta, "sram_mirrors", 3)};
	my @uid = map { parseAnyInt($_) } @{socValue($cpu_meta, "default_uid", 3)};

	$str .= "const Pmb887xChip ${cpu}_chip = {\n";
	$str .= sprintf("\t.icache_kb = %d,\n", $icache);
	$str .= sprintf("\t.chip_id = 0x%04X,\n", parseAnyInt(socValue($cpu_meta, "chip_id", 1)->[0]));
	$str .= sprintf("\t.default_revision = 0x%02X,\n", parseAnyInt(socValue($cpu_meta, "default_rev", 1)->[0]));
	$str .= sprintf("\t.default_uid = { 0x%08X, 0x%08X, 0x%08X },\n", @uid);
	$str .= sprintf("\t.sram_base = 0x%08X,\n", $sram_base);
	$str .= sprintf("\t.sram_size = 0x%X,\n", $sram_size);
	$str .= sprintf("\t.sram_mirrors_start = 0x%08X,\n", $mirror_start);
	$str .= sprintf("\t.sram_mirrors_end = 0x%08X,\n", $mirror_end);
	$str .= sprintf("\t.sram_mirrors_step = 0x%X,\n", $mirror_step);
	$str .= sprintf("\t.brom_base = 0x%08X,\n", parseAnyInt(socValue($cpu_meta, "brom", 1)->[0]));
	$str .= sprintf("\t.dsp_hardware_version = 0x%04X,\n", $cpu_meta->dspHardwareVersion());
	$str .= "\t.modules = ${cpu}_modules,\n";
	$str .= "\t.modules_count = ARRAY_SIZE(${cpu}_modules),\n";
	$str .= "\t.pads = ${cpu}_pads,\n";
	$str .= "\t.pads_count = ARRAY_SIZE(${cpu}_pads),\n";
	$str .= "\t.dedicated_pins = ${cpu}_dedicated_pins,\n";
	$str .= "\t.dedicated_pins_count = ARRAY_SIZE(${cpu}_dedicated_pins),\n";
	$str .= "\t.irq_names = ${cpu}_irq_names,\n";
	$str .= "\t.irq_names_count = ARRAY_SIZE(${cpu}_irq_names),\n";
	$str .= "\t.wires = ${cpu}_wires,\n";
	$str .= "\t.wires_count = ARRAY_SIZE(${cpu}_wires),\n";
	$str .= "\t.mmio = ".(@mmio ? "${cpu}_mmio" : "NULL").",\n";
	$str .= "\t.mmio_count = ".(@mmio ? "ARRAY_SIZE(${cpu}_mmio)" : "0").",\n";
	$str .= "};\n\n";
	return $str;
}

# A module realizes after the modules whose clocks it reads; a kernel realizes with its wrapper, right after it.
sub getRealizeOrder {
	my ($cpu_meta, $wrappers) = @_;
	my $cpu = $cpu_meta->{name};
	my @names = grep { $cpu_meta->{modules}->{$_}->{qemu} } @{$cpu_meta->getModuleNames()};
	my $unit = sub { $wrappers->{$_[0]} // $_[0] };

	my %prerequisites;
	my $add_prerequisite = sub {
		my ($module, $prerequisite) = map { $unit->($_) } @_;
		$prerequisites{$module}->{$prerequisite} = 1 if $module ne $prerequisite;
	};
	for my $name (@names) {
		$add_prerequisite->($name, "CGU") if $cpu_meta->{modules}->{$name}->{clock};
	}
	for my $wire (@{$cpu_meta->{soc_wiring}->{clock} // []}) {
		my ($out_device) = split(/:/, $wire->[0]);
		my ($in_device) = split(/:/, $wire->[1]);
		$add_prerequisite->($in_device, $out_device) if $out_device ne "CPU";
	}

	my @units = grep { !$wrappers->{$_} } @names;
	my (@order, %placed);
	while (@order < @units) {
		my ($next) = grep {
			my $name = $_;
			!$placed{$name} && !grep { !$placed{$_} } keys %{$prerequisites{$name} // {}}
		} @units;
		die "$cpu.cfg: clock dependencies between modules form a cycle" if !defined($next);
		$placed{$next} = 1;
		push @order, $next;
	}
	return map { my $name = $_; ($name, grep { ($wrappers->{$_} // "") eq $name } @names) } @order;
}

sub getDspMemory {
	my ($cpu_meta, $space, $name) = @_;
	my @matches = grep { $_->{space} eq $space && $_->{name} eq $name } @{$cpu_meta->dspMemory()};
	die "Missing $cpu_meta->{name} DSP $space:$name memory" if @matches != 1;
	return $matches[0];
}

sub getDspPages {
	my ($cpu_meta, $space, $prefix) = @_;
	my @pages = grep { $_->{space} eq $space && $_->{name} =~ /^\Q$prefix\E\d+$/ } @{$cpu_meta->dspMemory()};
	@pages = sort { $a->{page} <=> $b->{page} } @pages;
	for (my $i = 0; $i < @pages; $i++) {
		die "Invalid $cpu_meta->{name} DSP $space:$prefix page index" if $pages[$i]->{page} != $i;
	}
	return @pages;
}

sub getDspPeripheralMemory {
	my ($cpu_meta, $module) = @_;
	my @names = ($module->{name}."_RAM", $module->{base_name}."_RAM");
	push @names, "DEMODULATOR_RAM" if $module->{definition} eq "BASEBAND";

	for my $name (@names) {
		my @matches = grep { $_->{space} eq "D" && $_->{name} eq $name } @{$cpu_meta->dspMemory()};
		return $matches[0] if @matches == 1;
	}
	return undef;
}

sub getPageMask {
	my ($count) = @_;
	my $mask = 0;
	$mask = ($mask << 1) | 1 while $mask + 1 < $count;
	return $mask;
}

sub genDspConfig {
	my ($cpu_meta) = @_;

	my $cpu = $cpu_meta->{name};
	my $program_rom = getDspMemory($cpu_meta, "P", "PROM_FIXED");
	my $shared_ram = getDspMemory($cpu_meta, "D", "SHARED_RAM");
	getDspMemory($cpu_meta, "D", "DEMODULATOR_RAM");
	my $y_ram = getDspMemory($cpu_meta, "D", "YRAM");
	my @program_pages = getDspPages($cpu_meta, "P", "PROM_PAGE");
	my @data_pages = getDspPages($cpu_meta, "D", "DROM_PAGE");
	die "Missing $cpu DSP ROM version" if !defined($cpu_meta->dspRomVersion());
	die "Missing $cpu DSP hardware version" if !defined($cpu_meta->dspHardwareVersion());
	die "Missing $cpu DSP ROM pages" if !@program_pages || !@data_pages;
	# A CPU without a fixed data ROM pages its whole data ROM window.
	my ($data_fixed) = grep { $_->{space} eq "D" && $_->{name} eq "DROM_FIXED" } @{$cpu_meta->dspMemory()};
	my $data_rom_base = $data_fixed ? $data_fixed->{base} : $data_pages[0]->{base};

	my $page_mask = getPageMask(max(scalar(@program_pages), scalar(@data_pages)));
	my $program_page_shift = 0;
	my $mask = $page_mask;
	while ($mask != 0) {
		$program_page_shift++;
		$mask >>= 1;
	}

	my @modules = values %{$cpu_meta->dspModules()};
	die "Missing $cpu DSP modules" if !@modules;
	my $mmio_base = min(map { $_->{base} } @modules);
	my $mmio_end = max(map { $_->{base} + $_->{size} } @modules);
	die "Invalid $cpu DSP interrupt module base" if $cpu_meta->dspModules()->{INT}->{base} != $mmio_base;
	$mmio_end = ($mmio_end + 0xFF) & ~0xFF;

	my $str = "static const IfxDspPeripheralConfig ${cpu}_dsp_peripherals[] = {\n";
	for my $module (sort { $a->{base} <=> $b->{base} } @modules) {
		my $memory = getDspPeripheralMemory($cpu_meta, $module);

		# Version and numeric suffixes select register layouts, not QEMU peripheral implementations.
		my $type = $module->{definition};
		my $version = $type =~ s/v([0-9]+)$// ? $1 : 0;
		$type =~ s/_[0-9]+$//;

		$str .= "\t{\n";
		$str .= "\t\t.name = \"$module->{name}\",\n";
		$str .= "\t\t.type = IFX_DSP_PERIPHERAL_$type,\n";
		$str .= "\t\t.version = $version,\n" if $version;
		$str .= sprintf("\t\t.base = 0x%04X,\n", $module->{base});
		$str .= sprintf("\t\t.size = 0x%04X,\n", $module->{size});
		$str .= sprintf("\t\t.ram_base = 0x%04X,\n", $memory ? $memory->{base} : 0);
		$str .= sprintf("\t\t.ram_size = 0x%04X,\n", $memory ? $memory->{size} : 0);
		$str .= "\t\t.regs = &ifx_dsp_".lc($module->{definition})."_debug_regs,\n";
		$str .= "\t},\n";
	}
	$str .= "};\n\n";

	$str .= "static const IfxDspConfig ${cpu}_dsp_config = {\n";
	$str .= "\t.name = \"$cpu\",\n";
	$str .= sprintf("\t.default_rom_version = 0x%04X,\n", $cpu_meta->dspRomVersion());
	$str .= sprintf("\t.hardware_version = 0x%04X,\n", $cpu_meta->dspHardwareVersion());
	$str .= sprintf("\t.page_field_mask = 0x%04X,\n", $page_mask);
	$str .= sprintf("\t.program_page_shift = %u,\n", $program_page_shift);
	$str .= sprintf("\t.program_rom_base = 0x%04X,\n", $program_rom->{base});
	$str .= sprintf("\t.program_bank_base = 0x%04X,\n", $program_pages[0]->{base});
	$str .= sprintf("\t.program_bank_count = %u,\n", scalar(@program_pages));
	$str .= sprintf("\t.data_rom_base = 0x%04X,\n", $data_rom_base);
	$str .= sprintf("\t.data_bank_base = 0x%04X,\n", $data_pages[0]->{base});
	$str .= sprintf("\t.data_bank_count = %u,\n", scalar(@data_pages));
	$str .= sprintf("\t.shared_base = 0x%04X,\n", $shared_ram->{base});
	$str .= sprintf("\t.shared_size = 0x%04X,\n", $shared_ram->{size});
	$str .= sprintf("\t.y_space_base = 0x%04X,\n", $y_ram->{base});
	$str .= sprintf("\t.mmio_base = 0x%04X,\n", $mmio_base);
	$str .= sprintf("\t.mmio_size = 0x%04X,\n", $mmio_end - $mmio_base);
	$str .= "\t.peripherals = ${cpu}_dsp_peripherals,\n";
	$str .= "\t.peripheral_count = ARRAY_SIZE(${cpu}_dsp_peripherals),\n";
	$str .= "};\n\n";
	return $str;
}

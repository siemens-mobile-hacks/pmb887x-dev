package Sie::CpuMetadata;

use warnings;
use strict;
use File::Basename;
use Data::Dumper;
use Storable qw(dclone);
use List::Util qw(min max);
use Sie::Utils;

my %warned_unmapped_balls;

sub new {
	my ($class, $cpu) = @_;
	
	my $self = bless {
		modules => {},
		dsp_memory => [],
		dsp_modules => {},
		gpios => {},
		pinouts => {},
		dedicated_pins => {},
		dma => {},
		monitor_signals => [],
		soc => {},
		soc_wiring => {},
	} => $class;
	
	$self->{common} = $self->loadCommonRegs();
	
	$self->loadCPU($cpu);
	
	return $self;
}

sub gpios {
	my ($self) = @_;
	return $self->{gpios};
}

sub dedicatedPins {
	my ($self) = @_;
	return $self->{dedicated_pins};
}

sub dspMemory {
	my ($self) = @_;
	return $self->{dsp_memory};
}

sub dspModules {
	my ($self) = @_;
	return $self->{dsp_modules};
}

sub dspRomVersion {
	my ($self) = @_;
	return $self->{dsp_rom_version};
}

sub dspHardwareVersion {
	my ($self) = @_;
	return $self->{dsp_hardware_version};
}

sub monitorSignals {
	my ($self) = @_;
	return $self->{monitor_signals};
}

sub getCpus {
	my $path = getDataDir();
	opendir my $fp, $path or die "opendir($path): $!";
	my @files = readdir $fp;
	closedir $fp;
	
	my $cpus = [];
	for my $file (sort { $b cmp $a } @files) {
		next if !-f $path."/".$file;
		next if $file !~ /^pmb.*?\.cfg$/i;
		$file =~ s/\.cfg$//gi;
		push @$cpus, $file;
	}
	return $cpus;
}

sub setGpios {
	my ($self, $gpio_map) = @_;
	
	for my $gpio_cpu (keys %$gpio_map) {
		my $gpio_board = $gpio_map->{$gpio_cpu};
		
		next if $gpio_board eq $gpio_cpu;
		
		if (exists $self->{gpios}->{$gpio_cpu}) {
			$self->{gpios}->{$gpio_cpu}->{alias} = $gpio_board->{name};
			$self->{gpios}->{$gpio_cpu}->{mode} = $gpio_board->{mode};
			$self->{gpios}->{$gpio_cpu}->{value} = $gpio_board->{value};
		}
	}
}

sub buildRegIndex {
	my ($self) = @_;
	
	$self->{id2irq} = {};
	$self->{addr2reg} = {};
	$self->{regions} = [];
	
	for my $module (values %{$self->{modules}}) {
		my $alt_names = {};
		if ($module->{name} eq "GPIO") {
			for my $gpio_name (keys %{$self->gpios()}) {
				my $gpio = $self->gpios()->{$gpio_name};
				my $gpio_addr = $module->{regs}->{PIN}->{start} + ($gpio->{id} * $module->{regs}->{PIN}->{step});
				$alt_names->{$gpio_addr} = "GPIO_PIN".$gpio->{id}."_".($gpio->{alias} ? $gpio->{name}."_".$gpio->{alias} : $gpio->{name});
			}
		}
		
		if ($module->{name} eq "VIC") {
			for my $id (@{$self->getModuleNames()}) {
				my $other_module = $self->{modules}->{$id};
				for my $irq_name (keys %{$other_module->{irqs}}) {
					my $irq_num = $other_module->{irqs}->{$irq_name};
					my $irq_con_addr = $module->{regs}->{CON}->{start} + ($irq_num * $module->{regs}->{CON}->{step});
					$alt_names->{$irq_con_addr} = "IRQ_CON".$irq_num."_".$other_module->{name}.($irq_name ? "_".$irq_name : "");
				}
			}
		}
		
		for my $irq_name (keys %{$module->{irqs}}) {
			$self->{id2irq}->{$module->{irqs}->{$irq_name}} = $module->{name}.($irq_name ? "_".$irq_name : "");
		}
		
		for my $reg (values %{$module->{regs}}) {
			if ($reg->{start} != $reg->{end}) {
				my $index = 0;
				for (my $i = $reg->{start}; $i <= $reg->{end}; $i += $reg->{step}) {
					my $reg_name = sprintf("%s_%s%d", $module->{name}, $reg->{name}, $index);
					$reg_name = $alt_names->{$i} if (exists $alt_names->{$i});
					
					$self->{addr2reg}->{$module->{base} + $i} = {
						name		=> $reg_name,
						fields		=> $reg->{fields}
					};
					$index++;
				}
			} else {
				$self->{addr2reg}->{$module->{base} + $reg->{start}} = {
					name		=> sprintf("%s_%s", $module->{name}, $reg->{name}),
					fields		=> $reg->{fields}
				};
			}
		}

		for my $region (values %{$module->{regions}}) {
			push @{$self->{regions}}, {
				name	=> $module->{name}."_".$region->{name},
				start	=> $module->{base} + $region->{start},
				end		=> $module->{base} + $region->{end},
			};
		}
	}
}

sub dumpReg {
	my ($self, $addr, $value) = @_;
	
	$self->buildRegIndex() if !$self->{addr2reg};
	
	if (exists $self->{addr2reg}->{$addr}) {
		my $reg = $self->{addr2reg}->{$addr};
		
		my @bitmap;
		
		if (%{$reg->{fields}}) {
			my $known = 0;
			for my $field (sort { $a->{start} <=> $b->{start} } values %{$reg->{fields}}) {
				$known |= $field->{mask};
				
				my $val = ($value & $field->{mask}) >> $field->{start};
				if ($field->{size} == 1 && !exists $field->{value2name}->{$val}) {
					if (($value & $field->{mask})) {
						push @bitmap, $field->{name};
					}
				} else {
					if (exists $field->{value2name}->{$val}) {
						push @bitmap, $field->{name}."(".$field->{value2name}->{$val}.")";
					} else {
						push @bitmap, $field->{name}."(".sprintf("0x%02X", $val).")";
					}
				}
			}
			
			my $unknown = ($value & ~$known);
			if ($unknown) {
				for (my $i = 0; $i < 32; $i++) {
					if (($unknown & (1 << $i))) {
						push @bitmap, "UNK_$i";
					}
				}
			}
		} elsif ($reg->{name} eq "VIC_IRQ_CURRENT" || $reg->{name} eq "VIC_FIQ_CURRENT") {
			if (exists $self->{id2irq}->{$value}) {
				push @bitmap, "NUM(".sprintf("0x%02X", $value).")=".$self->{id2irq}->{$value};
			} else {
				push @bitmap, "NUM(".sprintf("0x%02X", $value).")";
			}
		}
		
		return "(".$reg->{name}.")".(@bitmap ? ": ".join(" | ", @bitmap) : "");
	} else {
		for my $region (@{$self->{regions}}) {
			if ($addr >= $region->{start} && $addr < $region->{end}) {
				my $offset = $addr - $region->{start};
				return "(".$region->{name}.($offset ? sprintf("+0x%X", $offset) : "").")";
			}
		}

		for my $module (values %{$self->{modules}}) {
			if ($addr >= $module->{base} && $addr <= $module->{base} + $module->{size}) {
				return "(".$module->{name}."_*)";
				last;
			}
		}
	}
	
	return undef;
}

sub loadPinout {
	my ($self, $package) = @_;
	die "Duplicate pinout: $package" if exists $self->{pinouts}->{$package};
	my $file = getDataDir()."/pinout/$self->{name}-$package.cfg";
	open my $fp, "<", $file or die "open($file): $!";

	my %rows;
	my %balls;
	my %pinout;
	my $group;
	while (my $line = <$fp>) {
		next if $line =~ /^\s*(?:\/\/|#|$)/;
		if ($line =~ /^\.row\s+([A-Z]+)\s+([X.]+)\s*$/) {
			die "$file:$.: duplicate row $1" if exists $rows{$1};
			$rows{$1} = $2;
			next;
		}

		if ($line =~ /^\.group\s+([A-Z][A-Z0-9_]*)\s*$/) {
			$group = $1;
			next;
		}

		my ($name, $ball, $row, $column, $gpio_optional) =
			$line =~ /^\.ball\s+([\w:\[\]-]+)\s+(([A-Z]+)([1-9][0-9]*))(?:\s+(-))?\s*$/;
		die "$file:$.: invalid pinout entry: $line" unless defined $ball;
		die "$file:$.: invalid ball $ball for $name" unless exists $rows{$row}
			&& $column <= length($rows{$row}) && substr($rows{$row}, $column - 1, 1) eq "X";
		die "$file:$.: duplicate ball $ball for $balls{$ball} and $name" if exists $balls{$ball};
		die "$file:$.: missing group for $name" unless defined $group;
		my $pin = $pinout{$name} //= {group => $group, balls => []};
		die "$file:$.: conflicting groups for $name: $pin->{group} and $group" if $pin->{group} ne $group;
		$balls{$ball} = $name;
		push @{$pin->{balls}}, $ball;

		my $gpio = $self->{gpios}->{$name};
		if ($gpio) {
			$gpio->{group} //= $group;
			die "$file:$.: conflicting GPIO groups for $name" if $gpio->{group} ne $group;
		} elsif (!$gpio_optional && !$warned_unmapped_balls{$file}{$name}++) {
			warn "$file:$.: warning: no matching GPIO for $name ($ball)\n";
		}
	}
	close $fp;
	$self->{pinouts}->{$package} = \%pinout;
}

sub gpioAltGroup {
	my ($module, $signal) = @_;
	return "USART" if $module =~ /^USART\d+$/;
	return "CAPCOM" if $module =~ /^CAPCOM\d+$/;
	return "I2S" if $module eq "DSP" && $signal =~ /^I2S\d+_/;
	return "CLOCK" if $module eq "CGU" && $signal =~ /^CLK/;
	return "DEBUG" if $module eq "GPIO" && $signal =~ /^MON/;
	return "RF" if $module eq "TPU" && $signal =~ /^RF/;
	return "EXTI" if $module eq "SCU" && $signal =~ /^EXTI/;
	return $module;
}

sub loadCPU {
	my ($self, $cpu) = @_;
	
	if ($cpu eq "generic") {
		$self->{name} = $cpu;
		$self->{available_modules} = [];
		return;
	}
	
	my $file = getDataDir().'/'.$cpu.'.cfg';
	my @packages;
	
	$self->{name} = $cpu;
	$self->{available_modules} = [];
	$self->{available_dsp_modules} = [];
	
	open my $fp, "<$file" or die("open($file): $!");
	while (my $line = <$fp>) {
		next if $line =~ /^\s*(\/\/|#)/;
		
		# Replace comments
		$line =~ s/\/\*.*?\*\///sig;
		
		# Normalize spaces
		$line =~ s/[\t]+/\t/g;
		$line =~ s/^\s+|\s+$//g;
		
		next if !length($line);
		
		if ($line =~ /^\.dsp_rom_version/) {
			my ($key, $version) = split("\t", $line);
			die "Invalid DSP ROM version: $line" if !defined($version);
			$self->{dsp_rom_version} = parseAnyInt($version);
		} elsif ($line =~ /^\.dsp_hardware_version/) {
			my ($key, $version) = split("\t", $line);
			die "Invalid DSP hardware version: $line" if !defined($version);
			$self->{dsp_hardware_version} = parseAnyInt($version);
		} elsif ($line =~ /^\.dsp_memory/) {
			my ($key, $space, $name, $base, $size, $type, $page) = split("\t", $line);
			die "Invalid DSP memory: $line" if !defined($page);
			push @{$self->{dsp_memory}}, {
				space		=> $space,
				name		=> $name,
				base		=> parseAnyInt($base),
				size		=> parseAnyInt($size),
				type		=> $type,
				page		=> $page eq '-' ? undef : parseAnyInt($page),
			};
		} elsif ($line =~ /^\.dsp_module/) {
			my ($key, $name, $base, $definition) = split("\t", $line);
			die "Invalid DSP module: $line" if !defined($definition);
			push @{$self->{available_dsp_modules}}, {
				name		=> $name,
				base		=> parseAnyInt($base),
				definition	=> $definition,
			};
		} elsif ($line =~ /^\.(icache|chip_id|default_rev|default_uid|sram|sram_mirrors|brom|brom_mirror|realize)\s+(.+)$/) {
			die "Duplicate .$1: $line" if exists $self->{soc}->{$1};
			$self->{soc}->{$1} = [split(/\s+/, $2)];
		} elsif ($line =~ /^\.(connect|clock|link|mmio)\s+(.+)$/) {
			push @{$self->{soc_wiring}->{$1}}, [split(/\s+/, $2)];
		} elsif ($line =~ /^\.irq_count/) {
			my ($key, $count) = split("\t", $line);
			$self->{irq_count} = parseAnyInt($count);
		} elsif ($line =~ /^\.dma/) {
			my ($key, $module, $channel, $bus, $request, $sel) = split("\t", $line);
			push @{$self->{dma}->{$module}}, {
				channel	=> $channel,
				bus		=> $bus,
				request	=> parseAnyInt($request),
				sel	=> parseAnyInt($sel)
			};
		} elsif ($line =~ /^\.signal/) {
			my ($key, $block, $subgroup, $name, $value) = split(/\t+/, $line);
			die "Invalid monitor signal: $line" if !defined($value);
			push @{$self->{monitor_signals}}, {
				block		=> $block,
				subgroup	=> $subgroup,
				name		=> $name,
				value		=> parseAnyInt($value),
			};
		} elsif ($line =~ /^\.pinout\b/) {
			die "Invalid pinout: $line" unless $line =~ /^\.pinout\s+([a-z0-9-]+)$/;
			push @packages, $1;
		} elsif ($line =~ /^\.dedicated_pin\b/) {
			die "Invalid dedicated pin: $line" unless $line =~ /^\.dedicated_pin\s+(\w+)\s+(\w+:\w+)\s*$/;
			$self->{dedicated_pins}->{$1} = $2;
		} elsif ($line =~ /^\.gpio/) {
			my ($key, $name, $id, $alt_list) = split("\t", $line);
			$self->{gpios}->{$name} = {
				id		=> parseAnyInt($id),
				name	=> $name,
				reset	=> undef,
				group	=> undef,
				alias	=> undef,
				mode	=> "none",
				value	=> undef,
				alt		=> [{id => 0, group => "GPIO", name => "GPIO", flags => "IO"}]
			};
			
			if ($alt_list) {
				for my $alt (split(/\s*,\s*/, $alt_list)) {
					if ($alt =~ /^RESET=(0x[0-9A-F]+)$/i) {
						my $reset = $1;
						$self->{gpios}->{$name}->{reset} = parseAnyInt($reset);
					} elsif ($alt =~ /^ALT(\d+)_(I|O|IO)S=(\w+):(\w+)$/i) {
						push @{$self->{gpios}->{$name}->{alt}}, {
							id		=> int($1) + 1,
							group	=> gpioAltGroup($3, $4),
							name	=> "$3:$4",
							flags	=> $2
						};
					} else {
						die "Invalid ALT: $alt";
					}
				}
			}
		} else {
			my ($name, $addr, $type, $id, $clock, $bus, $irqs) = split("\t", $line);
			
			push @{$self->{available_modules}}, {
				id		=> parseAnyInt($id),
				type	=> $type,
				base	=> parseAnyInt($addr),
				name	=> $name,
				clock	=> $clock eq "-" ? undef : $clock,
				bus		=> $bus eq "-" ? undef : $bus,
				irqs	=> $irqs ? [split(/\s*,\s*/, $irqs)] : []
			};
		}
	}
	close $fp;
	
	$self->loadPinout($_) for @packages;
	$_->{group} //= "GPIO" for values %{$self->{gpios}};
	$self->loadModules();
	$self->loadDspModules();
}

sub loadDspModules {
	my ($self) = @_;
	my $path = getDataDir().'/dsp';

	for my $def (@{$self->{available_dsp_modules}}) {
		die "Invalid DSP module definition: $def->{definition}"
			if $def->{definition} !~ /^[A-Z][A-Z0-9_]*(?:v[0-9]+)?$/;
		die "Duplicate DSP module: $def->{name}" if exists $self->{dsp_modules}->{$def->{name}};

		my $module = $self->parseModule("$path/$def->{definition}.cfg", 0, 1);
		$module->{base_name} = $module->{name};
		$module->{base} = $def->{base};
		$module->{name} = $def->{name};
		$module->{definition} = $def->{definition};
		$self->{dsp_modules}->{$def->{name}} = $module;
	}
}

sub findModuleDef {
	my ($self, $def, $module) = @_;
	
	return 0 if $def->{type} ne $module->{type};
	
	if ($def->{type} eq 'MODULE') {
		return 1 if grep { $def->{id} == $_ } @{$module->{ids}};
		return 0;
	} elsif ($def->{type} eq 'AMBA') {
		return ($def->{id} & 0xFFF) == $module->{id};
	} elsif ($def->{type} eq 'NATIVE') {
		return $def->{id} == $module->{id};
	} else {
		die "Invalid type: ".$def->{type};
	}
	
	return 0;
}

sub getModuleNames {
	my ($self) = @_;
	return [sort { $self->{modules}->{$a}->{base} <=> $self->{modules}->{$b}->{base} } keys %{$self->{modules}}];
}

sub getAllModules {
	my ($self) = @_;
	
	my $path = getDataDir().'/modules';
	opendir my $fp, $path or die "opendir($path): $!";
	my @files = readdir $fp;
	closedir $fp;
	
	my $modules = [];
	for my $file (sort @files) {
		next if !-f "$path/$file";
		
		my $module = $self->parseModule("$path/$file");
		push @$modules, $module;
	}
	
	return $modules;
}

sub getAllPeripherals {
	my ($self) = @_;

	my $path = getDataDir().'/peripheral';
	my @dirs = ($path);
	my @files;
	while (my $dir = shift @dirs) {
		opendir my $fp, $dir or die "opendir($dir): $!";
		my @entries = sort readdir $fp;
		closedir $fp;

		for my $file (@entries) {
			next if $file eq '.' || $file eq '..';

			my $file_path = "$dir/$file";
			if (-d $file_path) {
				push @dirs, $file_path;
			} elsif (-f $file_path && $file =~ /\.cfg$/i) {
				push @files, $file_path;
			}
		}
	}

	my $peripherals = [];
	my %ids;
	for my $file_path (sort { basename($a) cmp basename($b) || $a cmp $b } @files) {
		my $file = basename($file_path);
		die "Invalid peripheral file name: $file" if $file !~ /^([A-Z][A-Z0-9_]*)\.cfg$/;

		my $id = $1;
		die "Duplicate peripheral ID: $id" if $ids{$id}++;

		my $peripheral = $self->parseModule($file_path);
		die "Invalid peripheral name in $file" if !defined $peripheral->{name} || $peripheral->{name} !~ /^[a-z][a-z0-9_]*$/;
		$peripheral->{id} = $id;
		($peripheral->{relative_path} = $file_path) =~ s/^\Q$path\/\E//;
		push @$peripherals, $peripheral;
	}

	return $peripherals;
}

sub loadModules {
	my ($self) = @_;
	
	return if ($self->{name} eq "generic");
	
	my $path = getDataDir().'/modules';
	opendir my $fp, $path or die "opendir($path): $!";
	my @files = readdir $fp;
	closedir $fp;
	
	my $uniq_modules_ids = {};

	for my $file (sort { $b cmp $a } @files) {
		next if !-f "$path/$file";
		
		my $module = $self->parseModule("$path/$file");
		
		for my $id (@{$module->{ids}}) {
			die sprintf("Module %s:%08X already defined", $module->{type}, $id)
				if exists $uniq_modules_ids->{$module->{type}.":$id"};
			$uniq_modules_ids->{$module->{type}.":".$id} = 1;
		}
		
		for my $def (@{$self->{available_modules}}) {
			if ($self->findModuleDef($def, $module)) {
				my $new_module = dclone($module);
				$new_module->{id} = $def->{id};
				$new_module->{base_name} = $new_module->{name};
				$new_module->{base} = $def->{base};
				$new_module->{name} = $def->{name};
				$new_module->{clock} = $def->{clock};
				$new_module->{bus} = $def->{bus};
				
				if (@{$def->{irqs}} && $def->{irqs}->[0] ne "-") {
					if (scalar(@{$def->{irqs}}) != scalar(@{$new_module->{irqs_needed}})) {
						die sprintf("Module %s required %d irqs, but specified %d", $def->{name}, scalar(@{$new_module->{irqs_needed}}), scalar(@{$def->{irqs}}));
					}
					
					my $irq_num = 0;
					for my $irq (@{$def->{irqs}}) {
						if ($irq ne "-") {
							die sprintf("Module %s has a connected irq after an unconnected one", $def->{name})
								if $irq_num != scalar(keys %{$new_module->{irqs}});
							$new_module->{irqs}->{$new_module->{irqs_needed}->[$irq_num]} = $irq;
						}
						$irq_num++;
					}
				}

				$self->{modules}->{$def->{name}} = $new_module;
			}
		}
	}
}

sub loadCommonRegs {
	my ($self) = @_;
	my $tmp_module = $self->parseModule(getDataDir()."/common_regs.cfg", 1);
	return $tmp_module->{regs};
}

sub parseModule {
	my ($self, $file, $is_common_data, $register_size) = @_;
	$register_size = 4 if !defined($register_size);
	
	my $module = {
		ids			=> [],
		type		=> 'MODULE',
		qemu		=> undef,
		regs		=> {},
		regions		=> {},
		size		=> 0,
		irqs		=> {},
		irqs_needed	=> [],
		gpio_lines	=> [],
	};
	
	my $current_field;
	my $current_reg;
	
	my $default_enum_format = '{reg}_{field}_{value}';
	my $default_field_format = '{reg}_{field}';
	
	my $current_enum_format = $default_enum_format;
	my $current_field_format = $default_field_format;
	
	my $n = 0;
	
	open my $fp, "<$file" or die("open($file): $!");
	while (my $line = <$fp>) {
		next if $line =~ /^\s*(\/\/|#)/;
		
		# Replace comments
		$line =~ s/\/\*.*?\*\///sig;
		
		my $level = -1;
		$level = length($1) if ($line =~ /^([\t]*)/);
		
		# Normalize spaces
		$line =~ s/[\t]+/\t/g;
		$line =~ s/^\s+|\s+$//g;
		
		next if !length($line);
		
		if ($level == 0) {
			if ($line =~ /^\.([\w\d_-]+)\s*(.*?)?$/i) {
				my $key = $1;
				my $value = $2;
				
				die "Unexpected .$key in common data" if $is_common_data;
				
				if ($key eq 'field_format') {
					$current_field_format = $value;
				} elsif ($key eq 'enum_format') {
					$current_enum_format = $value;
				} elsif ($key eq 'region') {
					my @parts = split(/\s+/, $value);
					die "Invalid region: '$line'" if @parts < 3 || @parts > 4;
					my ($name, $start, $end, $element_size) = @parts;
					die "Invalid region name: '$line'" if $name !~ /^[A-Z][A-Z0-9_]*$/;

					$start = parseAnyInt($start);
					$end = parseAnyInt($end);
					die "Invalid region bounds: '$line'" if $start >= $end;

					if (defined($element_size)) {
						$element_size = parseAnyInt($element_size);
						die "Invalid region element size: '$line'"
							if $element_size != 1 && $element_size != 2 && $element_size != 4;
						die "Unaligned region: '$line'"
							if ($start % $element_size) != 0 || (($end - $start) % $element_size) != 0;
					}

					die "Duplicate region: $name" if exists $module->{regions}->{$name};
					for my $region (values %{$module->{regions}}) {
						die "Overlapping region: '$line'" if $start < $region->{end} && $end > $region->{start};
					}
					$module->{regions}->{$name} = {
						name			=> $name,
						start			=> $start,
						end				=> $end,
						size			=> $end - $start,
						element_size	=> $element_size,
					};
				} elsif ($key eq 'irq') {
					push @{$module->{irqs_needed}}, $value || "";
				} elsif ($key eq 'gpio') {
					my ($gpio_line, $gpio_pull) = split(/\s+/, $value || "");
					die("Invalid GPIO line pull: '$line'") if defined($gpio_pull) && $gpio_pull !~ /^(pullup|pulldown)$/;
					push @{$module->{gpio_lines}}, $gpio_line;
					$module->{gpio_line_pulls}->{$gpio_line} = $gpio_pull if defined($gpio_pull);
				} else {
					if ($key eq "type" || $key eq "name" || $key eq "descr" || $key eq "qemu" || $key eq "qemu_dir" || $key eq "qemu_file") {
						$module->{$key} = $value;
					} elsif ($key eq "id") {
						$module->{ids} = [map { parseAnyInt($_) } split(/\s*,\s*/, $value)];
					} elsif ($key eq "size" || $key eq "multi" || $key eq "addr") {
						$module->{$key} = parseAnyInt($value);
					} else {
						die("Invalid: '$line'");
					}
				}
			} elsif ($line !~ /^\./) {
				my ($name, $addr, $step, $descr);
				my ($start, $end);
				
				if ($is_common_data) {
					($name, $descr) = split("\t", $line);
					$start = $n++;
				} else {
					($name, $addr, $step, $descr) = split("\t", $line);
					($start, $end) = split("-", $addr);
					
					if (!$end) {
						$descr = $step;
						$step = undef;
					}
				}
				
				$current_reg = {
					name			=> $name,
					start			=> parseAnyInt($start),
					end				=> parseAnyInt($end || $start),
					step			=> $end ? parseAnyInt($step || 4) : 0,
					descr			=> $descr,
					fields			=> {},
					enum_format		=> $current_enum_format,
					field_format	=> $current_field_format
				};
				
				$module->{size} = max($module->{size}, $current_reg->{end} + $register_size);
				
				$module->{regs}->{$name} = $current_reg;
				
				$current_enum_format = $default_enum_format;
				$current_field_format = $default_field_format;
			} else {
				die("Invalid: '$line'");
			}
		} elsif ($level == 1) {
			my ($name, $start, $size, $descr) = split("\t", $line);
			
			die("Invalid: '$line'") if !$current_reg;
			
			if ($name =~ /^\*(.*?)$/) {
				my $ref = $1;
				
				die "Unknown reference to common_regs.cfg:$name" if !exists $self->{common}->{$ref};
				
				for my $k (keys %{$self->{common}->{$ref}->{fields}}) {
					$current_reg->{fields}->{$k} = dclone($self->{common}->{$ref}->{fields}->{$k});
				}
				
				$current_reg->{common} = $ref;
				
				$current_reg->{descr} = $self->{common}->{$ref}->{descr} if !$current_reg->{descr};
				
				next;
			}
			
			$current_field = {
				name		=> $name,
				start		=> parseAnyInt($start),
				size		=> parseAnyInt($size),
				descr		=> $descr || "",
				values		=> {},
				value2name	=> {},
				value2descr	=> {},
			};
			
			$current_field->{mask} = ((1 << $current_field->{size}) - 1) << $current_field->{start};
			
			$current_reg->{fields}->{$name} = $current_field;
		} elsif ($level == 2) {
			my ($enum, $descr) = split("\t", $line);
			my ($name, $value) = split("=", $enum);
			
			die("Invalid: '$line'") if !$current_field;
			
			$current_field->{values}->{$name} = parseAnyInt($value);
			$current_field->{value2name}->{parseAnyInt($value)} = $name;
			$current_field->{value2descr}->{parseAnyInt($value)} = $descr;
		} else {
			die("Invalid: '$line' [level=$level]");
		}
	}
	close $fp;
	
	if ($module->{type} ne "MODULE") {
		die Dumper($module) if scalar(@{$module->{ids}}) != 1;
		$module->{id} = $module->{ids}->[0];
	}

	return $module;
}

1;

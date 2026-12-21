#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use lib dirname(__FILE__).'/lib';
use Data::Dumper;
use List::Util qw(min max);
use Sie::CpuMetadata;
use Sie::BoardMetadata;
use Sie::Utils;

my %COMMON_REGS_HEADERS = (
	MOD		=> "hw/ifx/mod-regs.h",
	AMBA	=> "hw/amba/primecell-regs.h",
);

if (@ARGV) {
	die "Usage: $0 [--peripherals QEMU_ROOT | --modules QEMU_ROOT]\n" if @ARGV != 2;
	if ($ARGV[0] eq "--peripherals") {
		genPeripheralHeaders($ARGV[1]);
	} elsif ($ARGV[0] eq "--modules") {
		genModuleHeaders($ARGV[1]);
	} else {
		die "Unknown mode: $ARGV[0]\n";
	}
	exit;
}

my $str = "#pragma once\n\n";

my $cpu_id = 0;
for my $cpu (@{Sie::CpuMetadata::getCpus()}) {
	my $cpu_meta = Sie::CpuMetadata->new($cpu);
	$str .= genCpuHeader($cpu_meta, $cpu_id);
	$cpu_id++;
}

print $str;

sub genModuleHeaders {
	my ($qemu_root) = @_;
	my $cpu_meta = Sie::CpuMetadata->new("generic");

	for my $group (sort keys %COMMON_REGS_HEADERS) {
		my %regs = map { $_ => $cpu_meta->{common}->{$_} } grep { /^${group}_/ } keys %{$cpu_meta->{common}};
		my $str = "#pragma once\n\n".getCommonRegsHeader($cpu_meta, \%regs);
		$str =~ s/\s+\z/\n/;
		writeFile("$qemu_root/include/$COMMON_REGS_HEADERS{$group}", tabsToSpaces($str));
	}

	for my $module (@{$cpu_meta->getAllModules()}) {
		die "Module $module->{name} has no .qemu_dir" if $module->{qemu} && !$module->{qemu_dir};
		next if !$module->{qemu_dir};

		my %groups = map { (split(/_/, $_->{common}))[0] => 1 } grep { $_->{common} } values %{$module->{regs}};
		my $str = "#pragma once\n\n#include \"qemu/debug-regs.h\"\n";
		for my $group (sort keys %groups) {
			die "Unknown common register group $group" if !exists $COMMON_REGS_HEADERS{$group};
			$str .= "#include \"$COMMON_REGS_HEADERS{$group}\"\n";
		}
		my $body = genModuleHeader($cpu_meta, $module);
		$body =~ s/\s+\z/\n/;
		$str .= "\n".$body."\nextern const DebugRegs ".qemuModuleRegsVar($module).";\n";
		my $file = "$qemu_root/$module->{qemu_dir}/".($module->{qemu_file} // "regs").".h";
		writeFile($file, tabsToSpaces($str));
	}
}

sub writeFile {
	my ($file, $data) = @_;
	open my $fp, ">", $file or die "open($file): $!";
	print $fp $data;
	close $fp;
}

sub genPeripheralHeaders {
	my ($qemu_root) = @_;
	my $cpu_meta = Sie::CpuMetadata->new("generic");

	for my $peripheral (@{$cpu_meta->getAllPeripherals()}) {
		next if !$peripheral->{qemu_dir};
		my $file = "$qemu_root/$peripheral->{qemu_dir}/".($peripheral->{qemu_file} // "regs").".h";
		writeFile($file, tabsToSpaces(genPeripheralHeader($peripheral)));
	}
}

sub genPeripheralHeader {
	my ($peripheral) = @_;
	my @header;
	my $prefix = $peripheral->{id}."_";
	my $addr_width = 2;

	for my $reg (values %{$peripheral->{regs}}) {
		$addr_width = max($addr_width, length(sprintf("%X", $reg->{end})));
	}

	push @header, "#pragma once";
	push @header, "";
	push @header, "#include \"qemu/bitops.h\"";
	push @header, "#include \"qemu/debug-regs.h\"";
	push @header, "";
	push @header, "// ".$peripheral->{id};
	push @header, "// ".$peripheral->{descr} if $peripheral->{descr};

	if (defined $peripheral->{addr}) {
		push @header, ["#define", $prefix."I2C_ADDR", sprintf("0x%02X", $peripheral->{addr})];
		push @header, [];
	}

	for my $reg_name (getSortedKeys($peripheral->{regs}, 'start')) {
		my $reg = $peripheral->{regs}->{$reg_name};
		push @header, "/* ".$reg->{descr}." */" if $reg->{descr};

		if ($reg->{start} != $reg->{end}) {
			push @header, [
				"#define",
				$prefix.$reg_name."(n)",
				sprintf("(0x%0*X + ((n) * 0x%X))", $addr_width, $reg->{start}, $reg->{step})
			];
		} else {
			push @header, ["#define", $prefix.$reg_name, sprintf("0x%0*X", $addr_width, $reg->{start})];
		}

		for my $field_name (getSortedKeys($reg->{fields}, 'start')) {
			my $field = $reg->{fields}->{$field_name};
			my $field_macro = peripheralFieldMacro($peripheral, $reg_name, $field_name);
			my $descr = $field->{descr} ? " // ".$field->{descr} : "";

			if ($field->{size} > 1) {
				push @header, ["#define", $field_macro, "MAKE_64BIT_MASK(".$field->{start}.", ".$field->{size}.")", $descr];
				push @header, ["#define", $field_macro."_SHIFT", $field->{start}];
			} else {
				push @header, ["#define", $field_macro, "BIT(".$field->{start}.")", $descr];
				push @header, ["#define", $field_macro."_SHIFT", $field->{start}];
			}

			for my $value_name (getSortedKeys($field->{values})) {
				my $value = $field->{values}->{$value_name} << $field->{start};
				push @header, ["#define", peripheralValueMacro($peripheral, $reg_name, $field_name, $value_name),
					sprintf("0x%X", $value)];
			}
		}
		push @header, [];
	}

	push @header, "extern const DebugRegs ".lc($peripheral->{id})."_debug_regs;";

	my $str = printTable(\@header);
	$str =~ s/\s+\z/\n/;
	return $str;
}

sub getCommonRegsHeader {
	my ($cpu_meta, $regs) = @_;
	
	return genModuleHeader($cpu_meta, {
		regs		=> $regs,
		common		=> 1
	});
}

sub genCpuHeader {
	my ($cpu_meta, $cpu_id) = @_;
	
	my @header;
	push @header, "/* CPU: ".$cpu_meta->{name}." */";
	
	push @header, ["#define CPU_".uc($cpu_meta->{name}), $cpu_id];
	
	my $irqs = {};
	for my $id (@{$cpu_meta->getModuleNames()}) {
		my $module = $cpu_meta->{modules}->{$id};
		
		push @header, ["#define ".uc($cpu_meta->{name})."_".$module->{name}."_BASE", sprintf("0x%08X", $module->{base})];
		
		for my $irq_name (keys %{$module->{irqs}}) {
			$irqs->{uc($cpu_meta->{name})."_".$module->{name}.($irq_name ? "_".$irq_name : "")."_IRQ"} = $module->{irqs}->{$irq_name};
		}
	}
	
	push @header, "";
	
	for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
		my $gpio = $cpu_meta->gpios()->{$gpio_name};
		push @header, [
			"#define ".uc($cpu_meta->{name})."_GPIO_PIN".$gpio->{id},
			$gpio->{id}
		];
	}
	
	push @header, "";
	
	for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
		my $gpio = $cpu_meta->gpios()->{$gpio_name};
		next if $gpio->{name} =~ /^PIN(\d+)$/;
		push @header, [
			"#define ".uc($cpu_meta->{name})."_GPIO_".$gpio->{name},
			uc($cpu_meta->{name})."_GPIO_PIN".$gpio->{id}
		];
	}
	
	push @header, "";
	
	for my $irq_name (getSortedKeys($irqs)) {
		push @header, ["#define $irq_name", $irqs->{$irq_name}];
	}
	
	return printTable(\@header)."\n";
}

sub genModuleHeader {
	my ($cpu_meta, $module) = @_;
	
	my @header;
	
	my $name = $module->{name} || "";
	my $prefix = ($name ? $name."_" : "");
	
	if (!$module->{common}) {
		my $size_name = exists($module->{regions}->{IO}) ? $name."_REG_SIZE" : $name."_IO_SIZE";
		push @header, ["#define ".$size_name, sprintf("0x%08X", $module->{size})];
	}

	for my $region_name (getSortedKeys($module->{regions} || {}, 'start')) {
		my $region = $module->{regions}->{$region_name};
		my $region_prefix = $prefix.$region_name;
		push @header, ["#define ".$region_prefix."_BASE", sprintf("0x%X", $region->{start})];
		if ($region->{element_size}) {
			push @header, ["#define ".$region_prefix."0", $region_prefix."_BASE"];
			push @header, [
				"#define ".$region_prefix."(n)",
				sprintf("(%s_BASE + ((n) * 0x%X))", $region_prefix, $region->{element_size})
			];
		} else {
			push @header, ["#define ".$region_prefix."_SIZE", sprintf("0x%X", $region->{size})];
		}
		push @header, [];
	}
	
	for my $reg_name (getSortedKeys($module->{regs}, 'start')) {
		my $reg = $module->{regs}->{$reg_name};
		
		if ($reg->{descr}) {
			push @header, "/* ".$reg->{descr}." */";
		}
		
		if (!$module->{common}) {
			if ($reg->{start} != $reg->{end}) {
				my $index = 0;
				for (my $i = $reg->{start}; $i <= $reg->{end}; $i += $reg->{step}) {
					push @header, ["#define ".$prefix.$reg_name.$index, sprintf("0x%02X", $i)];
					$index++;
				}
			} else {
				push @header, ["#define ".$prefix.$reg_name, sprintf("0x%02X", $reg->{start})];
			}
		}
		
		for my $field_name (getSortedKeys($reg->{fields}, 'start')) {
			if ($reg->{common} && exists $cpu_meta->{common}->{$reg->{common}}->{fields}->{$field_name}) {
				next;
			}
				
			my $field = $reg->{fields}->{$field_name};

			my $field_name_prepared = $reg->{field_format};
			$field_name_prepared =~ s/{reg}/$reg_name/g;
			$field_name_prepared =~ s/{field}/$field_name/g;
				
			my $descr = "";
				
			if ($field->{descr}) {
				$descr = " // ".$field->{descr};
			}
				
			my $suffix = $field->{start} + $field->{size} == 32 ? "U" : "";
			if ($field->{size} > 1) {
				push @header, ["#define ".$prefix.$field_name_prepared, "(".sprintf("0x%0X", (1 << $field->{size}) - 1).$suffix." << ".$field->{start}.")", $descr];
			} else {
				push @header, ["#define ".$prefix.$field_name_prepared, "(1".$suffix." << ".$field->{start}.")", $descr];
			}
				
			push @header, ["#define ".$prefix.$field_name_prepared."_SHIFT", $field->{start}];
				
			for my $val_name (getSortedKeys($field->{values})) {
				my $val = $field->{values}->{$val_name};
					
				my $val_name_prepared = $reg->{enum_format};
				$val_name_prepared =~ s/{reg}/$reg_name/g;
				$val_name_prepared =~ s/{field}/$field_name/g;
				$val_name_prepared =~ s/{value}/$val_name/g;
					
				push @header, ["#define ".$prefix.$val_name_prepared, sprintf("0x%X", $val << $field->{start})];
			}
		}
		push @header, [];
	}
	
	my $module_descr = "";
	if ($module->{common}) {
		$module_descr = "// Common regs for all modules\n";
	} else {
		if ($module->{type} eq "AMBA") {
			$module_descr = sprintf("// %s [AMBA PL%03X]\n", $name, $module->{id} & 0xFFF);
		} elsif ($module->{type} eq "MODULE") {
			for my $id (@{$module->{ids}}) {
				my $MOD_REV = $id & 0xFF;
				my $MOD_NUM = ($id >> 16) & 0xFFFF;
				my $MOD_32BIT = ($id >> 8) & 0xFF;

				if ($MOD_32BIT != 0xC0) {
					$MOD_NUM = $MOD_32BIT;
					$MOD_32BIT = 0;
				}

				$module_descr .= sprintf("// %s [MOD_NUM=%04X, MOD_REV=%02X, MOD_32BIT=%02X]\n", $name, $MOD_NUM, $MOD_REV, $MOD_32BIT);
			}
		} else {
			$module_descr = sprintf("// %s\n", $name);
		}
		$module_descr .= "// ".$module->{descr}."\n" if $module->{descr};
	}
	
	return $module_descr.printTable(\@header)."\n";
}

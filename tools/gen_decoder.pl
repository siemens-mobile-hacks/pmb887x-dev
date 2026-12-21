#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use lib dirname(__FILE__).'/lib';
use Data::Dumper;
use List::Util qw(max);
use Sie::CpuMetadata;
use Sie::BoardMetadata;
use Sie::Utils;

my $cpu_meta = Sie::CpuMetadata->new("generic");
my $all_peripherals = $cpu_meta->getAllPeripherals();
my @cpu_metadata = map { Sie::CpuMetadata->new($_) } @{Sie::CpuMetadata::getCpus()};
my %dsp_definitions;

for my $meta (@cpu_metadata) {
	for my $module (values %{$meta->dspModules()}) {
		$dsp_definitions{$module->{definition}} = $module;
	}
}

if (@ARGV == 2 && $ARGV[0] eq "--peripherals") {
	genModelPeripheralRegs($ARGV[1]);
	exit;
}

if (@ARGV == 3 && $ARGV[0] eq "--modules") {
	genModuleRegs($ARGV[1]);
	genDspModuleRegs($ARGV[2]);
	exit;
}

die "Usage: $0 --peripherals QEMU_ROOT | --modules QEMU_ROOT DSP_REGS_SOURCE\n";

sub genModuleRegs {
	my ($qemu_root) = @_;

	for my $module (grep { $_->{qemu_dir} } @{$cpu_meta->getAllModules()}) {
		my $name = $module->{qemu_file} // "regs";
		my $str = "#include \"qemu/osdep.h\"\n#include \"$name.h\"\n\n".genModuleHeader($cpu_meta, $module);
		$str =~ s/\n+\z/\n/;
		writeFile("$qemu_root/$module->{qemu_dir}/$name.c", tabsToSpaces($str));
	}
}

sub genDspModuleRegs {
	my ($file) = @_;

	my $str = "#include \"qemu/osdep.h\"\n#include \"regs.h\"\n\n";
	for my $definition (sort keys %dsp_definitions) {
		$str .= genDspModuleHeader($dsp_definitions{$definition});
	}
	$str =~ s/\n+\z/\n/;
	writeFile($file, tabsToSpaces($str));
}

sub writeFile {
	my ($file, $data) = @_;
	open my $fp, ">", $file or die "open($file): $!";
	print $fp $data;
	close $fp;
}

sub genModuleHeader {
	my ($cpu_meta, $module) = @_;
	
	my $str = "";
	my $used_vars = {};
	
	my @regs;
	for my $reg_name (getSortedKeys($module->{regs}, 'start')) {
		my $reg = $module->{regs}->{$reg_name};
		my $fields_var = lc($module->{name})."_".lc($reg->{name})."_fields";
		my $reg_name_prefix = $reg_name;
		
		$reg_name_prefix = $reg->{common} if ($reg->{common});
		
		if (!$used_vars->{$fields_var}) {
			$used_vars->{$fields_var} = 1;
			
			my @fields;
			for my $field_name (getSortedKeys($reg->{fields}, 'start')) {
				my $field = $reg->{fields}->{$field_name};
				my $is_common_field = $reg->{common} &&
					exists $cpu_meta->{common}->{$reg->{common}}->{fields}->{$field_name};
				my $field_name_prepared = ($is_common_field ? "" : $module->{name}."_").$reg->{field_format};
				my $field_reg_name = $is_common_field ? $reg_name_prefix : $reg_name;
				$field_name_prepared =~ s/{reg}/$field_reg_name/g;
				$field_name_prepared =~ s/{field}/$field_name/g;
				
				my $values_var = lc($module->{name})."_".lc($field_name_prepared)."_values";
				
				my @values;
				for my $val_name (getSortedKeys($field->{values})) {
					my $val = $field->{values}->{$val_name};
					
					my $val_name_prepared = $reg->{enum_format};
					$val_name_prepared =~ s/{reg}/$reg_name_prefix/g;
					$val_name_prepared =~ s/{field}/$field_name/g;
					$val_name_prepared =~ s/{value}/$val_name/g;
					
					push @values, [
						'"'.$val_name.'",',
						$module->{name}."_".$val_name_prepared
					];
				}
				
				push @fields, [
					'"'.$field_name.'",',
					$field_name_prepared.",",
					$field_name_prepared."_SHIFT,",
					@values ? $values_var."," : "NULL,",
					@values ? "ARRAY_SIZE($values_var)" : 0
				];
				
				if (@values) {
					$str .= "static const DebugRegValue ".$values_var."[] = {\n";
					$str .= printTable(\@values, "\t{", "},");
					$str .= "};\n\n";
				}
			}
			
			if (%{$reg->{fields}}) {
				$str .= "static const DebugRegField ".$fields_var."[] = {\n";
				$str .= printTable(\@fields, "\t{", "},");
				$str .= "};\n\n";
			}
		}
		
		if ($reg->{start} != $reg->{end}) {
			my $index = 0;
			for (my $i = $reg->{start}; $i <= $reg->{end}; $i += $reg->{step}) {
				push @regs, [
					'"'.$reg->{name}.$index.'",',
					$module->{name}."_".$reg->{name}.$index.",",
					%{$reg->{fields}} ? "$fields_var," : "NULL,",
					%{$reg->{fields}} ? "ARRAY_SIZE($fields_var)" : "0"
				];
				$index++;
			}
		} else {
			push @regs, [
				'"'.$reg->{name}.'",',
				$module->{name}."_".$reg->{name}.",",
				%{$reg->{fields}} ? "$fields_var," : "NULL,",
				%{$reg->{fields}} ? "ARRAY_SIZE($fields_var)" : "0"
			];
		}
	}
	
	$str .= "static const DebugReg ".lc($module->{name})."_regs[] = {\n";
	$str .= printTable(\@regs, "\t{", "},");
	$str .= "};\n\n";
	my $regions_var = lc($module->{name})."_regions";
	my @regions;
	for my $region_name (getSortedKeys($module->{regions}, 'start')) {
		my $region = $module->{regions}->{$region_name};
		push @regions, [
			cString($region_name).",",
			$module->{name}."_".$region_name."_BASE,",
			sprintf("0x%X", $region->{end} - $region->{start})
		];
	}
	if (@regions) {
		$str .= "static const DebugRegion ".$regions_var."[] = {\n";
		$str .= printTable(\@regions, "\t{", "},");
		$str .= "};\n\n";
	}
	$str .= genExportedRegs(lc($module->{name}), 4, 8, @regions ? $regions_var : undef, qemuModuleRegsVar($module));
	
	return $str."\n";
}

sub genModelPeripheralRegs {
	my ($qemu_root) = @_;

	for my $peripheral (grep { $_->{qemu_dir} } @$all_peripherals) {
		my $var = peripheralVar($peripheral);
		my $name = $peripheral->{qemu_file} // "regs";
		my $file = "$qemu_root/$peripheral->{qemu_dir}/$name.c";
		open my $fp, ">", $file or die "open($file): $!";
		my $str = genPeripheralHeader($peripheral, $var, undef, "${var}_debug_regs", 1);
		$str =~ s/\n+\z/\n/;
		print $fp "#include \"qemu/osdep.h\"\n#include \"$name.h\"\n\n".tabsToSpaces($str);
		close $fp;
	}
}

sub genPeripheralHeader {
	my ($peripheral, $var, $addr_digits, $exported_var, $use_macros) = @_;

	my $str = "";
	$var = peripheralVar($peripheral) if !defined($var);
	my @regs;

	for my $reg_name (getSortedKeys($peripheral->{regs}, 'start')) {
		my $reg = $peripheral->{regs}->{$reg_name};
		my $fields_var = $var."_".lc($reg->{name})."_fields";
		$fields_var =~ s/[^a-z0-9_]/_/g;
		my @fields;

		for my $field_name (getSortedKeys($reg->{fields}, 'start')) {
			my $field = $reg->{fields}->{$field_name};
			my $values_var = $fields_var."_".lc($field->{name})."_values";
			$values_var =~ s/[^a-z0-9_]/_/g;
			my @values;

			for my $value_name (getSortedKeys($field->{values})) {
				my $value = $field->{values}->{$value_name} << $field->{start};
				push @values, [
					cString($value_name).",",
					$use_macros ? peripheralValueMacro($peripheral, $reg_name, $field_name, $value_name) :
						sprintf("0x%08X", $value & $field->{mask})
				];
			}

			if (@values) {
				$str .= "static const DebugRegValue ".$values_var."[] = {\n";
				$str .= printTable(\@values, "\t{ ", " },");
				$str .= "};\n\n";
			}

			my $field_macro = $use_macros ? peripheralFieldMacro($peripheral, $reg_name, $field_name) : undef;
			push @fields, [
				cString($field->{name}).",",
				$use_macros ? "$field_macro," : sprintf("0x%08X,", $field->{mask}),
				$use_macros ? "${field_macro}_SHIFT," : $field->{start}.",",
				@values ? $values_var."," : "NULL,",
				@values ? "ARRAY_SIZE(".$values_var.")" : 0
			];
		}

		if (@fields) {
			$str .= "static const DebugRegField ".$fields_var."[] = {\n";
			$str .= printTable(\@fields, "\t{ ", " },");
			$str .= "};\n\n";
		}

		my $reg_macro = $use_macros ? $peripheral->{id}."_".$reg_name.($reg->{start} != $reg->{end} ? "(0)" : "") : undef;
		push @regs, [
			cString($reg->{name}).",",
			$use_macros ? "$reg_macro," : sprintf("0x%X,", $reg->{start}),
			@fields ? $fields_var."," : "NULL,",
			@fields ? "ARRAY_SIZE(".$fields_var.")" : "0"
		];
	}

	$str .= "static const DebugReg ".$var."_regs[] = {\n";
	$str .= printTable(\@regs, "\t{ ", " },");
	$str .= "};\n\n";
	$str .= genExportedRegs($var, 1, $addr_digits // peripheralAddrDigits($peripheral), undef, $exported_var);

	return $str."\n";
}

sub genDspModuleHeader {
	my ($module) = @_;
	return genPeripheralHeader($module, dspModuleVar($module), 4);
}

sub peripheralAddrDigits {
	my ($peripheral) = @_;
	my $max_addr = max(map { $_->{start} } values %{$peripheral->{regs}});
	my $digits = length(sprintf("%X", $max_addr));
	return max(2, $digits + ($digits % 2));
}

sub genExportedRegs {
	my ($var, $reg_size, $addr_digits, $regions_var, $exported_var) = @_;
	my $regions = defined($regions_var) ?
		"\t.regions = $regions_var,\n\t.regions_count = ARRAY_SIZE($regions_var),\n" : "";
	return "const DebugRegs ".($exported_var // exportedRegsVar($var))." = {\n".
		"\t.regs = ${var}_regs,\n".
		"\t.count = ARRAY_SIZE(${var}_regs),\n".
		$regions.
		"\t.reg_size = $reg_size,\n".
		"\t.addr_digits = $addr_digits,\n".
		"};\n";
}

sub exportedRegsVar {
	my ($var) = @_;
	return "ifx_${var}_debug_regs";
}

sub dspModuleVar {
	my ($module) = @_;
	return "dsp_".lc($module->{definition});
}

sub peripheralVar {
	my ($peripheral) = @_;
	return lc($peripheral->{id});
}

sub cString {
	my ($value) = @_;

	$value = "" if !defined $value;
	$value =~ s/\\/\\\\/g;
	$value =~ s/"/\\"/g;
	$value =~ s/\n/\\n/g;
	$value =~ s/\r/\\r/g;
	$value =~ s/\t/\\t/g;
	return '"'.$value.'"';
}

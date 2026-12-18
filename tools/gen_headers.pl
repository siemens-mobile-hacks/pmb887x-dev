#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use File::Path qw(make_path);
use lib dirname(__FILE__).'/lib';
use Data::Dumper;
use List::Util qw(min max);
use B;
use Sie::CpuMetadata;
use Sie::BoardMetadata;
use Sie::Utils;

my $pmb887x_private = "// IWYU pragma: private, include <pmb887x.h>";

genPeripheralHeaders();

# CPU regs
my $cpu_file = dirname(__FILE__).'/../lib/gen/cpu.h';
my $cpu_str = "#pragma once\n$pmb887x_private\n\n";

for my $cpu (@{Sie::CpuMetadata::getCpus()}) {
	my $cpu_meta = Sie::CpuMetadata->new($cpu);
	
	my $file = dirname(__FILE__).'/../lib/gen/'.$cpu.'_regs.h';
	
	my $str = "#pragma once\n$pmb887x_private\n";
	$str .= "#include <pmb887x.h>\n\n";
	
	my $irqs = {};
	for my $id (@{$cpu_meta->getModuleNames()}) {
		my $module = $cpu_meta->{modules}->{$id};
		
		for my $irq_name (keys %{$module->{irqs}}) {
			$irqs->{"VIC_".$module->{name}.($irq_name ? "_".$irq_name : "")."_IRQ"} = $module->{irqs}->{$irq_name};
		}
	}
	$irqs->{VIC_IRQ_COUNT} = $cpu_meta->{irq_count};
	
	$str .= "// GPIO numbers\n";
	$str .= getGpioHeader($cpu_meta->gpios(), 1);
	$str .= "\n";
	
	$str .= "// IRQ numbers\n";
	$str .= getIrqsHeader($irqs);
	$str .= "\n";

	$str .= "// DMA requests\n";
	$str .= getDmaHeader($cpu_meta->{dma});
	$str .= "\n";
	
	$str .= "// Common regs for all modules\n";
	$str .= getCommonRegsHeader($cpu_meta, $cpu_meta->{common});
	$str .= "\n";
	
	for my $id (@{$cpu_meta->getModuleNames()}) {
		my $module = $cpu_meta->{modules}->{$id};
		$str .= genModuleHeader($cpu_meta, $module);
	}
	$str =~ s/\s+\z/\n/;

	open(F, ">$file") or die "open($file): $!";
	print F $str;
	close F;
	
	$cpu_str .= "#ifdef ".uc($cpu)."\n";
	$cpu_str .= "#include \"".$cpu."_regs.h\" // IWYU pragma: export\n";
	$cpu_str .= "#endif\n\n";
}

open(F, ">$cpu_file") or die "open($cpu_file): $!";
print F $cpu_str;
close F;

# Boards
my $board_file = dirname(__FILE__).'/../lib/gen/board.h';
my $board_str = "#pragma once\n$pmb887x_private\n\n";

for my $board (@{Sie::BoardMetadata::getBoards()}) {
	my $board_meta = Sie::BoardMetadata->new($board);
	
	my $board_name = uc($board_meta->{name});
	$board_name =~ s/-/_/g;
	
	my $board_file = lc($board_meta->{name});
	$board_file =~ s/-/_/g;
	
	my $file = dirname(__FILE__).'/../lib/gen/board_'.$board_file.'.h';
	my $str = "#pragma once\n$pmb887x_private\n\n";
	
	$str .= "#define ".uc($board_meta->cpu()->{name})."\n";
	$str .= "#define BOARD_NAME \"$board_meta->{name}\"\n\n";

	if ($board_meta->{audio_script}) {
		$str .= "// Audio routing script\n";
		$str .= "#define BOARD_AUDIO_SCRIPT \"$board_meta->{audio_script}\"\n\n";
	}

	$str .= "// Board config\n";
	$str .= getBoardConfigHeader($board_meta->{config});
	$str .= "\n";
	
	$str .= "// GPIO numbers\n";
	$str .= getGpioHeader($board_meta->gpios(), 0);
	$str .= "\n";
	
	$board_str .= "#ifdef BOARD_".$board_name."\n";
	$board_str .= "#include \"board_".$board_file.".h\" // IWYU pragma: export\n";
	$board_str .= "#endif\n\n";
	
	$str =~ s/\n+\z/\n/;
	open(F, ">$file") or die "open($file): $!";
	print F $str;
	close F;
}

open(F, ">$board_file") or die "open($board_file): $!";
print F $board_str;
close F;

sub genPeripheralHeaders {
	my $cpu_meta = Sie::CpuMetadata->new("generic");
	my $root = dirname(__FILE__).'/../lib/gen/peripheral';

	for my $peripheral (@{$cpu_meta->getAllPeripherals()}) {
		my $relative_path = $peripheral->{relative_path};
		$relative_path =~ s/\.cfg$/.h/i;

		my $file = "$root/$relative_path";
		make_path(dirname($file));

		open my $fp, ">$file" or die "open($file): $!";
		print $fp genPeripheralHeader($peripheral);
		close $fp;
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
	push @header, "#include <bitops.h> // IWYU pragma: export";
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
			my $field_name_prepared = $reg->{field_format};
			$field_name_prepared =~ s/{reg}/$reg_name/g;
			$field_name_prepared =~ s/{field}/$field_name/g;

			my $descr = $field->{descr} ? " // ".$field->{descr} : "";
			if ($field->{size} > 1) {
				push @header, [
					"#define",
					$prefix.$field_name_prepared,
					"GENMASK(".($field->{start} + $field->{size} - 1).", ".$field->{start}.")",
					$descr
				];
				push @header, ["#define", $prefix.$field_name_prepared."_SHIFT", $field->{start}];
			} else {
				push @header, ["#define", $prefix.$field_name_prepared, "BIT(".$field->{start}.")", $descr];
			}

			for my $value_name (getSortedKeys($field->{values})) {
				my $value_name_prepared = $reg->{enum_format};
				$value_name_prepared =~ s/{reg}/$reg_name/g;
				$value_name_prepared =~ s/{field}/$field_name/g;
				$value_name_prepared =~ s/{value}/$value_name/g;

				my $value = $field->{values}->{$value_name} << $field->{start};
				push @header, ["#define", $prefix.$value_name_prepared, sprintf("0x%X", $value)];
			}
		}
		push @header, [];
	}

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

sub getBoardConfigHeader {
	my ($config) = @_;
	my %macros;
	addBoardConfigMacros(\%macros, [], $config);
	return printTable([map { ["#define", $_, $macros{$_}] } sort keys %macros]);
}

sub addBoardConfigMacros {
	my ($macros, $path, $value) = @_;
	my $key = join(".", @$path);
	return if grep { $_ eq $key } qw(
		board.extends board.mixins board.patterns board.aliases gpio.aliases startup quirks rtc
		peripheral.IO_CONNECTOR.accessories peripheral.KEYPAD_MATRIX.keys
	);

	if (ref($value) eq "HASH") {
		addBoardConfigMacros($macros, [@$path, $_], $value->{$_}) for keys %$value;
		return;
	}
	if (ref($value) eq "ARRAY" && grep { ref($_) eq "HASH" } @$value) {
		addBoardConfigMacros($macros, [@$path, $_], $value->[$_]) for 0 .. $#$value;
		return;
	}

	my @name_path = @$path;
	shift @name_path if $name_path[0] eq "board" || $name_path[0] eq "peripheral";
	my $name = join("_", "BOARD", map { getMacroName($_) } @name_path);

	if (ref($value) eq "ARRAY") {
		if (grep { isTomlString($_) } @$value) {
			addBoardStringMacros($macros, $name, $_, $key) for @$value;
		} elsif (@$value) {
			addBoardMacro($macros, $name, "{ ".join(", ", map { formatTomlNumber($_) } @$value)." }", $key);
		}
	} elsif (ref($value) eq "JSON::PP::Boolean") {
		addBoardMacro($macros, $name, $value ? 1 : 0, $key);
	} elsif (isTomlString($value)) {
		addBoardStringMacros($macros, $name, $value, $key);
	} else {
		addBoardMacro($macros, $name, formatTomlNumber($value), $key);
	}
}

sub addBoardStringMacros {
	my ($macros, $name, $value, $key) = @_;
	die "$key: unsupported value\n" if ref($value);
	addBoardMacro($macros, $name."_".getMacroName($value), 1, $key);
	if ($value =~ /^([^:]+):/) {
		addBoardMacro($macros, $name."_".getMacroName($1), 1, $key);
	}
}

sub addBoardMacro {
	my ($macros, $name, $value, $key) = @_;
	die "$key: $name is already defined as $macros->{$name}\n" if exists $macros->{$name} && $macros->{$name} ne $value;
	$macros->{$name} = $value;
}

sub isTomlString {
	my ($value) = @_;
	return !ref($value) && !(B::svref_2object(\$value)->FLAGS & (B::SVf_IOK | B::SVf_NOK));
}

sub formatTomlNumber {
	my ($value) = @_;
	return $value < 0 ? "($value)" : $value;
}

sub getMacroName {
	my ($value) = @_;
	$value = uc($value);
	$value =~ s/[^A-Z0-9]+/_/g;
	return $value;
}

sub getGpioHeader {
	my ($gpios, $cpu) = @_;
	my @header;
	for my $gpio_name (getSortedKeys($gpios, 'id')) {
		my $gpio = $gpios->{$gpio_name};
		if ($cpu) {
			push @header, ["#define", "GPIO_".$gpio_name, $gpio->{id}];
		} else {
			if ($gpio->{alias}) {
				push @header, ["#define", "GPIO_".$gpio->{alias}, "GPIO_".$gpio_name];
			}
		}
	}
	return printTable(\@header)."\n";
}

sub getIrqsHeader {
	my ($irqs) = @_;
	
	my @header;
	for my $irq_name (getSortedKeys($irqs)) {
		push @header, ["#define", $irq_name, $irqs->{$irq_name}];
	}
	return printTable(\@header)."\n";
}

sub getDmaHeader {
	my ($modules) = @_;
	my %control_side = (TX => "D", RX => "S", EP1 => "D", EP2 => "S", EP3 => "D", EP4 => "S");

	my @header = (
		["#define", "DMAC_HAS_REQUEST_SELECTOR", dmaHasRequestSelector($modules)],
	);
	for my $module (sort keys %$modules) {
		for my $dma (@{$modules->{$module}}) {
			my $channel = $dma->{channel};
			my $side = $control_side{$channel};
			die "Unknown DMA channel $module:$channel" if !defined($side);
			die "Unknown DMA bus $module:$channel:$dma->{bus}" if $dma->{bus} !~ /^AHB[12]$/;
			die "Invalid DMA request $module:$channel:$dma->{request}" if $dma->{request} < 0 || $dma->{request} > 15;
			die "Invalid DMA selector $module:$channel:$dma->{sel}" if $dma->{sel} < 0 || $dma->{sel} > 1;

			my $prefix = getMacroName($module."_DMA_".$channel);
			push @header, ["#define", $prefix."_REQUEST", $dma->{request}];
			push @header, ["#define", $prefix."_SELECT", $dma->{sel}];
			push @header, ["#define", $prefix."_AHB", "DMAC_CH_CONTROL_".$side."_".$dma->{bus}];
		}
	}
	return printTable(\@header)."\n";
}

sub dmaHasRequestSelector {
	my ($modules) = @_;

	for my $module (keys %$modules) {
		for my $dma (@{$modules->{$module}}) {
			return 1 if $dma->{sel} != 0;
		}
	}
	return 0;
}

sub genModuleHeader {
	my ($cpu_meta, $module) = @_;
	
	my @header;
	
	my $name = $module->{name};
	my $prefix = $name ? $name."_" : "";
	
	if (!$module->{common}) {
		if ($module->{multi}) {
			$name =~ s/\d+$//g;
			$prefix = $name."_";
			
			return "" if ($module->{name} !~ /[^\d]0$/);
			
			for my $neighbor_id (@{$cpu_meta->getModuleNames()}) {
				my $neighbor_module = $cpu_meta->{modules}->{$neighbor_id};
				if ($neighbor_id =~ s/^\Q$name\E\d+$//) {
					push @header, ["#define", $neighbor_module->{name}."_BASE", sprintf("0x%08X", $neighbor_module->{base})];
					push @header, ["#define", $neighbor_module->{name}, sprintf("0x%08X", $neighbor_module->{base})];
					push @header, [];
				}
			}
		} else {
			push @header, ["#define", $module->{name}."_BASE", sprintf("0x%08X", $module->{base})];
		}
	}

	for my $region_name (getSortedKeys($module->{regions} || {}, 'start')) {
		my $region = $module->{regions}->{$region_name};
		my $region_prefix = $prefix.$region_name;

		if ($module->{multi}) {
			push @header, [
				"#define",
				$region_prefix."_BASE(base)",
				sprintf("((base) + 0x%X)", $region->{start})
			];
		} else {
			push @header, [
				"#define",
				$region_prefix."_BASE",
				sprintf("(%s_BASE + 0x%X)", $module->{name}, $region->{start})
			];
		}
		push @header, ["#define", $region_prefix."_SIZE", sprintf("0x%X", $region->{size})];

		if ($region->{element_size}) {
			my $mmio = "MMIO".($region->{element_size} * 8);
			if ($module->{multi}) {
				push @header, [
					"#define",
					$region_prefix."(base, n)",
					sprintf("%s(%s_BASE(base) + ((n) * 0x%X))", $mmio, $region_prefix, $region->{element_size})
				];
			} else {
				push @header, [
					"#define",
					$region_prefix."(n)",
					sprintf("%s(%s_BASE + ((n) * 0x%X))", $mmio, $region_prefix, $region->{element_size})
				];
			}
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
				if ($module->{multi}) {
					push @header, ["#define", $prefix.$reg_name."(base, n)", sprintf("MMIO32(base + 0x%02X + ((n) * 0x%X))", $reg->{start}, $reg->{step})];
				} else {
					push @header, ["#define", $prefix.$reg_name."(n)", sprintf("MMIO32(%s + 0x%02X + ((n) * 0x%X))", $module->{name}."_BASE", $reg->{start}, $reg->{step})];
				}
			} else {
				if ($module->{multi}) {
					push @header, ["#define", $prefix.$reg_name."(base)", sprintf("MMIO32((base) + 0x%02X)", $reg->{start})];
				} else {
					push @header, ["#define", $prefix.$reg_name, sprintf("MMIO32(%s + 0x%02X)", $module->{name}."_BASE", $reg->{start})];
				}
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

			if ($field->{size} > 1) {
				push @header, ["#define", $prefix.$field_name_prepared, "GENMASK(".($field->{start} + $field->{size} - 1).", ".$field->{start}.")", $descr];
				push @header, ["#define", $prefix.$field_name_prepared."_SHIFT", $field->{start}];
			} else {
				push @header, ["#define", $prefix.$field_name_prepared, "BIT(".$field->{start}.")", $descr];
			}

			for my $val_name (getSortedKeys($field->{values})) {
				my $val = $field->{values}->{$val_name};

				my $val_name_prepared = $reg->{enum_format};
				$val_name_prepared =~ s/{reg}/$reg_name/g;
				$val_name_prepared =~ s/{field}/$field_name/g;
				$val_name_prepared =~ s/{value}/$val_name/g;

				push @header, ["#define", $prefix.$val_name_prepared, sprintf("0x%X", $val << $field->{start})];
			}
		}
		push @header, [];
	}
	
	my $module_descr = "";
	
	if (!$module->{common}) {
		if ($module->{type} eq "AMBA") {
			$module_descr = sprintf("// %s [AMBA PL%03X]\n", $module->{name}, $module->{id} & 0xFFF);
		} elsif ($module->{type} eq "MODULE") {
			my $MOD_REV = $module->{id} & 0xFF;
			my $MOD_NUM = ($module->{id} >> 16) & 0xFFFF;
			my $MOD_32BIT = ($module->{id} >> 8) & 0xFF;
			
			if ($MOD_32BIT != 0xC0) {
				$MOD_NUM = $MOD_32BIT;
				$MOD_32BIT = 0;
			}
			
			$module_descr = sprintf("// %s [MOD_NUM=%04X, MOD_REV=%02X, MOD_32BIT=%02X]\n", $module->{name}, $MOD_NUM, $MOD_REV, $MOD_32BIT);
		} else {
			$module_descr = sprintf("// %s\n", $module->{name});
		}
		$module_descr .= "// ".$module->{descr}."\n" if $module->{descr};
	}
	
	return $module_descr.printTable(\@header)."\n";
}

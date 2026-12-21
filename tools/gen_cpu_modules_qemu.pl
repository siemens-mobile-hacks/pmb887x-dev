#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use lib dirname(__FILE__).'/lib';
use Data::Dumper;
use Sie::CpuMetadata;
use Sie::BoardMetadata;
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

print qq|#include "hw/arm/pmb887x/gen/cpu_modules.h"

#include "hw/arm/pmb887x/gen/cpu_meta.h"
#include "hw/arm/pmb887x/gen/cpu_regs.h"

#include "hw/core/hw-error.h"

|;

my @cpus = map { Sie::CpuMetadata->new($_) } @{Sie::CpuMetadata::getCpus()};
for my $cpu_meta (@cpus) {
	print genCpuModulesList($cpu_meta);
}

print "const pmb887x_cpu_t *pmb887x_cpu_get(int cpu_id) {\n";
print "\tswitch (cpu_id) {\n";
for my $cpu_meta (@cpus) {
	my $cpu = $cpu_meta->{name};
	print "\t\tcase CPU_".uc($cpu).":\n";
	print "\t\t\treturn &${cpu}_cpu;\n\n";
}
print qq|		default:
			hw_error("Invalid CPU type: \%d", cpu_id);
	}
	return NULL;
}
|;

sub genCpuModulesList {
	my ($cpu_meta) = @_;

	my $str = "";

	my @modules;
	for my $module_id (@{$cpu_meta->getModuleNames()}) {
		my $module = $cpu_meta->{modules}->{$module_id};
		next if !$module->{qemu};

		my $irqs_var = lc($cpu_meta->{name}."_".$module->{name}."_irqs");
		my $gpios_var = lc($cpu_meta->{name}."_".$module->{name}."_gpios");
		my $dma_var = lc($cpu_meta->{name}."_".$module->{name}."_dma");

		my @module_irqs;
		for my $irq_name (@{$module->{irqs_needed}}) {
			next if !exists $module->{irqs}->{$irq_name};

			my $full_irq_name = uc($cpu_meta->{name}."_".$module->{name}.($irq_name ? "_".$irq_name : "")."_IRQ");
			push @module_irqs, $full_irq_name;
		}

		if (@module_irqs) {
			$str .= "static const int $irqs_var\[] = {\n";
			$str .= "\t".join(",\n\t", @module_irqs)."\n";
			$str .= "};\n\n";
		}

		my @module_gpios;
		for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
			my $gpio = $cpu_meta->gpios()->{$gpio_name};
			my $gpio_const_name = "GPIO_".($gpio_name =~ /^PIN\d+$/ ? $gpio_name : "PIN".$gpio->{id}."_".$gpio_name);

			for my $alt (@{$gpio->{alt}}) {
				next if $alt->{name} !~ /:/;
				my ($alt_module_name, $alt_pin) = split(/:/, $alt->{name});
				die "Unknown module $alt_module_name" if !exists $cpu_meta->{modules}->{$alt_module_name};

				my $alt_module = $cpu_meta->{modules}->{$alt_module_name};
				die "GPIO line $alt_pin not found in $alt_module_name" if !grep { $_ eq $alt_pin } @{$alt_module->{gpio_lines}};

				next if $alt_module->{name} ne $module->{name};

				my $gpio_pull = $alt_module->{gpio_line_pulls}->{$alt_pin} // "";
				push @module_gpios, [
					'"'.$alt_pin.'",',
					uc($cpu_meta->{name})."_GPIO_".$gpio->{name}.",",
					($alt->{id} - 1).",",
					$GPIO_DIRECTIONS{$alt->{flags}}.",",
					$GPIO_PULLS{$gpio_pull},
				];
			}
		}

		if (@module_gpios) {
			$str .= "static const pmb887x_cpu_module_gpio_t $gpios_var\[] = {\n";
			$str .= printTable(\@module_gpios, "\t{", "},");
			$str .= "};\n\n";
		}

		my @module_dma;
		if (exists $cpu_meta->{dma}->{$module_id}) {
			for my $dma (@{$cpu_meta->{dma}->{$module_id}}) {
				push @module_dma, [
					'"'.$dma->{channel}.'",',
					"PMB887X_DMAC_BUS_".$dma->{bus}.",",
					$dma->{request}.",",
					$dma->{sel},
				];
			}
		}

		if (@module_dma) {
			$str .= "static const pmb887x_cpu_module_dma_t $dma_var\[] = {\n";
			$str .= printTable(\@module_dma, "\t{", "},");
			$str .= "};\n\n";
		}

		push @modules, [
			'"'.$module->{name}.'",',
			sprintf("0x%08X", $module->{id}).",",
			uc($cpu_meta->{name}."_".$module->{name}."_BASE").",",
			'"'.$module->{qemu}.'",',
			'"'.($module->{clock} // "").'",',
			'"'.($module->{bus} // "").'",',
			@module_irqs ? "$irqs_var," : "NULL,",
			@module_irqs ? "ARRAY_SIZE($irqs_var)," : "0,",
			@module_gpios ? "$gpios_var," : "NULL,",
			@module_gpios ? "ARRAY_SIZE($gpios_var)," : "0,",
			@module_dma ? "$dma_var," : "NULL,",
			@module_dma ? "ARRAY_SIZE($dma_var)" : "0",
		];
	}

	$str .= "static const pmb887x_cpu_module_t ".$cpu_meta->{name}."_modules[] = {\n";
	$str .= printTable(\@modules, "\t{", "},");
	$str .= "};\n\n";

	my @dedicated_pins;
	for my $pin_name (sort keys %{$cpu_meta->dedicatedPins()}) {
		my ($module_name, $line) = split(/:/, $cpu_meta->dedicatedPins()->{$pin_name});
		my $module = $cpu_meta->{modules}->{$module_name};
		die "Unknown module $module_name for pin $pin_name" if !$module;
		die "GPIO line $line not found in $module_name" if !grep { $_ eq $line } @{$module->{gpio_lines}};
		push @dedicated_pins, ['"'.$pin_name.'",', '"'.$module->{name}.'",', '"'.$line.'"'];
	}
	my $dedicated_pins_var = $cpu_meta->{name}."_dedicated_pins";
	if (@dedicated_pins) {
		$str .= "static const pmb887x_cpu_dedicated_pin_t $dedicated_pins_var\[] = {\n";
		$str .= printTable(\@dedicated_pins, "\t{", "},");
		$str .= "};\n\n";
	}

	my @gpio_reset;
	for my $gpio_name (getSortedKeys($cpu_meta->gpios(), 'id')) {
		my $gpio = $cpu_meta->gpios()->{$gpio_name};
		$gpio_reset[$gpio->{id}] = $gpio->{reset} // $GPIO_RESET_DEFAULT;
	}
	my $gpio_reset_var = $cpu_meta->{name}."_gpio_reset";
	if (@gpio_reset) {
		$str .= "static const uint32_t $gpio_reset_var\[] = {\n";
		for (my $i = 0; $i < @gpio_reset; $i += 8) {
			my $end = $i + 7 < $#gpio_reset ? $i + 7 : $#gpio_reset;
			$str .= "\t".join(", ", map { sprintf("0x%04X", $_) } @gpio_reset[$i..$end]).",\n";
		}
		$str .= "};\n\n";
	}

	$str .= "static const pmb887x_cpu_t ".$cpu_meta->{name}."_cpu = {\n";
	$str .= "\t.modules = ".$cpu_meta->{name}."_modules,\n";
	$str .= "\t.modules_count = ARRAY_SIZE(".$cpu_meta->{name}."_modules),\n";
	$str .= "\t.dedicated_pins = ".(@dedicated_pins ? $dedicated_pins_var : "NULL").",\n";
	$str .= "\t.dedicated_pins_count = ".(@dedicated_pins ? "ARRAY_SIZE($dedicated_pins_var)" : "0").",\n";
	$str .= "\t.gpio_reset = ".(@gpio_reset ? $gpio_reset_var : "NULL").",\n";
	$str .= "\t.gpio_reset_count = ".(@gpio_reset ? "ARRAY_SIZE($gpio_reset_var)" : "0").",\n";
	$str .= sprintf("\t.dsp_hardware_version = 0x%04X,\n", $cpu_meta->dspHardwareVersion() // 0);
	$str .= "};\n\n";

	return $str;
}

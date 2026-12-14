#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use lib "$FindBin::Bin/lib";
use JSON::PP;
use Sie::Toml qw(parseToml);
use Sie::Utils;

my $fp;
if (@ARGV) {
	open $fp, "<", $ARGV[0] or die "$ARGV[0]: $!";
} else {
	open $fp, "-|", $^X, "$FindBin::Bin/gen_chips.pl" or die "gen_chips.pl: $!";
}
my $chips = decode_json(do { local $/; <$fp> })->{chips};
close $fp or die "Cannot read chip catalog";

my $dir = getDataDir()."/hw/board";
my %boards;
opendir my $dh, $dir or die "$dir: $!";
while (my $file = readdir $dh) {
	next unless $file =~ /^(.+)\.toml$/;
	my $id = $1;
	my $config = parseToml("$dir/$file");
	my $cpu = $config->{cpu};
	die "$file: missing CPU reference\n" unless $cpu && exists $config->{chips}->{$cpu};

	my %devices;
	while (my ($ref, $type) = each %{$config->{chips}}) {
		die "$file: unknown chip $type at $ref\n" unless exists $chips->{$type};
		$devices{$ref} = {type => $type};
	}

	while (my ($ref, $pins) = each %{$config->{pins} // {}}) {
		my $device = $devices{$ref} or die "$file: unknown reference $ref\n";
		my $chip = $chips->{$device->{type}};
		my %signals = map { $_ => 1 } (values %{$chip->{pins} // {}}, @{$chip->{unnumbered} // []});
		delete @signals{qw(? RESERVED)};
		my $single_nc = 1 == grep { $_ eq "NC" } values %{$chip->{pins} // {}};
		my @sources;
		for my $include (@{$pins->{include} // []}) {
			push @sources, scalar parseToml("$dir/include/$include");
		}
		for my $source (@sources, $pins) {
			for my $name (@{$source->{unused} // []}) {
				$device->{pins}->{$name}->{unused} = JSON::PP::true;
			}
			while (my ($name, $tp) = each %{$source->{tp} // {}}) {
				$device->{pins}->{$name}->{test_points} = ref($tp) eq "ARRAY" ? $tp : [$tp];
			}
		}
		for my $name (keys %{$device->{pins}}) {
			die "$file: unknown signal $ref.$name on $device->{type}\n" unless $signals{$name};
			if ($name eq "NC" && (!$single_nc || $device->{pins}->{$name}->{unused})) {
				die "$file: NC requires a unique test point terminal at $ref\n";
			}
		}
	}
	$boards{$id} = {cpu => $cpu, chips => \%devices};
}
closedir $dh;

print JSON::PP->new->utf8->canonical->pretty->encode({boards => \%boards});

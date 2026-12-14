#!/usr/bin/env perl
use strict;
use warnings;
use FindBin;
use lib "$FindBin::Bin/lib";
use File::Slurp qw(read_file);
use JSON::PP;
use TOML::Tiny;
use Sie::CpuMetadata;
use Sie::Utils;

my %chips;
my $dir = getDataDir()."/hw/chip";
opendir my $dh, $dir or die "$dir: $!";
while (my $file = readdir $dh) {
	next unless $file =~ /^([a-z0-9-]+)\.toml$/;
	my $id = $1;
	my $chip = TOML::Tiny::from_toml(scalar read_file("$dir/$file"));
	die "$file: missing name" unless $chip->{name};
	die "$file: missing pins" unless $chip->{pins} || $chip->{unnumbered};
	$chips{$id} = $chip;
}
closedir $dh;

for my $cpu (@{Sie::CpuMetadata::getCpus()}) {
	my $metadata = Sie::CpuMetadata->new($cpu);
	while (my ($package, $pinout) = each %{$metadata->{pinouts}}) {
		my $id = "$cpu-$package";
		die "Duplicate chip $id" if exists $chips{$id};
		my %pins;
		while (my ($name, $pin) = each %$pinout) {
			$pins{$_} = $name for @{$pin->{balls}};
		}
		$chips{$id} = {name => uc($cpu), package => uc($package), pins => \%pins};
		$chips{$id}->{grouped} = ["THERMAL(1:81)"] if $id eq "pmb8875-bga345";
	}
}

print JSON::PP->new->utf8->canonical->pretty->encode({chips => \%chips});

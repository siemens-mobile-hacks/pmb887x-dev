use strict;
use warnings;
use FindBin;
use File::Temp qw(tempdir);
use lib "$FindBin::Bin/../lib";
use Sie::CpuMetadata;
use JSON::PP;
use Test::More;

my $fp;
if (@ARGV) {
	open $fp, "<", $ARGV[0] or die "$ARGV[0]: $!";
} else {
	open $fp, "-|", $^X, "$FindBin::Bin/../gen_json.pl" or die "gen_json.pl: $!";
}
my $metadata = decode_json(do { local $/; <$fp> });
close $fp or die "Cannot read GPIO metadata";

for my $cpu_name (sort keys %{$metadata->{cpus}}) {
	my $cpu = $metadata->{cpus}->{$cpu_name};
	for my $package (sort keys %{$cpu->{pinouts}}) {
		my $pins = $cpu->{pinouts}->{$package};
		my @missing;
		for my $name (sort keys %{$cpu->{gpios}}) {
			next if $name =~ /^PIN\d+$/;
			my $ball = $cpu->{gpios}->{$name}->{balls}->{$package};
			push @missing, $name unless defined $ball && defined $pins->{$name} && $pins->{$name} eq $ball;
		}
		is_deeply(\@missing, [], "$cpu_name $package maps all named GPIOs");
	}
}

my $lite = $metadata->{cpus}->{pmb8875};
my $gpio = $lite->{gpios};
is_deeply([sort keys %{$gpio->{USART0_RXD}}], [qw(alt balls id name)], "CPU GPIOs omit board state");
is_deeply($gpio->{USART0_RXD}->{balls}, {bga297 => "Y13", bga345 => "AC16"},
	"USART0_RXD exposes both PMB8875 packages");
is_deeply([@{$gpio->{USART0_CTS}}{qw(id balls)}], [14, {bga297 => "Y15", bga345 => "AD18"}],
	"GPIO14 uses the canonical USART0_CTS name on both packages");
is_deeply([@{$lite->{pinouts}->{bga345}}{qw(USART0_CTS USART0_CTS2)}], [qw(AD18 AD19)],
	"BGA345 keeps USART0_CTS2 separate from USART0_CTS");
is_deeply($gpio->{I2S3_TX}->{balls}, {bga297 => "C12", bga345 => "A14"},
	"Pins without ALT functions also have package coordinates");

for my $case (
	["pmb8875", "bga297", 297, [qw(EBU_A[0] VDD_MAIN_1 VSSP_DIG_CENTRE-H9 PAD_AGND_SENSE:O)], [qw(C1 H14 H9 M20)]],
	["pmb8875", "bga345", 264, [qw(EBU_AD15 VDD_MAIN1 VSS_MAIN1 NC_13)], [qw(AD6 B20 A21 AE25)]],
	["pmb8876", "bga293", 293, [qw(EBU_A0 VDDP_MMC VSSP_EBU_4 NC9)], [qw(H2 A13 R8 H5)]],
) {
	my ($cpu, $package, $count, $signals, $balls) = @$case;
	my $pins = $metadata->{cpus}->{$cpu}->{pinouts}->{$package};
	is(scalar keys %$pins, $count, "$package exports all individually labelled balls");
	is_deeply([@{$pins}{@$signals}], $balls, "$package preserves bus, supply and package pin labels");
}

my $gold2 = $metadata->{cpus}->{pmb8876}->{gpios};
is_deeply([map { $gold2->{$_}->{balls}->{bga293} } qw(DIF_D5 DIF_D7 MMCI_DAT0 MMCI_DAT1 MMCI_DAT2 MMCI_DAT3)],
	[qw(A5 C6 C12 D12 B12 A12)], "PMB8876 BGA293 data bus balls");
is_deeply($gold2->{PIN42}->{balls}, {}, "Unknown pins have no coordinates");
my ($rx) = grep { $_->{alias} && $_->{alias} eq "AC_RX" } @{$metadata->{boards}->{"siemens-e71"}->{gpios}};
my $signal = $gold2->{$rx->{orig_name}};
is_deeply([@$signal{qw(id name)}, $signal->{balls}->{bga293}], [11, "USART0_RXD", "G1"],
	"E71 AC_RX resolves to the CPU pin by canonical name");
is_deeply($signal->{alt}->[-1], {id => 5, name => "MMCI:CLK", flags => "O"},
	"USART0_RXD retains its ALT4 MMCI clock output");

my @warnings;
{
	local $SIG{__WARN__} = sub { push @warnings, @_ };
	Sie::CpuMetadata->new("pmb8875");
	Sie::CpuMetadata->new("pmb8875");
}
is(scalar @warnings, 1, "Dedicated package pins do not cause GPIO warnings on repeated loads");
like($warnings[0], qr/pmb8875-bga345[.]cfg:\d+: warning: no matching GPIO for USART0_CTS2 \(AD19\)/,
	"Unmapped CTS2 still reports its coordinate");

my $dir = tempdir(CLEANUP => 1);
mkdir "$dir/pinout" or die $!;
{
	my $cpu = Sie::CpuMetadata->new("generic");
	local *Sie::CpuMetadata::getDataDir = sub { $dir };
	for my $ball (qw(ZZ999 A4 A2)) {
		open my $cfg, ">", "$dir/pinout/generic-test.cfg" or die $!;
		print $cfg ".row\tA\tX.X\n.ball\tSIGNAL\t$ball\n";
		close $cfg or die $!;
		eval { $cpu->loadPinout("test") };
		like($@, qr/invalid ball $ball for SIGNAL/, "Reject unpopulated or out-of-range ball $ball");
	}
}

done_testing();

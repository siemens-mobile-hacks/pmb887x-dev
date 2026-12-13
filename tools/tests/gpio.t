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
		my @names = sort grep { !/^PIN\d+$/ } keys %{$cpu->{gpios}};
		my %coordinates = map { $_ => $cpu->{gpios}->{$_}->{balls}->{$package} } @names;
		my %expected = map { $_ => $pins->{$_} } grep { exists $pins->{$_} } @names;
		is_deeply(\%coordinates, \%expected, "$cpu_name $package maps all named GPIOs");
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
	["pmb8875", "bga297", 297, [qw(J7 J8 M7 N8 P7)]],
	["pmb8875", "bga345", 264, [qw(J3 P3 V3 Y3 AC7)]],
	["pmb8876", "bga293", 293, [qw(J1 W2 W7)]],
) {
	my ($cpu, $package, $count, $ebu) = @$case;
	my $pins = $metadata->{cpus}->{$cpu}->{pinouts}->{$package};
	my %balls = map { $_ => 1 } map { ref $_ ? @$_ : $_ } values %$pins;
	is(scalar keys %balls, $count, "$package exports all individually labelled balls");
	is_deeply($pins->{VDDP_EBU}, $ebu, "$package groups the EBU supply balls");
}

my $pan = $lite->{pinouts}->{bga297};
is_deeply([@$pan{qw(EBU_A[0] AGND_SENSE)}], [qw(C1 M20)], "Single ball coordinates remain strings");
is_deeply($pan->{VSSP_DIG_CENTRE}, [qw(
	G8 H9 H10 H11 J9 J10 J11 J12 J13 J14 K8 K9 K10 K11 K12 K13 L8 L9 L10 L11 L12 L13 L14
	M9 M10 M11 M12 M13 N9 N10 N11 N12 N13 N14 N15 P11 P12 P13 R13
)], "BGA297 groups the central digital ground balls");
is_deeply($pan->{RESERVED}, [qw(A1 A21 AA1 AA20 AA21 G7 G15 R7 R15 V19 W19 Y20)], "BGA297 reserved balls");

my $pins = $metadata->{cpus}->{pmb8876}->{pinouts}->{bga293};
is_deeply($pins->{RESERVED}, [qw(A1 A19 W1 W14 W19)], "BGA293 groups the BALL labels as RESERVED");
is_deeply($pins->{NC}, [qw(U15 R11 L5 H5)], "BGA293 keeps NC separate from RESERVED");
is_deeply([@$pins{qw(PAOUT1 PAOUT2)}], [[qw(L12 M11)], [qw(J12 K12)]], "PA output channels stay distinct");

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

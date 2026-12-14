use strict;
use warnings;
use FindBin;
use File::Temp qw(tempdir);
use lib "$FindBin::Bin/../lib";
use Sie::BoardMetadata;
use Sie::CpuMetadata;
use JSON::PP;
use Test::More;

sub read_metadata {
	my ($file, $script) = @_;
	my $fp;
	if (defined $file) {
		open $fp, "<", $file or die "$file: $!";
	} else {
		open $fp, "-|", $^X, "$FindBin::Bin/../$script" or die "$script: $!";
	}
	my $data = decode_json(do { local $/; <$fp> });
	close $fp or die "Cannot read $script output";
	return $data;
}

my $metadata = read_metadata($ARGV[0], "gen_json.pl");
my $boards = read_metadata($ARGV[1], "gen_boards.pl")->{boards};

for my $cpu_name (sort keys %{$metadata->{cpus}}) {
	my $cpu = $metadata->{cpus}->{$cpu_name};
	for my $package (sort keys %{$cpu->{pinouts}}) {
		my $pins = $cpu->{pinouts}->{$package};
		my @names = grep { !/^PIN\d+$/ } keys %{$cpu->{gpios}};
		my %groups = map { $_ => $cpu->{gpios}->{$_}->{group} } @names;
		my %expected = map { $_ => $pins->{$_}->{group} } grep { exists $pins->{$_} } @names;
		is_deeply(\%groups, \%expected, "$cpu_name $package maps all named GPIOs to their pin groups");
	}
}

my $lite = $metadata->{cpus}->{pmb8875};
my $gpio = $lite->{gpios};
is_deeply([sort keys %{$gpio->{USART0_RXD}}], [qw(alt group id name)], "CPU GPIOs omit board and package data");
is($gpio->{USART0_CTS}->{id}, 14, "GPIO14 uses the canonical USART0_CTS name");
is_deeply($lite->{pinouts}->{bga297}->{USART0_CTS}, {group => "USART", balls => ["Y15"]}, "BGA297 CTS ball");
my $large = $lite->{pinouts}->{bga345};
is_deeply([map { $large->{$_}->{balls} } qw(USART0_CTS USART0_CTS2)], [["AD18"], ["AD19"]],
	"BGA345 keeps USART0_CTS2 separate from USART0_CTS");
is($gpio->{I2S3_TX}->{group}, "I2S", "Pins without ALT functions inherit their package group");

for my $case (
	["pmb8875", "bga297", 297, [qw(J7 J8 M7 N8 P7)]],
	["pmb8875", "bga345", 264, [qw(J3 P3 V3 Y3 AC7)]],
	["pmb8876", "bga293", 293, [qw(J1 W2 W7)]],
) {
	my ($cpu, $package, $count, $ebu) = @$case;
	my $pins = $metadata->{cpus}->{$cpu}->{pinouts}->{$package};
	my %balls = map { $_ => 1 } map { @{$_->{balls}} } values %$pins;
	is(scalar keys %balls, $count, "$package exports all individually labelled balls");
	is_deeply($pins->{VDDP_EBU}, {group => "POWER", balls => $ebu}, "$package groups the EBU supply balls");
}

my $pan = $lite->{pinouts}->{bga297};
is_deeply([map { $pan->{$_}->{balls} } qw(EBU_A0 EBU_A21 EBU_AD15 TRACEPKT7 AGND_SENSE)],
	[["C1"], ["M2"], ["W7"], ["W10"], ["M20"]],
	"BGA297 uses canonical bus names and single ball coordinates");
is_deeply($pan->{VSSP_DIG_CENTRE}->{balls}, [qw(
	G8 H9 H10 H11 J9 J10 J11 J12 J13 J14 K8 K9 K10 K11 K12 K13 L8 L9 L10 L11 L12 L13 L14
	M9 M10 M11 M12 M13 N9 N10 N11 N12 N13 N14 N15 P11 P12 P13 R13
)], "BGA297 groups the central digital ground balls");
is_deeply($pan->{RESERVED}->{balls}, [qw(A1 A21 AA1 AA20 AA21 G7 G15 R7 R15 V19 W19 Y20)], "BGA297 reserved balls");

my $pins = $metadata->{cpus}->{pmb8876}->{pinouts}->{bga293};
is_deeply($pins->{RESERVED}->{balls}, [qw(A1 A19 W1 W14 W19)], "BGA293 groups the BALL labels as RESERVED");
is_deeply($pins->{NC}->{balls}, [qw(U15 R11 L5 H5)], "BGA293 keeps NC separate from RESERVED");
is_deeply([map { $pins->{$_}->{balls} } qw(PAOUT1 PAOUT2)], [[qw(L12 M11)], [qw(J12 K12)]],
	"PA output channels stay distinct");

my @mmci = sort grep { $pins->{$_}->{group} eq "MMCI" } keys %$pins;
is_deeply(\@mmci, [qw(MMCI_CLK MMCI_CMD MMCI_DAT0 MMCI_DAT1 MMCI_DAT2 MMCI_DAT3)],
	"MMCI contains the six dedicated bus signals");
is_deeply([map { $pins->{$_}->{group} } qw(EBU_A21 MICN1 VDDP_MMC VSSP_EBU)], [qw(EBU ANALOG POWER GROUND)],
	"Pin groups distinguish peripheral signals from supplies");

my $gold2 = $metadata->{cpus}->{pmb8876}->{gpios};
is_deeply([map { $pins->{$_}->{balls}->[0] } qw(DIF_D5 DIF_D7 MMCI_DAT0 MMCI_DAT1 MMCI_DAT2 MMCI_DAT3)],
	[qw(A5 C6 C12 D12 B12 A12)], "PMB8876 BGA293 data bus balls");
is($gold2->{PIN42}->{group}, "GPIO", "An unidentified pin retains the generic GPIO group");
my ($rx) = grep { $_->{alias} && $_->{alias} eq "AC_RX" } @{$metadata->{boards}->{"siemens-e71"}->{gpios}};
my $signal = $gold2->{$rx->{orig_name}};
is_deeply([@$signal{qw(id name group)}, $pins->{$signal->{name}}->{balls}], [11, "USART0_RXD", "USART", ["G1"]],
	"E71 AC_RX resolves to the CPU pin by canonical name");
is_deeply($signal->{alt}, [
	{id => 0, group => "GPIO", name => "GPIO", flags => "IO"},
	{id => 1, group => "USART", name => "USART0:RXD", flags => "I"},
	{id => 4, group => "EXTI", name => "SCU:EXTI2", flags => "I"},
	{id => 5, group => "MMCI", name => "MMCI:CLK", flags => "O"},
], "USART0_RXD preserves full ALT names and groups them by function");

for my $case (["USART1_RXD", "USART", "USART1:RXD"], ["I2S2_RX", "I2S", "DSP:I2S2_RX"]) {
	my ($name, $group, $function) = @$case;
	my $pin = $gold2->{$name};
	my $alt = $pin->{alt}->[1];
	is_deeply([@$pin{qw(group name)}, @$alt{qw(group name)}], [$group, $name, $group, $function],
		"$name and its primary ALT share a function group and retain their full names");
}

for my $case (
	["apple-iphone-2g", 52, "BB_I2C_SDA"],
	["apple-iphone-2g", 54, "BB_I2C_SCL"],
	["lg-ke260", 22, "TF_EN"],
	["lg-ke600", 18, "JOG_DISK_A"],
	["lg-ke770", 54, "TF_EN"],
	["lg-ke820", 109, "USB_EOC"],
	["lg-ke850", 50, "TP_ATTN"],
	["lg-ke850", 78, "MM_AD0"],
	["lg-ke970", 39, "TF_DAT1"],
	["lg-ke970", 99, "USB_CHG_EN"],
	["lg-ke800", 33, "TOUCH_EN"],
	["lg-ke800", 109, "TOUCH_CLK"],
	["lg-ke800", 111, "EL_KEY_BACKLIGHT"],
	["siemens-c65", 16, "IR_AC_RX"],
	["siemens-cf75", 16, "IR_BT_RX"],
	["siemens-m75", 35, "BT_PCM_CLK"],
	["siemens-e71", 101, "DISP_VD"],
	["siemens-s68", 100, "DISP_VD"],
	["siemens-s75", 17, "IR_TX"],
	["siemens-el71", 39, "OPEN_CLOSE_SW2"],
	["siemens-el71", 99, "OPEN_CLOSE_SW1"],
) {
	my ($board, $id, $alias) = @$case;
	my @ids = map { $_->{id} } grep { ($_->{alias} // "") eq $alias } @{$metadata->{boards}->{$board}->{gpios}};
	is_deeply(\@ids, [$id], "$board $alias resolves only to GPIO$id");
}

for my $board (qw(lg-ke260 lg-ke600 lg-ke770 lg-ke820 lg-ke850)) {
	my $devices = Sie::BoardMetadata->new($board)->{peripherals};
	my $detect = $board eq "lg-ke820" || $board eq "lg-ke850"
		? { cd => "TF_DETECT" }
		: { present => ["TF_DAT3", "TF_DETECT"] };
	is_deeply($devices->{SD_SLOT}->{out}, $detect, "$board uses the correct card detect polarity");

	my $cables = $devices->{IO_CONNECTOR}->{accessories};
	my @vbus = sort grep { $cables->{$_}->{gpio}->{"PMIC:VBUS"} } keys %$cables;
	is_deeply(\@vbus, ["usb-cable"], "$board only supplies VBUS over USB");
	is($cables->{"usb-cable"}->{port}->{"USB_PORT:device"}, "USB:USB", "$board routes USB through the cable");
	is_deeply([@{$devices->{PMIC}->{out}}{qw(LUSB PULLUP)}], ["USB_PORT:power", "USB_PORT:pullup"],
		"$board PMIC controls USB power and pull-up");
}

my %cpu_pins;
for my $board (sort keys %$boards) {
	my $hw = $boards->{$board};
	my $cpu = $hw->{chips}->{$hw->{cpu}};
	my $model = $metadata->{boards}->{$board}->{cpu};
	ok($model && index($cpu->{type}, "$model-") == 0, "$board matches the emulator CPU");
	$cpu_pins{$board} = $cpu->{pins};
}

is_deeply($boards->{"siemens-c65"}->{chips}->{Z1500}->{pins}->{NC}, {test_points => ["SW_TP1505"]},
	"C65 routes the sole NC ball of Z1500 to a test point");
is_deeply($boards->{"siemens-s68"}->{chips}->{D1250}->{pins}->{D_CLK2},
	{unused => JSON::PP::true, test_points => ["SW_TP1280"]}, "S68 memory clock 2 ends at its test pad");
ok(!exists $cpu_pins{"siemens-sl75"}->{EBU_AD14} && !exists $boards->{"siemens-sl75"}->{chips}->{D1250}->{pins}->{D14},
	"SL75 SW_TP1201 belongs to unnamed H5, not data bit 14");
my $fm = $boards->{"lg-ke600"}->{chips}->{U303}->{pins};
is_deeply([map { $_->{test_points} } ($fm->{GPIO1}, $fm->{GPIO2}, $cpu_pins{"lg-ke600"}->{DSPOUT0})],
	[["TP310"], ["TP311"], ["TP311"]], "KE600 FM interrupt shares the GPIO2 pad with the CPU");
my $bt = $boards->{"siemens-e71"}->{chips}->{D5100}->{pins};
is_deeply($bt->{HCI_RX}, {test_points => ["SW_TP5100"]}, "E71 Bluetooth uses its own signal names");
is_deeply($bt->{IO4}, {unused => JSON::PP::true}, "E71 Bluetooth open input");
my $e71 = $cpu_pins{"siemens-e71"};
is_deeply($e71->{I2S1_CLK1}, {unused => JSON::PP::true, test_points => ["SW_TP1094"]},
	"E71 exposes a test-only signal under its CPU name");
is_deeply($e71->{MMCI_DAT3}, {unused => JSON::PP::true}, "E71 keeps unused pins inherited from the base");
is_deeply($e71->{VDD_BB}, {test_points => ["SW_TP1092", "TP1309"]}, "E71 shares two test points on VDD_BB");
is_deeply($e71->{EP_PA1}, {test_points => ["SW_TP1045"], unused => JSON::PP::true},
	"E71 combines the open ball and the test-only ball of EP_PA1");
my $c65 = $cpu_pins{"siemens-c65"};
is_deeply([map { $c65->{$_}->{test_points} } qw(USART0_CTS USART0_CTS2)], [["SW_TP1502"], ["SW_TP1502"]],
	"C65 shares a test point across both CPU CTS inputs");
ok(!exists $cpu_pins{"lg-ke260"}->{EP_N1}, "A single open ball does not make EP_N1 unused");

is_deeply($cpu_pins{"siemens-sk65"}->{I2S3_CLK},
	{unused => JSON::PP::true, test_points => ["SW_TP1000"]}, "SK65 B15 ends at the test pad next to R1098");
is_deeply($cpu_pins{"panasonic-vs7"}->{I2S2_RX},
	{unused => JSON::PP::true, test_points => ["TP502"]}, "VS3 DAI_RX only reaches TP502 through R550");

my @collisions;
for my $board (sort keys %{$metadata->{boards}}) {
	my $config = $metadata->{boards}->{$board};
	my $gpios = $config->{gpios};
	my %names = map { $_->{orig_name} => 1 } @$gpios;
	for my $gpio (@$gpios) {
		my $alias = $gpio->{alias} or next;
		push @collisions, "$board $alias" if $names{$alias}++;
	}
}
is_deeply(\@collisions, [], "Board aliases resolve unambiguously alongside CPU names");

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
		print $cfg ".row\tA\tX.X\n.group\tTEST\n.ball\tSIGNAL\t$ball\n";
		close $cfg or die $!;
		eval { $cpu->loadPinout("test") };
		like($@, qr/invalid ball $ball for SIGNAL/, "Reject unpopulated or out-of-range ball $ball");
	}

	open my $cfg, ">", "$dir/pinout/generic-test.cfg" or die $!;
	print $cfg ".row A XX\n.group POWER\n.ball VDD A1 -\n.group GROUND\n.ball VDD A2 -\n";
	close $cfg or die $!;
	eval { $cpu->loadPinout("test") };
	like($@, qr/conflicting groups for VDD/, "All balls of a signal must share one group");
}

done_testing();

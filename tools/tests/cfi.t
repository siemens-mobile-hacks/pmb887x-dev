use strict;
use warnings;
use FindBin;
use lib "$FindBin::Bin/../lib";
use Sie::BoardMetadata;
use Sie::CFI;
use Test::More;

my $board = Sie::BoardMetadata->new("apple-iphone-2g");
my $flash = $board->{peripherals}->{FLASH0};
is($flash->{ebu}->{cs}, 0, "M68 radio U1 NOR uses CS0");
is_deeply($flash->{props}, { vid => 0x0089, pid => 0x8862 }, "M68 uses the top-parameter W18");

my ($chip) = grep { $_->{vid} == 0x0089 && $_->{pid}->[0] == 0x8862 } Sie::CFI::loadFlashes();
my $cfi = $chip->{cfi};
is_deeply([@$cfi{qw(pri_vendor pri_addr max_buffer_size timeout_buffer_program timeout_chip_erase)}],
	[3, 0x39, 0, 0, 0], "W18 uses Intel Standard without buffered writes or chip erase");
is_deeply([map { [$_->{blocks}, $_->{block_size}] } @{$cfi->{erase_regions}}],
	[[63, 65536], [8, 8192]], "W18 parameter blocks occupy the last 64 KiB");
is(substr($chip->{cfi_bin}, 0x35 - 0x10), "\0" x 4, "Table 37 reserves four zero words before PRI");

my $pri = $chip->{pri};
is(length($chip->{pri_bin}), 0x77 - 0x39, "W18 PRI ends at word 0x76");
is_deeply([map { $_->{identical_banks} } @{$pri->{regions}}], [7, 1], "Seven main banks precede the mixed bank");
is_deeply([map { $_->{options}->{max_continuous_sync_reads} } @{$pri->{sync_mode_conf}}[0..2]],
	[4, 8, 16], "W18 fixed burst lengths count words");

done_testing();

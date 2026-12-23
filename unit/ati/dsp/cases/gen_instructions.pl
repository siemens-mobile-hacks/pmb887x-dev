#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

use constant {
	PS_EXCM => 0x10,
	PS_UM => 0x20,
	PS_WOE => 0x40000,
};

my @operand_pairs = (
	[ 0x00000000, 0x00000000 ], [ 0x00000000, 0x00000001 ], [ 0x00000001, 0x00000000 ], [ 0x00000001, 0xFFFFFFFF ],
	[ 0xFFFFFFFF, 0x00000001 ], [ 0xFFFFFFFF, 0xFFFFFFFF ], [ 0x7FFFFFFF, 0x00000001 ], [ 0x80000000, 0xFFFFFFFF ],
	[ 0x80000000, 0x80000000 ], [ 0x7FFFFFFF, 0x80000000 ], [ 0x80000000, 0x7FFFFFFF ], [ 0x12345678, 0x9ABCDEF0 ],
	[ 0xAAAAAAAA, 0x55555555 ], [ 0x0000FFFF, 0xFFFF0000 ], [ 0xDEADBEEF, 0xDEADBEEF ], [ 0x20000000, 0x40000000 ],
);
my @values = (
	0x00000000, 0x00000001, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0x00008000, 0xFFFF7FFF, 0x00000080, 0x12345678, 0x9ABCDEF0,
	0x00010000, 0xC0000000, 0x40000000,
);
my @b4const = (-1, 1 .. 8, 10, 12, 16, 32, 64, 128, 256);
my @b4constu = (32768, 65536, 2 .. 8, 10, 12, 16, 32, 64, 128, 256);

sub hex_name {
	return join ', ', map { sprintf '%08X', $_ & 0xFFFFFFFF } @_;
}

# extui a4, a2; the assembler rejects fields that reach above bit 31.
sub extui {
	my ($shift, $width) = @_;
	return sprintf '.byte 0x20, 0x%02X, 0x%02X', 0x40 | ($shift & 15), (($width - 1) << 4) | 4 | ($shift >> 4);
}

sub add_three_operand_cases {
	my ($op) = @_;
	add_case("$op ".hex_name(@$_), { a2 => $_->[0], a3 => $_->[1] }, "$op a4, a2, a3") for @operand_pairs;
	my %state = (a0 => 0x13579BDF, a2 => 0x12345678, a3 => 0x9ABCDEF0, a15 => 0x80000001);
	add_case("$op $_", \%state, "$op $_") for 'a2, a2, a3', 'a3, a2, a3', 'a4, a2, a2', 'a2, a2, a2', 'a0, a15, a0',
		'a15, a0, a15';
}

add_three_operand_cases($_) for qw(
	add addx2 addx4 addx8 sub subx2 subx4 subx8 and or xor min max minu maxu moveqz movnez movltz movgez
);
for my $pair (@operand_pairs) {
	add_case('add.n '.hex_name(@$pair), { a2 => $pair->[0], a3 => $pair->[1] }, 'add.n a4, a2, a3');
}

for my $op (qw(neg abs nsa nsau mov.n)) {
	add_case("$op ".hex_name($_), { a2 => $_ }, "$op a4, a2") for @values;
	add_case("$op in place", { a2 => 0x80000001 }, "$op a2, a2");
}
for my $bit (0 .. 31) {
	add_case("nsa bit $bit", { a2 => 1 << $bit }, 'nsa a4, a2');
	add_case("nsa negative bit $bit", { a2 => ~(1 << $bit) & 0xFFFFFFFF }, 'nsa a4, a2');
	add_case("nsau bit $bit", { a2 => 1 << $bit }, 'nsau a4, a2');
}
for my $bit (7 .. 22) {
	add_case("sext $bit ".hex_name($_), { a2 => $_ }, "sext a4, a2, $bit") for 0x55555555, 0xAAAAAAAA, 1 << $bit;
}
for my $shift (0 .. 31) {
	add_case("extui shift $shift width $_", { a2 => 0x9ABCDEF7 }, extui($shift, $_)) for 1, 5, 16;
}
add_case("extui width $_", { a2 => 0xFFFFFFFF }, "extui a4, a2, 9, $_") for 1 .. 16;

for my $immediate (-2048, -1025, -129, -128, -1, 0, 1, 127, 128, 1024, 2047) {
	add_case("movi $immediate", {}, "movi a4, $immediate");
}
add_case("movi.n $_", {}, "movi.n a4, $_") for -32, -31, -1, 0, 1, 31, 32, 63, 64, 95;
for my $immediate (-128, -1, 0, 1, 127) {
	add_case("addi $immediate ".hex_name($_), { a2 => $_ }, "addi a4, a2, $immediate") for 0, 0x7FFFFFFF, 0x80000000;
}
for my $immediate (-32768, -256, 0, 256, 32512) {
	add_case("addmi $immediate ".hex_name($_), { a2 => $_ }, "addmi a4, a2, $immediate") for 0, 0x7FFFFFFF, 0x80000000;
}
add_case("addi.n $_", { a2 => 0x7FFFFFFF }, "addi.n a4, a2, $_") for -1, 1 .. 15;

add_case("slli $_", { a2 => 0x9ABCDEF7 }, "slli a4, a2, $_") for 1 .. 31;
add_case("srli $_", { a2 => 0x9ABCDEF7 }, "srli a4, a2, $_") for 0 .. 15;
for my $shift (0 .. 31) {
	add_case("srai $shift ".hex_name($_), { a2 => $_ }, "srai a4, a2, $shift") for 0x9ABCDEF7, 0x65432108;
	add_case("ssai $shift", { sar => 32 - $shift }, "ssai $shift");
}
for my $sar (0 .. 63) {
	my %state = (sar => $sar, a2 => 0x9ABCDEF7, a3 => 0x13579BDF);
	add_case("$_ sar $sar", \%state, "$_ a4, a2") for qw(sll srl sra);
	add_case("src sar $sar", \%state, 'src a4, a2, a3');
}
for my $op (qw(ssr ssl ssa8l ssa8b)) {
	add_case("$op ".hex_name($_), { a2 => $_, sar => 17 }, "$op a2") for 0 .. 4, 8, 16, 30 .. 33, 63, 0xFFFFFFFF, 0x80000000;
}

for my $load ([ 'l8ui', 1 ], [ 'l16ui', 2 ], [ 'l16si', 2 ], [ 'l32i', 4 ], [ 'l32i.n', 4 ]) {
	my ($op, $size) = @$load;
	add_case("$op address +$_", { a2 => "{data} + $_" }, "$op a4, a2, 0") for 0 .. 11;
	my $far = ($op eq 'l32i.n' ? 15 : 255) * $size;
	add_case("$op offset $far", { a2 => "{data} + 8 - $far" }, "$op a4, a2, $far");
	add_case("$op unaligned offset", { a2 => '{data} + 3' }, "$op a4, a2, ".$size * 3);
	add_case("$op into the pointer", { a2 => '{data} + 4' }, "$op a2, a2, $size");
}
for my $store ([ 's8i', 1 ], [ 's16i', 2 ], [ 's32i', 4 ], [ 's32i.n', 4 ]) {
	my ($op, $size) = @$store;
	add_case("$op address +$_", { a2 => "{data} + $_", a4 => 0x12345678 }, "$op a4, a2, 0") for 0 .. 11;
	my $far = ($op eq 's32i.n' ? 15 : 255) * $size;
	add_case("$op offset $far", { a2 => "{data} + 8 - $far", a4 => 0x9ABCDEF0 }, "$op a4, a2, $far");
	add_case("$op unaligned offset", { a2 => '{data} + 3', a4 => 0x9ABCDEF0 }, "$op a4, a2, ".$size * 3);
	add_case("$op of the pointer", { a2 => '{data} + 4' }, "$op a2, a2, $size");
	add_case("$op then a load", { a2 => '{data} + 4', a4 => 0x9ABCDEF0 }, [ "$op a4, a2, 0", 'l32i a5, a2, 0' ]);
}
for my $offset (map { $_ * -4 } 1 .. 16) {
	add_case("l32e $offset", { a2 => '{data} + 64' }, "l32e a4, a2, $offset");
	add_case("s32e $offset", { a2 => '{data} + 64', a4 => 0x12345678 }, "s32e a4, a2, $offset");
}
for my $offset (0 .. 3) {
	add_case("l32r from offset $offset", {}, "l32r a4, {literal}", entry => 0x40 + $offset,
		before => [ '.long 0x11111111, 0x22222222', 'literal: .long 0x12345678', '.long 0x44444444' ]);
}
add_case('l32r of the word before the code', {}, 'l32r a4, {literal}', before => [ '.space 0x3C', 'literal: .long 0x89ABCDEF' ]);

# A taken branch skips the first movi.n; the final state shows both.
sub add_branch_case {
	my ($name, $state, $branch) = @_;
	add_case($name, $state, [ "$branch, {taken}", 'movi.n a8, 1', 'taken: movi.n a9, 1' ]);
}

for my $op (qw(beq bne blt bge bltu bgeu bany bnone ball bnall)) {
	add_branch_case("$op ".hex_name(@$_), { a2 => $_->[0], a3 => $_->[1] }, "$op a2, a3") for @operand_pairs;
}
for my $op (qw(beqz bnez bltz bgez beqz.n bnez.n)) {
	add_branch_case("$op ".hex_name($_), { a2 => $_ }, "$op a2") for @values;
}
for my $immediate (@b4const) {
	for my $op (qw(beqi bnei blti bgei)) {
		add_branch_case("$op $immediate with ".hex_name($_), { a2 => $_ }, "$op a2, $immediate")
			for $immediate - 1, $immediate, $immediate + 1;
	}
}
for my $immediate (@b4constu) {
	for my $op (qw(bltui bgeui)) {
		add_branch_case("$op $immediate with ".hex_name($_), { a2 => $_ }, "$op a2, $immediate")
			for $immediate - 1, $immediate, $immediate + 1, 0x80000000 + $immediate;
	}
}
for my $bit (0 .. 31) {
	for my $value (1 << $bit, ~(1 << $bit)) {
		add_branch_case("$_ $bit with ".hex_name($value), { a2 => $value }, "$_ a2, $bit") for qw(bbci bbsi);
		add_branch_case("$_ bit $bit with ".hex_name($value), { a2 => $value, a3 => 0xFFFFFFE0 + $bit }, "$_ a2, a3") for qw(bbc bbs);
	}
}
for my $branch ([ 'beq a2, a2', 124, -100 ], [ 'beqi a2, 1', 124, -100 ], [ 'beqz a3', 200, -60 ], [ 'beqz.n a3', 61, 0 ],
	[ 'j', 200, -60 ]) {
	my ($op, $forward, $backward) = @$branch;
	my %state = (a2 => 1, a3 => 0);
	my $separator = $op eq 'j' ? ' ' : ', ';
	my $space = $forward - 4;
	add_case("$op forward", \%state, [ "$op$separator\{target}", ".space $space", 'target: movi.n a9, 1' ]);
	next if $backward == 0;
	my $start = 0x80 + $backward;
	add_case("$op backward", \%state, "$op$separator\{target}", entry => 0x80,
		before => [ ".space $start", 'target: movi.n a9, 1' ]);
}
for my $offset (0 .. 3) {
	add_case("jx to offset $offset", { a2 => '{target}' }, [ 'jx a2', ".space 5 + $offset", 'target: movi.n a9, 1' ]);
	add_case("callx0 to offset $offset", { a2 => '{target}' }, [ 'callx0 a2', ".space 5 + $offset", 'target: movi.n a9, 1' ]);
	add_case("ret to offset $offset", { a0 => '{target}' }, [ 'ret', ".space 5 + $offset", 'target: movi.n a9, 1' ]);
	add_case("ret.n to offset $offset", { a0 => '{target}' }, [ 'ret.n', ".space 6 + $offset", 'target: movi.n a9, 1' ]);
	add_case("call0 from offset $offset", {}, [ 'call0 {target}', '.balign 4, 0', '.space 8', 'target: movi.n a9, 1' ],
		entry => 0x40 + $offset);
	add_case("jx from offset $offset", { a2 => '{target}' }, [ 'jx a2', '.space 5', 'target: movi.n a9, 1' ],
		entry => 0x40 + $offset);
}
add_case('callx0 a0', { a0 => '{target}' }, [ 'callx0 a0', '.space 5', 'target: movi.n a9, 1' ]);
add_case('call0 and ret', {}, [ 'call0 {function}', 'movi.n a8, 1', 'j {end}', '.balign 4, 0', 'function: movi.n a9, 1',
	'ret', 'end: movi.n a10, 1' ]);

my %ps = (
	'user' => PS_WOE | PS_UM,
	'kernel' => PS_WOE,
	'user with EXCM' => PS_WOE | PS_UM | PS_EXCM,
	'kernel with EXCM' => PS_WOE | PS_EXCM,
	'user level 2' => PS_WOE | PS_UM | 2,
	'user level 3' => PS_WOE | PS_UM | 3,
	'kernel level 15' => PS_WOE | 15,
);
for my $mode (sort keys %ps) {
	add_case("$_ in $mode", { ps => $ps{$mode} }, $_) for 'ill', 'ill.n', 'syscall', 'simcall', 'break 1, 2', 'break.n 3';
	add_case("rsil $_ in $mode", { ps => $ps{$mode} }, "rsil a4, $_") for 0, 1, 3, 15;
	my %return = (ps => $ps{$mode}, epc1 => '{target}', depc => '{target}');
	add_case("$_ in $mode", \%return, [ $_, '.space 5', 'target: movi.n a9, 1' ]) for qw(rfe rfde);
}
for my $level (2, 3) {
	for my $eps (0x60F05, 0x40020, 0x40030, 0x00023) {
		add_case(sprintf('rfi %u with EPS %05X', $level, $eps), { ps => 0x4001F, "epc$level" => '{target}', "eps$level" => $eps },
			[ "rfi $level", '.space 5', 'target: movi.n a9, 1' ]);
	}
}
add_case($_, {}, [ $_, 'movi.n a9, 1' ]) for qw(isync rsync esync dsync excw memw nop.n);
for my $offset (0 .. 3) {
	add_case("wide instructions from offset $offset", {}, [ 'addi a4, a4, 1', 'addi.n a5, a5, 1', 'addi a6, a6, 1' ],
		entry => 0x40 + $offset);
}

corpus_main();

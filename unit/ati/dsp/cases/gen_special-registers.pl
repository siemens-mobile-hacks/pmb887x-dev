#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

# Number and values a program can write without losing control; the program runs with PS.EXCM set.
my %registers = (
	lbeg => [ 0, 0x12345678, 0xFFFFFFFF ],
	lend => [ 1, 0x12345678, 0xFFFFFFFF ],
	lcount => [ 2, 0, 1, 0x80000000, 0xFFFFFFFF ],
	sar => [ 3, 0, 31, 32, 63 ],
	windowbase => [ 72, 0 .. 7 ],
	windowstart => [ 73, 0x01, 0x80, 0xFF ],
	ibreakenable => [ 96, 0 .. 3 ],
	ibreaka0 => [ 128, 0x12345678, 0xFFFFFFFF ],
	ibreaka1 => [ 129, 0x12345678, 0xFFFFFFFF ],
	dbreaka0 => [ 144, 0x12345678, 0xFFFFFFFF ],
	dbreaka1 => [ 145, 0x12345678, 0xFFFFFFFF ],
	dbreakc0 => [ 160, 0x20, 0x3F ],
	dbreakc1 => [ 161, 0x20, 0x3F ],
	epc1 => [ 177, 0x12345678, 0xFFFFFFFF ],
	epc2 => [ 178, 0x12345678, 0xFFFFFFFF ],
	epc3 => [ 179, 0x12345678, 0xFFFFFFFF ],
	depc => [ 192, 0x12345678, 0xFFFFFFFF ],
	eps2 => [ 194, 0x70F2F, 0x00010 ],
	eps3 => [ 195, 0x70F2F, 0x00010 ],
	intenable => [ 228, 0x00, 0x1F ],
	ps => [ 230, 0x70F3F, 0x00010, 0x40032 ],
	exccause => [ 232, 0, 0x3F ],
	icount => [ 236, 0, 0xFFFFFFFE ],
	icountlevel => [ 237, 0, 1 ],
	excvaddr => [ 238, 0x12345678, 0xFFFFFFFF ],
);
# Registers the state monitor needs, that change on their own or that name the core.
my %unstable = map { $_ => 1 } 176, 180, 196, 208 .. 212, 226, 227, 233, 234, 240, 241;

# The dc233c assembler knows only its own special registers.
sub special {
	my ($op, $number) = @_;
	my %codes = (rsr => 0x030000, wsr => 0x130000, xsr => 0x610000);
	my $code = $codes{$op} | ($number << 8) | (2 << 4);
	return sprintf '.byte 0x%02X, 0x%02X, 0x%02X', $code & 0xFF, ($code >> 8) & 0xFF, $code >> 16;
}

for my $name (sort { $registers{$a}[0] <=> $registers{$b}[0] } keys %registers) {
	my ($number, @values) = @{$registers{$name}};
	my %state = (ps => 0x40030, icountlevel => 0);
	my $initial = $name eq 'windowbase' ? 5 : $name eq 'ps' ? 0x40030 : $values[-1];
	add_case("rsr $name", { %state, $name => $initial }, [ special('rsr', $number), 'isync' ]);
	for my $value (@values) {
		my $text = sprintf '%s %08X', $name, $value;
		add_case("wsr $text", { %state, a2 => $value }, [ special('wsr', $number), 'isync', 'movi.n a3, 1' ]);
		add_case("xsr $text", { %state, $name => $values[0], a2 => $value }, [ special('xsr', $number), 'isync', 'movi.n a3, 1' ])
			if $name ne 'ps';
	}
}
for my $number (0 .. 255) {
	next if $unstable{$number} || grep { $_->[0] == $number } values %registers;
	add_case("absent special register $number", { ps => 0x40030, a2 => 0xFFFFFFFF },
		[ special('wsr', $number), 'isync', special('xsr', $number), 'isync', 'mov.n a3, a2', special('rsr', $number) ]);
}
for my $ps (0x00000, 0x40000, 0x40020, 0x60F05, 0x00F0F, 0x40010) {
	add_case(sprintf('wsr PS %05X then a window check', $ps), { ps => 0x40030, windowstart => 0x03, a2 => $ps },
		[ special('wsr', 230), 'rsync', 'or a3, a5, a13' ]);
}
for my $value (0 .. 7) {
	add_case("wsr WINDOWBASE $value then rotw", { ps => 0x40030, a2 => $value },
		[ special('wsr', 72), 'rsync', 'addi a5, a6, 1', 'rotw '.($value - 4), 'rsync', 'addi a7, a8, 1' ]);
}
for my $value (0, 1, 25, 31, 32, 33, 63) {
	add_case("wsr SAR $value then shifts", { a2 => $value, a5 => 0x9ABCDEF7, a6 => 0x13579BDF },
		[ special('wsr', 3), 'esync', 'src a4, a5, a6', 'srl a7, a6', 'sll a8, a5', 'sra a9, a5' ]);
}
add_case('xsr swaps EXCSAVE2 twice', { a2 => 0x12345678, a3 => 0x9ABCDEF0 },
	[ 'wsr a2, excsave2', 'esync', 'xsr a3, excsave2', 'esync', 'rsr a4, excsave2' ]);
for my $level (1 .. 3) {
	add_case("software interrupt with PS level $level", { ps => 0x40020 | $level, a2 => 8, intenable => 8 },
		[ 'wsr a2, intset', 'esync', 'rsr a3, interrupt', 'wsr a2, intclear', 'esync', 'rsr a4, interrupt' ]);
}
add_case('intset takes the interrupt', { a2 => 8, intenable => 8 }, [ 'wsr a2, intset', 'esync', ('addi.n a3, a3, 1') x 6 ]);
add_case('a disabled software interrupt stays pending', { a2 => 8 }, [ 'wsr a2, intset', 'esync', 'movi.n a3, 1' ]);
add_case('intenable takes a pending interrupt', { interrupt => 8, a2 => 8 },
	[ 'wsr a2, intenable', 'esync', ('addi.n a3, a3, 1') x 6 ]);
add_case('rsil 0 takes a pending interrupt', { ps => 0x40021, interrupt => 8, intenable => 8 },
	[ 'rsil a2, 0', ('addi.n a3, a3, 1') x 6 ]);

# User registers: HiFi state at 0 to 9, 11 and 16 to 23.
my %user_registers = (hifi => 1, map({ ("u$_" => 0x00300C05 + $_ * 0x101) } 0 .. 9, 11, 16 .. 23));
for my $number (0 .. 255) {
	add_case("rur, wur, rur of user register $number", { %user_registers, a2 => 0x9ABCDEF7 },
		[ "rur_hifi 3, $number", "wur_hifi 2, $number", "rur_hifi 4, $number" ]);
}

corpus_main();

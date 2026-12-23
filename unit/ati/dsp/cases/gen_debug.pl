#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

use constant {
	PS => 0x40020,
	DBREAK_LOAD => 0x40000000,
	DBREAK_STORE => 0x80000000,
};

my @program = map { $_ % 2 ? "addi.n a$_, a$_, 1" : "addi a$_, a$_, 1" } 6 .. 11;

for my $icountlevel (0 .. 3) {
	for my $remaining (1 .. 7) {
		for my $level (0, 1) {
			add_case("ICOUNT -$remaining, ICOUNTLEVEL $icountlevel, level $level",
				{ ps => PS | $level, icount => -$remaining, icountlevel => $icountlevel }, \@program);
		}
	}
}
for my $remaining (1 .. 5) {
	for my $from (0, 1) {
		for my $to (0, 1) {
			add_case("ICOUNT -$remaining, rsil from $from to $to",
				{ ps => PS | $from, icount => -$remaining, icountlevel => 1 }, [ 'nop.n', "rsil a3, $to", @program ]);
		}
	}
}
for my $remaining (1 .. 20) {
	add_case("ICOUNT -$remaining in a loop", { a4 => 6, icount => -$remaining, icountlevel => 1 },
		[ 'loop a4, {end}', 'addi a5, a5, 1', 'addi.n a6, a6, 1', 'end: addi a7, a7, 1' ], entry => 0x41);
}
for my $code ('ill', 'syscall', 'l32i a3, a2, 0', 's32i a3, a2, 0', 'j {target}', 'call0 {target}') {
	(my $name = $code) =~ s/[{}]//g;
	for my $remaining (1, 2) {
		add_case("ICOUNT -$remaining at $name", { a2 => '{data}', icount => -$remaining, icountlevel => 1 },
			[ $code, '.balign 4, 0', 'target: movi.n a9, 1' ]);
	}
}

# Breakpoints at every address of the program, also inside instructions.
for my $offset (0 .. 15) {
	for my $which (0, 1) {
		add_case("IBREAK$which at +$offset", { ibreakenable => 1 << $which, "ibreaka$which" => "{entry} + $offset" }, \@program);
	}
}
for my $enable (0 .. 3) {
	add_case("two IBREAK registers, enable $enable",
		{ ibreakenable => $enable, ibreaka0 => '{entry} + 8', ibreaka1 => '{entry} + 3' }, \@program);
}
for my $level (0, 1, 2, 3, 15) {
	add_case("IBREAK at level $level", { ps => PS | $level, ibreakenable => 1, ibreaka0 => '{entry}' }, \@program);
}
add_case('IBREAK with PS.EXCM', { ps => PS | 0x10, ibreakenable => 1, ibreaka0 => '{entry}' }, \@program);
add_case("IBREAK at LBEG in pass $_", { a4 => $_, a5 => '{start}' },
	[ 'loop a4, {end}', 'start: addi a6, a6, 1', 'end: wsr a5, ibreaka0', 'movi.n a7, 1', 'wsr a7, ibreakenable', 'isync',
		'j {start}' ], entry => 0x41) for 1, 2;

my %accesses = (
	l8ui => [ 1, DBREAK_LOAD ], l16ui => [ 2, DBREAK_LOAD ], l16si => [ 2, DBREAK_LOAD ], l32i => [ 4, DBREAK_LOAD ],
	'l32i.n' => [ 4, DBREAK_LOAD ], s8i => [ 1, DBREAK_STORE ], s16i => [ 2, DBREAK_STORE ], s32i => [ 4, DBREAK_STORE ],
	's32i.n' => [ 4, DBREAK_STORE ],
);
for my $op (sort keys %accesses) {
	my ($size, $enable) = @{$accesses{$op}};
	my @code = ("$op a3, a2, 0", 'addi a5, a5, 1');
	for my $bits (0 .. 6) {
		my $mask = 0x3F & (0x3F << $bits);
		for my $address (0, 4, 7, 8, 15) {
			add_case(sprintf('DBREAK %u bytes, %s at +%u', 1 << $bits, $op, $address),
				{ a2 => "{data} + $address", dbreaka0 => "({data} + 4) & ".(0xFFFFFFC0 | $mask), dbreakc0 => $enable | $mask }, \@code);
		}
	}
	for my $address (0 .. 5) {
		add_case("DBREAK1 on byte 3, $op at +$address",
			{ a2 => "{data} + $address", dbreaka1 => '{data} + 3', dbreakc1 => $enable | 0x3F }, \@code);
	}
	my %state = (a2 => '{data}', dbreaka0 => '{data}');
	add_case("DBREAK of the other direction, $op", { %state, dbreakc0 => (DBREAK_LOAD | DBREAK_STORE) ^ $enable | 0x3C }, \@code);
	add_case("DBREAK off, $op", { %state, dbreakc0 => 0x3C }, \@code);
	add_case("DBREAK at level 3, $op", { %state, ps => PS | 3, dbreakc0 => $enable | 0x3C }, \@code);
}
add_case('DBREAK on l32e', { a2 => '{data} + 16', dbreaka0 => '{data} + 12', dbreakc0 => DBREAK_LOAD | 0x3C }, 'l32e a3, a2, -4');
add_case('DBREAK on s32e', { a2 => '{data} + 16', dbreaka0 => '{data} + 12', dbreakc0 => DBREAK_STORE | 0x3C }, 's32e a3, a2, -4');
add_case('DBREAK on l32r', { dbreaka0 => '{literal}', dbreakc0 => DBREAK_LOAD | 0x3C }, 'l32r a3, {literal}',
	before => [ 'literal: .long 0x12345678' ]);
add_case("both DBREAK registers match, $_", { a2 => '{data}', dbreaka0 => '{data}', dbreakc0 => 0xC000003C, dbreaka1 => '{data}',
	dbreakc1 => 0xC000003C }, $_) for 'l32i a3, a2, 0', 's32i a3, a2, 0';

# Several events at one instruction.
my @codes = ('ill', 'syscall', 'break 1, 2', 'break.n 3', 'or a3, a13, a3', 's32i a13, a2, 0', 's32i a3, a2, 0', 'movsp a1, a5',
	'retw', 'entry a1, 32');
for my $code (@codes) {
	for my $events (1 .. 7) {
		my @names = ($events & 1 ? 'ICOUNT' : (), $events & 2 ? 'IBREAK' : (), $events & 4 ? 'DBREAK' : ());
		add_case("$code with ".join(' and ', @names), {
			windowstart => 0x09, a2 => '{data}', icount => -1, icountlevel => $events & 1, ibreaka0 => '{entry}',
			ibreakenable => $events >> 1 & 1, dbreaka0 => '{data}', dbreakc0 => $events & 4 ? 0xC000003C : 0,
		}, $code);
	}
	add_case("$code with a level 1 interrupt and IBREAK",
		{ windowstart => 0x09, a2 => '{data}', interrupt => 8, intenable => 8, ibreaka0 => '{entry}', ibreakenable => 1 }, $code);
}
for my $level (0, 1, 2, 3) {
	add_case("break 1, 2 at level $level", { ps => PS | $level }, [ 'break 1, 2', 'movi.n a3, 1' ]);
	add_case("break.n 1 at level $level", { ps => PS | $level }, [ 'break.n 1', 'movi.n a3, 1' ]);
}

corpus_main();

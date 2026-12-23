#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

# LBEG is 0 or 1 modulo 4 behind a loop instruction here, as a wide first instruction needs.
use constant LOOP_ENTRY => 0x41;

sub add_loop_case {
	my ($name, $state, $code, %options) = @_;
	add_case($name, $state, $code, entry => LOOP_ENTRY, %options);
}

my %pointer = (a4 => '{data} + 8', a5 => 0xFFFFFFFF, a7 => 0x01010101);

# Every kind of instruction the manual allows at the end of a loop.
my @last_instructions = (
	'add a6, a6, a7', 'add.n a6, a6, a7', 'nop.n', 'l32i a6, a4, 8', 's32i a6, a4, 12', 's8i a6, a4, 1', 'beq a3, a5, {out}',
	'bnez a2, {out}', 'beqz.n a5, {out}', 'addi a3, a3, 1', 'memw', 'rsil a6, 2', 'rotw 0', 'ill', 'syscall', 'ill.n',
	'src a6, a6, a7', 'movnez a6, a7, a5',
);
for my $last (@last_instructions) {
	(my $name = $last) =~ s/[{}]//g;
	for my $count (1, 2, 5) {
		for my $fillers (0, 1, 3) {
			add_loop_case("loop $count ends with $name after $fillers", { %pointer, a2 => 0, a3 => $count }, [
				'loop a3, {end}', ('addi.n a8, a8, 1') x $fillers, $last, 'end: addi a12, a12, 1', 'ill', 'out: movi.n a13, 1',
			]);
		}
	}
}

for my $count (0, 1, 2, 3, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFF) {
	for my $op (qw(loop loopnez loopgtz)) {
		add_loop_case(sprintf('%s count %08X leaves in the first pass', $op, $count), { a3 => $count },
			[ "$op a3, {end}", 'j {out}', 'nop.n', 'end: movi.n a12, 1', 'ill', 'out: movi.n a13, 1' ]);
		next if $count > 3 && $op ne 'loopgtz' || $op eq 'loop' && $count == 0 || $count == 0x7FFFFFFF;
		add_loop_case(sprintf('%s count %08X', $op, $count), { a3 => $count },
			[ "$op a3, {end}", 'addi a8, a8, 1', 'end: movi.n a12, 1' ]);
	}
}

for my $start (1, 2, 5, 6) {
	for my $fillers (0 .. 7) {
		add_loop_case("loop at +$start with $fillers narrow instructions", { a3 => 3 },
			[ 'loop a3, {end}', ('addi.n a8, a8, 1') x $fillers, 'addi a9, a9, 1', 'end: movi.n a12, 1' ], entry => 0x40 + $start);
	}
}
# The loop crosses the end of a cache line.
for my $entry (grep { $_ % 4 == 1 || $_ % 4 == 2 } 0x70 .. 0x7F) {
	add_loop_case(sprintf('loop at +%02X across a line', $entry), { a3 => 4 },
		[ 'loop a3, {end}', 'addi a8, a8, 1', 'addi.n a9, a9, 1', 'addi a10, a10, 1', 'end: movi.n a12, 1' ], entry => $entry);
}
add_loop_case('loop of 250 bytes', { a3 => 3 }, [ 'loop a3, {end}', ('addi.n a8, a8, 1') x 125, 'end: movi.n a12, 1' ]);

# Loop registers set before the program: eight 2-byte instructions, addresses relative to the first one.
my @loop_states = (
	[ 'LEND after the first instruction', 0, 2, 3, 0x40020 ],
	[ 'LBEG after LEND skips code', 12, 4, 1, 0x40020 ],
	[ 'LCOUNT 0', 0, 8, 0, 0x40020 ],
	[ 'PS.EXCM turns loops off', 0, 8, 3, 0x40030 ],
	[ 'LEND at the first instruction', 0, 0, 3, 0x40020 ],
	[ 'LBEG inside the loop', 4, 10, 2, 0x40020 ],
	[ 'one instruction', 6, 8, 4, 0x40020 ],
	[ 'loop at level 15', 0, 8, 3, 0x4000F ],
);
for my $loop (@loop_states) {
	my ($name, $lbeg, $lend, $lcount, $ps) = @$loop;
	for my $start (0 .. 2) {
		next if ($start + $lbeg) % 4 == 3;
		add_loop_case("$name, start +$start",
			{ lbeg => "{entry} + $lbeg", lend => "{entry} + $lend", lcount => $lcount, ps => $ps },
			[ map { "addi.n a$_, a$_, 1" } 8 .. 15 ], entry => 0x40 + $start);
	}
}

add_loop_case('jump to LEND does not end a pass', { lbeg => '{entry}', lend => '{end}', lcount => 2 },
	[ 'j {end}', 'add a8, a8, a9', 'nop.n', 'end: addi a10, a10, 1' ]);
add_loop_case('branch to LEND from the body', { a3 => 3, a5 => 0 },
	[ 'loop a3, {end}', 'addi a8, a8, 1', 'beqz a5, {end}', 'addi a9, a9, 1', 'end: addi a10, a10, 1' ]);
add_loop_case('taken branch over LEND', { a3 => 3, a5 => 0 },
	[ 'loop a3, {end}', 'beqz a5, {out}', 'addi a9, a9, 1', 'end: addi a10, a10, 1', 'out: addi a11, a11, 1' ]);
add_loop_case('branch back to LBEG keeps LCOUNT', { a3 => 2, a5 => 3 },
	[ 'loop a3, {end}', 'start: addi a8, a8, 1', 'addi a5, a5, -1', 'bnez a5, {start}', 'movi a5, 2', 'end: addi a10, a10, 1' ]);
add_loop_case('jump back into a finished loop', { a3 => 2, a5 => 2 },
	[ 'loop a3, {end}', 'start: addi a8, a8, 1', 'end: addi a5, a5, -1', 'bnez a5, {start}', 'addi a10, a10, 1' ]);
for my $inner (1 .. 3) {
	for my $outer (1 .. 3) {
		add_loop_case("inner loop $inner in a branch loop $outer", { a3 => $inner, a13 => $outer }, [
			'start: loop a3, {end}', 'add a8, a8, a9', 'addi.n a9, a9, 1', 'end: add a10, a10, a13', 'addi a13, a13, -1',
			'bnez a13, {start}',
		]);
	}
}
add_loop_case('a loop in a loop body replaces the outer loop', { a3 => 3, a4 => 2 },
	[ 'loop a3, {outer}', 'addi.n a7, a7, 1', 'loop a4, {inner}', 'addi a8, a8, 1', 'inner: addi a9, a9, 1', 'outer: addi a10, a10, 1' ]);
for my $value (0 .. 3) {
	add_loop_case("LCOUNT write of $value in the body", { a3 => 4, a8 => 6, a9 => $value }, [
		'loop a3, {end}', 'addi a8, a8, -1', 'bnez a8, {skip}', 'wsr a9, lcount', 'isync', 'skip: addi a10, a10, 1',
		'addi a11, a11, 1', 'end: addi a12, a12, 1',
	]);
}
add_loop_case('rsr LCOUNT in every pass', { a3 => 3, a4 => '{data}' },
	[ 'loop a3, {end}', 'rsr a5, lcount', 's32i a5, a4, 0', 'addi a4, a4, 4', 'end: rsr a6, lcount' ]);
add_loop_case('call0 inside a loop', { a3 => 3 },
	[ 'loop a3, {end}', 'call0 {function}', 'addi a9, a9, 1', 'end: j {out}', '.balign 4, 0', 'function: addi a8, a8, 1',
		'ret', 'out: addi a10, a10, 1' ]);

corpus_main();

#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

# The program writes its own code through the uncached data window, a4 is the address of the changed code there.
use constant CODE_TO_DATA => 0x80000000 - 0x61000000;

# addi a8, a8, 16; addi a9, a9, 1; addi.n a8, a8, 7 twice.
my %wide = (code => 0x10C882, other => 0x01C992, narrow_pair => 0x887B887B);

sub patched {
	return '{target} + '.CODE_TO_DATA;
}

sub store_bytes {
	my ($register, $count) = @_;
	return map { ("s8i $register, a4, $_", "srli $register, $register, 8") } 0 .. $count - 1;
}

for my $distance (0 .. 6) {
	for my $entry (0x40 .. 0x43) {
		add_case(sprintf('isync, %u instructions, then the changed one, start +%u', $distance, $entry & 3),
			{ a4 => patched(), a5 => $wide{code} },
			[ store_bytes('a5', 3), 'memw', 'isync', ('addi.n a10, a10, 1') x $distance, 'target: addi a9, a9, 1',
				'movi.n a11, 1' ], entry => $entry);
	}
}
add_case('a word store changes two narrow instructions', { a4 => patched(), a5 => $wide{narrow_pair} },
	[ 's32i a5, a4, 0', 'memw', 'isync', 'j {target}', '.balign 4, 0', 'target: addi.n a9, a9, 1',
		'addi.n a9, a9, 1', 'movi.n a11, 1' ]);
add_case('a wide instruction becomes two narrow ones and data', { a4 => patched(), a5 => $wide{narrow_pair} },
	[ 's32i a5, a4, 0', 'memw', 'isync', 'j {target}', '.balign 4, 0', 'target: addi a9, a9, 1', '.byte 0', 'movi.n a11, 1' ]);
add_case('a function changes between two calls', { a4 => patched(), a5 => $wide{code} }, [
	'call0 {target}', store_bytes('a5', 3), 'memw', 'isync', 'call0 {target}', 'j {end}', '.balign 4, 0',
	'target: addi a9, a9, 1', 'ret', 'end: movi.n a11, 1',
]);
add_case('a function reached by callx0 changes between two calls', { a4 => patched(), a5 => $wide{code}, a6 => '{target}' }, [
	'callx0 a6', store_bytes('a5', 3), 'memw', 'isync', 'callx0 a6', 'j {end}', '.balign 4, 0', 'target: addi a9, a9, 1', 'ret',
	'end: movi.n a11, 1',
]);
add_case('a loop body changes in the first pass', { a3 => 4, a4 => patched(), a5 => $wide{code} }, [
	'loop a3, {end}', store_bytes('a5', 3), 'l32r a5, {literal}', 'memw', 'isync', 'target: addi a9, a9, 1',
	'end: movi.n a11, 1',
], entry => 0x41, before => [ "literal: .long $wide{code}" ]);
add_case('a loop body changes and changes back', { a3 => 6, a4 => patched(), a5 => $wide{code}, a6 => $wide{other} }, [
	'loop a3, {end}', 'xor a5, a5, a6', 'xor a6, a5, a6', 'xor a5, a5, a6', 'mov.n a7, a5', store_bytes('a7', 3), 'memw', 'isync',
	'target: addi a9, a9, 1', 'end: movi.n a11, 1',
], entry => 0x41);
add_case('a branch loop changes its immediate', { a3 => 4, a4 => patched(), a5 => 1 }, [
	'start: addi a5, a5, 1', 's8i a5, a4, 2', 'memw', 'isync', 'target: addi a9, a9, 1', 'addi a3, a3, -1', 'bnez a3, {start}',
]);
add_case('the changed code sets a branch distance', { a4 => patched(), a5 => 7 }, [
	's8i a5, a4, 2', 'memw', 'isync', 'target: beq a2, a2, {near}', 'near: movi.n a9, 1', 'addi a10, a10, 1',
	'addi a11, a11, 1', 'movi.n a12, 1',
]);
add_case('code behind the program is written and called', { a4 => patched(), a5 => $wide{code}, a7 => 0x80 }, [
	store_bytes('a5', 3), 's8i a7, a4, 3', 'movi.n a7, 0', 's8i a7, a4, 4', 's8i a7, a4, 5', 'memw', 'isync', 'call0 {target}',
	'movi.n a11, 1', 'j {end}', '.balign 4, 0', 'target: .space 8', 'end: movi.n a12, 1',
]);
add_case('an instruction that crosses a cache line changes', { a4 => patched(), a5 => $wide{code} }, [
	store_bytes('a5', 3), 'memw', 'isync', 'j {target}', '.org {code} + 0x7F', 'target: addi a9, a9, 1', 'movi.n a11, 1',
]);

corpus_main();

#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

use constant {
	PS => 0x40020,
	PS_EXCM => 0x10,
	CALLINC_SHIFT => 16,
	OWB_SHIFT => 8,
};

my @target = ('.space 8', '.balign 4, 0', 'target: movi.n a3, 1');

# Code, state of the case besides the windows.
my @operations = (
	[ 'a3', 'or a3, a3, a3' ],
	[ 'a4 as a source', 'or a3, a4, a3' ],
	[ 'a7 as a source', 'or a3, a3, a7' ],
	[ 'a8 as a result', 'or a8, a3, a3' ],
	[ 'a11 as a source', 'or a3, a11, a5' ],
	[ 'a12 as a result', 'or a12, a3, a3' ],
	[ 'a15 as a source', 'or a4, a8, a15' ],
	[ 'l32i.n into a13', 'l32i.n a13, a2, 0', a2 => '{data}' ],
	[ 's32i of a9', 's32i a9, a2, 0', a2 => '{data}' ],
	(map { my $size = $_ * 4; (
		[ "call$size", [ "call$size {target}", @target ] ],
		[ "callx$size", [ "callx$size a2", @target ], a2 => '{target}' ],
		[ "entry after call$size", 'entry a1, 32', ps => PS | ($_ << CALLINC_SHIFT), "a".$size => 0x11111110,
			'a'.($size + 1) => 0x10002000 ],
		[ "retw to call$size", [ 'retw', @target ], a0 => "{target} + ".(($_ - 1) << 30) ],
		[ "retw.n to call$size", [ 'retw.n', @target ], a0 => "{target} + ".(($_ - 1) << 30) ],
	) } 1 .. 3),
	[ 'entry after call0', 'entry a1, 32' ],
	[ 'movsp', 'movsp a1, a2' ],
	[ 'movsp to a12', 'movsp a12, a2' ],
);

# Every distance to the next and to the previous live window, then both together, at every WINDOWBASE.
sub windowstart_values {
	my ($windowbase) = @_;
	my @masks = (map({ 1 << $_ } 0 .. 7), 0x03, 0x05, 0x09, 0x81, 0xC1, 0xA1, 0x11, 0x55, 0x93, 0x29, 0xFF);
	return map { my $mask = $_ | 1; (($mask << $windowbase) | ($mask >> (8 - $windowbase))) & 0xFF } @masks;
}

for my $operation (@operations) {
	my ($name, $code, %state) = @$operation;
	for my $windowbase (0 .. 7) {
		my %seen;
		for my $windowstart (grep { !$seen{$_}++ } windowstart_values($windowbase)) {
			next if $windowbase % 3 != 0 && $windowstart % 3 == 0;
			add_case(sprintf('%s, WINDOWBASE %u, WINDOWSTART %02X', $name, $windowbase, $windowstart),
				{ ps => PS, %state, windowbase => $windowbase, windowstart => $windowstart }, $code);
		}
	}
}

# The window check is off without PS.WOE and with PS.EXCM.
for my $ps (0x00020, 0x40030, 0x4002F) {
	add_case(sprintf('window registers with PS %05X', $ps), { ps => $ps, windowstart => 0xFF }, 'or a3, a7, a15');
	add_case(sprintf('entry with PS %05X', $ps), { ps => $ps | (2 << CALLINC_SHIFT), windowstart => 0x01 }, 'entry a1, 64');
	add_case(sprintf('retw with PS %05X', $ps), { ps => $ps, windowstart => 0x81, a0 => '{target}' },
		[ 'retw', @target ]);
	add_case(sprintf('call8 with PS %05X', $ps), { ps => $ps, windowstart => 0xFF }, [ 'call8 {target}', @target ]);
	add_case(sprintf('movsp with PS %05X', $ps), { ps => $ps }, 'movsp a1, a2');
}
for my $register (4 .. 15) {
	for my $windowstart (0x03, 0x05, 0x09, 0x07, 0x0F, 0x11) {
		add_case(sprintf('a%u, WINDOWSTART %02X', $register, $windowstart), { windowstart => $windowstart },
			"addi a3, a$register, 1");
	}
}
for my $size (8, 16, 1024, 32760) {
	add_case("entry a1, $size", { ps => PS | (1 << CALLINC_SHIFT), a1 => 0x80008000 }, "entry a1, $size");
}
add_case("entry a$_", { ps => PS | (1 << CALLINC_SHIFT) }, "entry a$_, 32") for 0, 2, 3;
add_case("rotw $_", { windowbase => 3, windowstart => 0x08 }, [ "rotw $_", 'rsync', 'movi.n a1, 1' ]) for -8 .. 7;
for my $windowbase (0 .. 7) {
	for my $owb (0, 3, 7) {
		my %state = (ps => PS | PS_EXCM | ($owb << OWB_SHIFT), windowbase => $windowbase, windowstart => 0xFF,
			epc1 => '{target}');
		add_case("$_ from WINDOWBASE $windowbase to OWB $owb", \%state, [ $_, @target ]) for qw(rfwo rfwu);
	}
}
for my $increment (1 .. 3) {
	my $size = $increment * 4;
	my $argument = $size + 2;
	add_case("call$size, entry, retw", { a1 => 0x80009000, "a$argument" => 5 }, [
		"call$size {function}", 'movi.n a3, 1', 'j {end}', '.balign 4, 0', 'function: entry a1, 48', 'addi a2, a2, 7',
		'retw', '.balign 4, 0', 'end: movi.n a1, 2',
	]);
	add_case("call$size through three frames", { a1 => 0x80009000, a2 => 0 }, [
		"call$size {first}", 'ill', '.balign 4, 0', 'first: entry a1, 32', "call$size {second}", 'addi a2, a2, 1', 'retw',
		'.balign 4, 0', 'second: entry a1, 32', 'addi a2, a2, 2', 'retw.n',
	]);
}
add_case("retw in the first window with a0 $_", { a0 => $_ }, 'retw') for 0, 0x40000000, 0xC0000000;

# Fields the core ignores: name, upper byte, r, s, t; the undefined field takes several values.
for my $operation ([ 'ssr', 0x40, 0, 2 ], [ 'ssl', 0x40, 1, 2 ], [ 'ssa8l', 0x40, 2, 2 ], [ 'ssa8b', 0x40, 3, 2 ],
	[ 'ssai', 0x40, 4, 9 ], [ 'rotw', 0x40, 8, undef, 1 ], [ 'syscall', 0x00, 5, 0 ], [ 'simcall', 0x00, 5, 1 ],
	[ 'srl', 0x91, 3, undef, 2 ], [ 'sll', 0xA1, 3, 2 ], [ 'sra', 0xB1, 3, undef, 2 ]) {
	my ($name, $upper, $r, $s, $t) = @$operation;
	for my $ignored (1, 2, 5, 8, 15) {
		my $code = sprintf '.byte 0x%02X, 0x%02X, 0x%02X', ($t // $ignored) << 4, $r << 4 | ($s // $ignored), $upper;
		add_case(sprintf('%s, ignored field %u, WINDOWSTART %02X', $name, $ignored, $_),
			{ windowstart => $_, a2 => 0x9ABCDEF7, sar => 11 }, [ $code, 'rsync' ]) for 0x01, 0x03, 0x05, 0x09;
	}
}

# HiFi instructions: name, group, op2, r. The s and t fields below keep the code legal.
my @hifi_operations = (
	(map { [ "CUST0 $_", 6, $_, 0 ] } 1 .. 9),
	(map { [ "CUST1 $_", 7, $_, 0 ] } 1 .. 15),
	(map { [ "CUST0 $_ by an immediate", 6, $_, 3 ] } 5 .. 8),
	[ 'CUST1 1 maximum of two', 7, 1, 1 ],
	(map { [ sprintf('LSCI MAC %X with a load', $_), 3, 0xAE, $_ ] } 0 .. 11),
	[ 'LSCI MAC without a load', 3, 0xEE, 0 ],
	[ 'LSCI unpack', 3, 0, 13 ],
	[ 'LSCI pack', 3, 0, 14 ],
);
# Legal pairs of s and t; the other instructions take any registers.
my %hifi_fields = (
	'CUST1 1' => [ [ 5, 0 ], [ 5, 1 ], [ 5, 2 ] ],
	'CUST1 1 maximum of two' => [ [ 5, 2 ] ],
	'CUST1 3' => [ [ 4, 0 ], [ 0, 0 ] ],
	'LSCI MAC without a load' => [ [ 5, 1 ], [ 2, 5 ] ],
);
my @any_fields = ([ 5, 0 ], [ 2, 4 ], [ 2, 8 ], [ 2, 12 ], [ 9, 0 ], [ 13, 0 ]);
my %hifi_state = (hifi => 1, map({ ("a$_" => '{data} + 8') } 0 .. 15), map({ ("u$_" => 0) } 0 .. 9, 11, 16 .. 23));
for my $operation (@hifi_operations) {
	my ($name, $group, $op2, $r) = @$operation;
	# A step through a tree continues from the previous one, CUST0 9 with r = 1 starts a new walk.
	my @start = $name eq 'CUST0 4' ? hifi_code(6, 9, 1, 2, 0) : ();
	for my $pair (@{$hifi_fields{$name} // \@any_fields}) {
		my ($s, $t) = @$pair;
		for my $windowstart (0x03, 0x05, 0x09) {
			add_case(sprintf('%s, s %u, t %u, WINDOWSTART %02X', $name, $s, $t, $windowstart),
				{ %hifi_state, windowstart => $windowstart }, [ @start, hifi_code($group, $op2, $r, $s, $t) ]);
		}
	}
}
for my $register (3, 5, 9, 13) {
	for my $windowstart (0x03, 0x05, 0x09) {
		add_case(sprintf("$_ a$register, WINDOWSTART %02X", $windowstart), { %hifi_state, windowstart => $windowstart },
			"${_}_hifi $register, 4") for qw(rur wur);
	}
}

corpus_main();

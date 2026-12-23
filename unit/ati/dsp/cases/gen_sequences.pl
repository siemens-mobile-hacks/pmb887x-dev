#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

use constant {
	CASE_COUNT => 1024,
	SEED => 0x5D588B65,
	CODE_LIMIT => 0x150,
};

# a1 is the stack pointer, a2 the data pointer, a3 the loop counter; the programs change only a4..a15.
my @alu3 = qw(add addx2 addx4 addx8 sub subx2 subx4 subx8 and or xor min max minu maxu moveqz movnez movltz movgez src);
my @alu2 = qw(neg abs nsa nsau srl sra mov.n);
my @loads = ([ 'l8ui', 1 ], [ 'l16ui', 2 ], [ 'l16si', 2 ], [ 'l32i', 4 ]);
my @stores = ([ 's8i', 1 ], [ 's16i', 2 ], [ 's32i', 4 ]);
my @branches = qw(beq bne blt bge bltu bgeu bany bnone ball bnall bbc bbs);
my %hifi_widths = ((map { $_ => 32 } 0 .. 7), 8 => 24, 9 => 32, 11 => 10);

my $random_value = SEED;
my $label;

# Xorshift gives the same programs with every Perl version.
sub random_next {
	$random_value ^= ($random_value << 13) & 0xFFFFFFFF;
	$random_value ^= $random_value >> 17;
	$random_value ^= ($random_value << 5) & 0xFFFFFFFF;
	return $random_value;
}

sub random_below {
	my ($limit) = @_;
	return (random_next() >> 8) % $limit;
}

sub choose {
	return $_[random_below(scalar @_)];
}

sub choose_register {
	return 'a'.(4 + random_below(12));
}

sub choose_operand {
	my $kind = random_below(4);
	return choose(0, 1, 0xFFFFFFFF, 0x80000000, 0x7FFFFFFF, 0xFFFF, 0xFFFF8000) if $kind == 0;
	return random_below(80) - 16 if $kind == 1;
	return random_next();
}

sub choose_alu {
	my ($r, $s, $t) = map { choose_register() } 1 .. 3;
	my $kind = random_below(10);
	return choose(@alu3)." $r, $s, $t" if $kind < 4;
	return choose(@alu2)." $r, $s" if $kind < 6;
	return choose("addi $r, $s, ".(random_below(256) - 128), "addi.n $r, $s, ".(1 + random_below(15)),
		"movi $r, ".(random_below(4096) - 2048), "add.n $r, $s, $t") if $kind == 6;
	return choose("slli $r, $s, ".(1 + random_below(31)), "srai $r, $s, ".random_below(32), "srli $r, $s, ".random_below(16),
		"sext $r, $s, ".(7 + random_below(16)), "sll $r, $s") if $kind == 7;
	return choose('ssr', 'ssl', 'ssa8l', 'ssa8b')." $s" if $kind == 8;
	return 'ssai '.random_below(32);
}

sub choose_memory {
	my ($op, $size) = @{choose(@loads, @stores)};
	return "$op ".choose_register().', a2, '.$size * random_below(64 / $size);
}

# Shifts between AR and the 24-bit registers and the arithmetic of CUST1; none of them reads memory.
sub choose_hifi {
	my ($r, $s, $t) = map { 4 + random_below(12) } 1 .. 3;
	return random_below(2) ? hifi_code(6, 5 + random_below(3), $r, $s, $t) :
		hifi_code(7, 3, random_below(6), 4 * random_below(4), 0);
}

sub random_block {
	my ($limit) = @_;
	return map { choose(\&choose_alu, \&choose_alu, \&choose_alu, \&choose_memory, \&choose_hifi)->() } 0 .. random_below($limit);
}

sub branch_block {
	my $target = 'l'.$label++;
	return (choose(@branches).' '.choose_register().', '.choose_register().", {$target}", random_block(4), "$target: nop.n");
}

sub loop_block {
	my $end = 'l'.$label++;
	my $start = 'l'.$label++;
	return ('movi a3, '.(1 + random_below(5)), "j {$start}", '.balign 4, 0', '.space 1',
		"$start: ".choose('loop', 'loopnez', 'loopgtz')." a3, {$end}", random_block(4),
		random_below(2) ? branch_block() : (), choose_alu(), "$end: nop.n");
}

sub call_block {
	my $number = $label++;
	my $size = choose(0, 4, 8, 12);
	my @body = $size == 0 ? ('nop.n', 'nop.n', 'addi a9, a9, 5', choose('ret', 'ret.n')) :
		('entry a1, 32', 'addi a3, a2, 7', 'xor a2, a3, a2', choose('retw', 'retw.n'));
	return ("call$size {f$number}", "j {l$number}", '.balign 4, 0', "f$number: $body[0]", @body[1 .. $#body], "l$number: nop.n");
}

# Upper bound of the size: no instruction and no alignment takes more than 3 bytes.
sub code_size {
	return 3 * @_;
}

for my $number (0 .. CASE_COUNT - 1) {
	$label = 0;
	my @code;
	while (1) {
		my $kind = random_below(6);
		my @block = $kind == 0 ? branch_block() : $kind == 1 ? loop_block() : $kind == 2 ? call_block() : random_block(6);
		last if code_size(@code, @block) > CODE_LIMIT - 0x48;
		push @code, @block;
	}
	my %state = (hifi => 1, a1 => 0x80009000, a2 => '{data}', sar => random_below(33), windowbase => random_below(8));
	$state{windowstart} = 1 << $state{windowbase};
	$state{"a$_"} = choose_operand() for 4 .. 15;
	$state{"u$_"} = random_next() & ((1 << $hifi_widths{$_}) - 1) for sort { $a <=> $b } keys %hifi_widths;
	$state{"d$_"} = random_next() for 0 .. 15;
	add_case("random program $number", \%state, \@code, entry => 0x40 + random_below(8));
}

corpus_main();

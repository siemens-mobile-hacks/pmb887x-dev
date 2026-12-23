#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

use constant { CUST0 => 6, CUST1 => 7, LSCI => 3 };
# Bits of user register 11.
use constant {
	STATE_24_BIT => 0x001,
	STATE_FRACTIONAL => 0x002,
	STATE_SATURATE_MAC => 0x004,
	STATE_SATURATE_ADD => 0x008,
	STATE_SATURATE_SHIFT => 0x010,
	STATE_DIVIDE_ADD => 0x020,
	STATE_OVERFLOW => 0x040,
	STATE_LOAD_16_BIT => 0x080,
	STATE_SQUARE => 0x100,
	STATE_LOGICAL_SHIFT => 0x200,
};

# D0, D1, C0, C1 as low and high halves, then ACC low and high.
my @operands = (
	[ 0x00001234, 0xFFFFABCD, 0x00007FFF, 0xFFFF8000, 0x00000001, 0xFFFFFFFF, 0x00004000, 0xFFFFC001, 0x123456, 0x00000012 ],
	[ 0x007FFFFF, 0xFF800000, 0xFF800000, 0x007FFFFF, 0xFFFFFFFF, 0x00000001, 0x00400000, 0xFFC00000, 0xFFFFFF, 0x007FFFFF ],
	[ 0x80000000, 0x7FFFFFFF, 0xA5A5A5A5, 0x5A5A5A5A, 0x0F0F0F0F, 0xF0F0F0F0, 0x13579BDF, 0xECA86420, 0x800000, 0xFFFFFFFF ],
	[ 0x00000000, 0x00000000, 0x00010000, 0x00008000, 0x00000000, 0x00800000, 0x0000FFFF, 0xFFFF0000, 0x000000, 0xFF800000 ],
);

my $rotation = 0;

sub rotate {
	return $_[$rotation++ % @_];
}

# a2 points to the middle of the data, a3 is a register operand.
sub add_hifi_case {
	my ($name, $state, $operands, $code, %changes) = @_;
	my %registers = (hifi => 1, a2 => '{data} + 32', a3 => 0, u11 => $state);
	@registers{map { "u$_" } 0 .. 9} = @{$operands[$operands]};
	add_case(sprintf('%s, state %03X, operands %u', $name, $state, $operands), { %registers, %changes }, $code);
}

my @shift_states = (0, STATE_24_BIT, STATE_SATURATE_SHIFT, STATE_24_BIT | STATE_SATURATE_SHIFT, STATE_LOGICAL_SHIFT,
	STATE_24_BIT | STATE_LOGICAL_SHIFT);
for my $operation (5 .. 8) {
	for my $form ($operation == 8 ? (0, 2) : (0 .. 3)) {
		for my $amount (-32, -24, -17, -16, -8, -1, 1, 7, 8, 16, 23, 24, 31) {
			my $field = $amount & 0x3F;
			add_hifi_case("CUST0 $operation form $form by $amount", $_, rotate(0 .. 3),
				hifi_code(CUST0, $operation, $field >> 2, 3, ($field & 3) << 2 | $form)) for rotate(@shift_states), rotate(@shift_states);
		}
		for my $amount (0, 5, -5, 40, -40, 255, -256, 0x1FF, 0x200) {
			add_hifi_case("CUST0 $operation form $form by a3 $amount", rotate(@shift_states), rotate(0 .. 3),
				hifi_code(CUST0, $operation, 0, 3, $form), a3 => $amount);
		}
	}
}
# Small negative numbers show how wide the overflow check of a logical shift is.
for my $value (0xFFFFFFFF, 0xFFFFFFF0) {
	my %registers = map { ("u$_" => $_ % 2 ? 0xFFFFFFFF : $value) } 0 .. 7;
	for my $operation (5 .. 8) {
		for my $amount (1 .. 31) {
			add_hifi_case(sprintf('CUST0 %u form 2 of %08X by %u', $operation, $value, $amount), $_, 0,
				hifi_code(CUST0, $operation, $amount >> 2, 3, ($amount & 3) << 2 | 2),
				%registers, u8 => $value & 0xFFFFFF, u9 => 0xFFFFFFFF) for $amount < 30 ? (0, STATE_24_BIT) : @shift_states;
		}
	}
}
for my $r (0 .. 5) {
	for my $s (0, 4, 8, 12) {
		for my $state (0, STATE_24_BIT, STATE_SATURATE_ADD, STATE_24_BIT | STATE_SATURATE_ADD) {
			add_hifi_case("CUST1 3 r $r s $s", $state, rotate(0 .. 3), hifi_code(CUST1, 3, $r, $s, 0));
			add_hifi_case("CUST1 3 r $r s $s", $state, rotate(0 .. 3), hifi_code(CUST1, 3, $r, $s, 0)) if rotate(0, 0, 1);
		}
	}
}
for my $operation (0 .. 7) {
	for my $state (0, STATE_24_BIT, STATE_SATURATE_ADD | STATE_SATURATE_MAC, STATE_24_BIT | STATE_SATURATE_ADD | STATE_SATURATE_MAC,
		STATE_24_BIT | STATE_DIVIDE_ADD, STATE_OVERFLOW | STATE_FRACTIONAL) {
		add_hifi_case("CUST1 0 operation $operation", $state, $_, hifi_code(CUST1, 0, 0, 0, $operation)) for 0 .. 3;
	}
}
for my $state (0, STATE_24_BIT, STATE_SATURATE_MAC) {
	for my $operands (0 .. 3) {
		for my $transfer ([ 0, 0 ], [ 0, 1 ], [ 0, 2 ], [ 1, 2 ]) {
			my ($r, $t) = @$transfer;
			add_hifi_case("CUST1 1 r $r t $t", $state, $operands, hifi_code(CUST1, 1, $r, 3, $t), a3 => 0x9ABCDEF7);
		}
	}
}

my @mac_states = (0, STATE_24_BIT, STATE_FRACTIONAL, STATE_24_BIT | STATE_FRACTIONAL, STATE_SATURATE_MAC,
	STATE_24_BIT | STATE_SATURATE_MAC, STATE_SQUARE, STATE_24_BIT | STATE_SQUARE, STATE_24_BIT | STATE_LOAD_16_BIT,
	STATE_24_BIT | STATE_FRACTIONAL | STATE_SATURATE_MAC);
for my $immediate (0 .. 31) {
	add_hifi_case(sprintf('LSCI MAC 0 mode %02X without a load', $immediate), $_, rotate(0 .. 3),
		hifi_code(LSCI, 0xE0 | $immediate, 0, 2, 1)) for @mac_states;
}
for my $r (0 .. 11) {
	for my $load (0 .. 7) {
		for my $t ($load == 7 ? grep { !($_ & 1) } 0 .. 15 : 0 .. 15) {
			next if ($t + $r + $load) % 3;
			my $mode = rotate(0x06, 0x0E, 0x16, 0x0A, 0x0C);
			add_hifi_case("LSCI MAC $r load $load t $t", rotate(@mac_states), rotate(0 .. 3),
				hifi_code(LSCI, $load << 5 | $mode, $r, 2, $t));
		}
	}
}

my @memory_states = (0, STATE_24_BIT, STATE_LOAD_16_BIT, STATE_24_BIT | STATE_LOAD_16_BIT);
for my $operation (2, 4 .. 15) {
	for my $t (0 .. 15) {
		next if $operation == 2 && $t & 3;
		for my $offset (0, -8, 5) {
			my $byte = rotate(0 .. 3);
			add_hifi_case("CUST1 $operation t $t offset $offset, pointer +$byte", rotate(@memory_states), rotate(0 .. 3),
				hifi_code(CUST1, $operation, $offset & 15, 2, $t), a2 => '{data} + '.(32 + $byte));
		}
	}
}
for my $target (0 .. 3) {
	for my $offset (0, 1, 6, 15) {
		add_hifi_case("LSCI D target $target offset $offset", rotate(@memory_states), rotate(0 .. 3),
			hifi_code(LSCI, $target << 6 | $offset << 2, 13, 2, 3));
		add_hifi_case("LSCI E source $target offset $offset exponent $_", rotate(@memory_states), rotate(0 .. 3),
			hifi_code(LSCI, $target << 6 | $offset << 2, 14, 2, 3), a3 => $_) for 0, 0x7F, 0xFF, 0x180;
	}
}

# The bit reader: word 16, bits left 17, address 18, word needed 19, code 20, code found 21, wide table 22.
for my $word (0x80000000, 0x7FFFFFFF, 0xA5C3961E) {
	for my $left (0, 1, 2, 31, 32, 63) {
		for my $needed (0, 1) {
			my %reader = (u16 => $word, u17 => $left, u18 => 0x07FE, u19 => $needed, u20 => 0x00000005, u21 => 0, u22 => 0, u23 => 0x1234);
			my $name = sprintf 'word %08X, %u bits left, needed %u', $word, $left, $needed;
			add_hifi_case("CUST0 1, $name, a3 $_", 0, 0, hifi_code(CUST0, 1, 0, 2, 3), %reader, a3 => $_) for 0x0A, 0x0B;
			add_hifi_case("CUST0 2, $name", 0, 0, hifi_code(CUST0, 2, 0, 2, 3), %reader, a3 => 4);
			add_hifi_case("CUST0 3, $name", 0, 0, hifi_code(CUST0, 3, 0, 2, 0), %reader);
			add_hifi_case("CUST0 1 then 9, $name", 0, 0, [ hifi_code(CUST0, 1, 0, 2, 3), hifi_code(CUST0, 9, 0, 2, 0) ], %reader, a3 => 0x0A);
		}
	}
}
# Halfwords from 0x100 are leaves; a smaller one is the distance to the left branch in words, the right one follows it.
my @nodes = map { $_ % 5 == 4 ? 0x100 | $_ : $_ % 4 } 0 .. 31;
my %tree = map { ("d$_" => $nodes[$_ * 2 + 1] << 16 | $nodes[$_ * 2]) } 0 .. 15;
for my $bits (0x00000000, 0xFFFFFFFF, 0xA5C3961E, 0x5A3C69E1) {
	for my $wide (0, 1) {
		for my $steps (1 .. 4) {
			add_hifi_case(sprintf('CUST0 4 %u times, bits %08X, wide %u', $steps, $bits, $wide), 0, 0,
				[ hifi_code(CUST0, 9, 1, 2, 0), (hifi_code(CUST0, 4, 0, 2, 0)) x $steps ],
				%tree, a2 => '{data}', u16 => $bits, u17 => 32, u18 => 0, u19 => 0, u20 => 0, u21 => 0, u22 => $wide, u23 => 0);
		}
	}
}

corpus_main();

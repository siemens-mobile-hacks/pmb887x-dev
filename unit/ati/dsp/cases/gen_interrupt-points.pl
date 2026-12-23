#!/usr/bin/env perl
use strict;
use warnings;

use FindBin qw($RealBin);
use lib $RealBin;
use XtensaCases;

# The test runs a program many times on the same data: loads use the first half of the data, stores the second half.
my %pointers = (a1 => 0x80009000, a2 => '{data}', a3 => '{data} + 32');

add_case('straight code', { %pointers, sar => 7 }, [
	'addi a4, a4, 1', 'addi.n a5, a5, 2', 'add a6, a4, a5', 'slli a7, a6, 3', 'src a8, a6, a7', 'ssai 12', 'srl a9, a8',
	'min a10, a8, a9', 'movi.n a11, 5', 'nsau a12, a11', 'extui a13, a8, 4, 8', 'sext a14, a8, 12', 'sub a15, a13, a14',
]);
add_case('loads and stores', \%pointers, [
	map { my $offset = $_ * 4; ("l32i a4, a2, $offset", "s32i a4, a3, $offset", "l8ui a5, a2, $offset", 'add a6, a6, a5',
		"s8i a6, a3, ".($offset + 1), "l16si a7, a2, $offset") } 0 .. 5
]);
add_case('zero-overhead loop', { %pointers, a4 => 9 }, [
	'loop a4, {end}', 'addi a5, a5, 1', 'addi.n a6, a6, 3', 'add a7, a5, a6', 'end: addi a8, a8, 1',
], entry => 0x41);
add_case('loop of one instruction', { %pointers, a4 => 30 }, [ 'loop a4, {end}', 'addi a5, a5, 1', 'end: addi a6, a6, 1' ],
	entry => 0x41);
add_case('loop with loads and stores', { %pointers, a4 => 7 }, [
	'loop a4, {end}', 'l32i a5, a2, 0', 'addi a2, a2, 4', 's32i a5, a3, 0', 'addi a3, a3, 4', 'add a6, a6, a5', 'end: movi.n a7, 1',
], entry => 0x41);
add_case('branch loop', { %pointers, a4 => 8 }, [
	'start: addi a5, a5, 1', 'bbci a5, 0, {skip}', 'addi a6, a6, 1', 'skip: addi.n a4, a4, -1', 'bnez a4, {start}', 'movi.n a7, 1',
]);
add_case('windowed calls', \%pointers, [
	map({ my $size = $_; ("mov.n a".($size + 2).', a2', "call$size {function}", 'addi a4, a4, 1') } 4, 8, 12), 'j {end}',
	'.balign 4, 0', 'function: entry a1, 32', 'l32i a3, a2, 4', 'addi a2, a3, 7', 'retw', '.balign 4, 0', 'end: movi.n a5, 1',
]);
add_case('call0 and jumps', { %pointers, a4 => 4, a5 => '{next}' }, [
	'start: call0 {function}', 'jx a5', '.space 3', 'next: addi a4, a4, -1', 'bnez a4, {start}', 'j {end}', '.balign 4, 0',
	'function: addi a6, a6, 1', 'ret.n', 'end: movi.n a7, 1',
]);
add_case('loop left by a branch', { %pointers, a4 => 20, a5 => 6 }, [
	'loop a4, {end}', 'addi a5, a5, -1', 'beqz a5, {out}', 'addi a6, a6, 1', 'end: movi.n a7, 1', 'out: movi.n a8, 1', 'addi a8, a8, 1',
], entry => 0x41);
add_case('special registers', \%pointers, [
	'wsr a4, sar', 'esync', 'rsr a5, sar', 'xsr a6, epc2', 'esync', 'wsr a7, depc', 'rsync', 'rsr a8, depc', 'memw', 'isync',
	'addi a9, a9, 1', 'rsr a10, sar',
]);
add_case('HiFi transfers', { %pointers, hifi => 1, map({ ("u$_" => 0x00345678 + $_) } 0 .. 7) }, [
	map { hifi_code(6, $_ & 1 ? 5 : 6, 5, 4, $_) } 4 .. 15
]);

corpus_main(without_golden => 1);

#!/usr/bin/env perl
use warnings;
use strict;
use File::Basename;
use File::Spec;
use File::Temp qw(tempdir);

my $tools = $ENV{XTENSA_TOOLS} // "/opt/zephyr-sdk/gnu/xtensa-dc233c_zephyr-elf/bin/xtensa-dc233c_zephyr-elf";
my $source_dir = File::Spec->rel2abs(dirname(__FILE__));
my $build_dir = tempdir(CLEANUP => 1, DIR => $ENV{TMPDIR} // File::Spec->tmpdir());

for my $source (glob("$source_dir/*.S")) {
	if ($source =~ /-code\.S$/) {
		buildSnippets($source);
	} else {
		buildImage($source);
	}
}

sub run {
	system(@_) == 0 or die "Command failed: @_\n";
}

sub assemble {
	my ($source) = @_;
	my $object = "$build_dir/".basename($source, ".S").".o";
	run("$tools-gcc", "-c", "-Wa,--no-transform", "-I$source_dir", "-o", $object, $source);
	return $object;
}

sub readText {
	my ($file) = @_;
	my $binary = "$file.bin";
	run("$tools-objcopy", "-O", "binary", "-j", ".text", $file, $binary);
	open my $fp, "<:raw", $binary or die "open($binary): $!";
	local $/;
	my $data = <$fp>;
	close $fp;
	return $data;
}

sub writeRows {
	my ($fp, $format, $per_line, @values) = @_;
	while (my @row = splice(@values, 0, $per_line)) {
		print $fp "\t".join(", ", map { sprintf($format, $_) } @row).",\n";
	}
}

sub buildImage {
	my ($source) = @_;
	my $name = basename($source, ".S");
	my $image = "$build_dir/$name.elf";
	run("$tools-ld", "--no-relax", "-Ttext=0x60000000", "-e", "0", "-o", $image, assemble($source));
	my $data = readText($image);
	$data .= "\0" x (-length($data) % 4);
	open my $fp, ">", "$source_dir/$name.inc" or die "open($name.inc): $!";
	writeRows($fp, "0x%08X", 8, unpack("V*", $data));
	close $fp;
}

sub buildSnippets {
	my ($source) = @_;
	my $object = assemble($source);
	my $data = readText($object);
	my %symbols = map { /^([0-9a-f]+) \w (\w+)$/ ? ($2 => hex($1)) : () } `$tools-nm $object`;
	my @names = sort { $symbols{$a} <=> $symbols{$b} } grep { exists $symbols{$_."_end"} } keys %symbols;

	my $output = $source =~ s/\.S$/.inc/r;
	open my $fp, ">", $output or die "open($output): $!";
	for my $name (@names) {
		my $size = $symbols{$name."_end"} - $symbols{$name};
		print $fp "static const uint8_t DSP_CODE_".uc($name)."[] = {\n";
		writeRows($fp, "0x%02X", 16, unpack("C*", substr($data, $symbols{$name}, $size)));
		print $fp "};\n";
	}
	close $fp;
}

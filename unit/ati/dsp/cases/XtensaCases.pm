package XtensaCases;

use strict;
use warnings;

use Exporter qw(import);
use File::Spec;
use File::Temp qw(tempdir);
use FindBin qw($RealBin);

our @EXPORT = qw(add_case hifi_code corpus_main);
our @EXPORT_OK = qw($TOOLS read_file run_tool write_file);

use constant {
	BLOCK_BYTES => 0x200,
	DATA_WORDS => 16,
	CASES_PER_SHARD => 32,
	CODE_BASE => 0x61000000,
	DATA_BASE => 0x80008000,
	ENTRY => 0x40,
	WORD_COUNT => 112,
	HIFI_WORD => 64,
	DATA_WORD => 96,
};

our $TOOLS = $ENV{XTENSA_TOOLS} // '/opt/zephyr-sdk/gnu/xtensa-dc233c_zephyr-elf/bin/xtensa-dc233c_zephyr-elf';

# Order of the words of a state record in state-layout.h.
my @special_words = qw(
	sar lbeg lend lcount ps windowbase windowstart pc epc1 epc2 epc3 eps2 eps3 depc exccause excvaddr intenable interrupt
	ibreakenable ibreaka0 ibreaka1 dbreakc0 dbreakc1 dbreaka0 dbreaka1 icount icountlevel debugcause timer hifi
);
my @hifi_registers = (0 .. 9, 11, 16 .. 23);

my %word_index = map { ("ar$_" => $_) } 0 .. 31;
$word_index{$special_words[$_]} = 32 + $_ for 0 .. $#special_words;
$word_index{"u$hifi_registers[$_]"} = HIFI_WORD + $_ for 0 .. $#hifi_registers;
$word_index{"d$_"} = DATA_WORD + $_ for 0 .. DATA_WORDS - 1;

my %base = (
	(map { ("ar$_" => 0xA0000000 + $_ * 0x01010101) } 0 .. 31),
	(map { ("d$_" => data_word($_)) } 0 .. DATA_WORDS - 1),
	ps => 0x40020,
	windowstart => 1,
	epc1 => 0xE1000001,
	epc2 => 0xE2000002,
	epc3 => 0xE3000003,
	depc => 0xED000004,
	excvaddr => 0xEA000005,
	exccause => 0x3F,
);

my @cases;
my %names;

sub data_word {
	my ($word) = @_;
	return unpack 'V', pack 'C4', map { ($word * 4 + $_) * 0x35 + 0x71 & 0xFF } 0 .. 3;
}

# State keys: a0..a15 of the current window, ar0..ar31, special registers, d0..d15 and u0..u23.
# In values and code, {code} and {data} are the addresses of the block and of the data of the case;
# {name} is the label "name:" of the case. The option entry moves the first instruction inside the block.
sub add_case {
	my ($name, $state, $code, %options) = @_;
	die "duplicate case '$name'\n" if $names{$name}++;
	push @cases, { name => $name, state => { %$state }, code => [ ref $code ? @$code : $code ], %options };
}

# A HiFi instruction as bytes: group 6 is CUST0 and 7 is CUST1 with op2, group 3 is LSCI with bits 23:16 as op2.
sub hifi_code {
	my ($group, $op2, $r, $s, $t) = @_;
	my $upper = $group == 3 ? $op2 : $op2 << 4 | $group;
	return sprintf '.byte 0x%02X, 0x%02X, 0x%02X', $t << 4 | ($group == 3 ? 3 : 0), $r << 4 | $s, $upper;
}

sub run_tool {
	system(@_) == 0 or die "Command failed: @_\n";
}

sub read_file {
	my ($path) = @_;
	open my $file, '<:raw', $path or die "Cannot read $path: $!\n";
	local $/;
	return <$file>;
}

sub write_file {
	my ($path, $text) = @_;
	open my $file, '>', $path or die "Cannot write $path: $!\n";
	print {$file} $text;
	close $file or die "Cannot close $path: $!\n";
}

sub case_overrides {
	my ($case) = @_;
	my %state = (pc => '{entry}', %{$case->{state}});
	my $windowbase = $state{windowbase} // 0;
	my %words;
	for my $key (keys %state) {
		my $word = $key =~ /^a(\d+)$/ ? ($windowbase * 4 + $1) % 32 : $word_index{$key};
		die "$case->{name}: unknown state '$key'\n" unless defined $word;
		$words{$word} = $state{$key};
	}
	return map { [ $_, $words{$_} ] } sort { $a <=> $b } keys %words;
}

sub render {
	my ($index, $text) = @_;
	my $slot = $index % CASES_PER_SHARD;
	my %places = (code => "case_$index", data => sprintf('0x%08X', DATA_BASE + $slot * DATA_WORDS * 4));
	$text =~ s/\{(\w+)\}/$places{$1} \/\/ "case_${index}_$1"/ge;
	$text =~ s/^(\w+):/case_${index}_$1:/;
	return $text;
}

sub render_value {
	my ($index, $value) = @_;
	return $value =~ /\{/ ? render($index, $value) : sprintf('0x%08X', $value & 0xFFFFFFFF);
}

sub write_assembly {
	my ($path) = @_;
	my $asm = "\t.include \"hifi.inc\"\n\t.begin no-transform\n";
	for my $index (0 .. $#cases) {
		my $case = $cases[$index];
		my $shard = int($index / CASES_PER_SHARD);
		my $slot = $index % CASES_PER_SHARD;
		$asm .= "\n/* $case->{name} */\n\t.section .code$shard, \"ax\"\n";
		$asm .= sprintf("\t.org 0x%X\ncase_%u:\n", $slot * BLOCK_BYTES, $index);
		my $before = $case->{before} // [];
		$asm .= join '', map { "\t".render($index, $_)."\n" } @$before;
		$asm .= sprintf("\t.org 0x%X\ncase_%u_entry:\n", $slot * BLOCK_BYTES + ($case->{entry} // ENTRY), $index);
		$asm .= join '', map { "\t".render($index, $_)."\n" } @{$case->{code}};
		$asm .= sprintf("\t.org 0x%X\n", ($slot + 1) * BLOCK_BYTES);
		$asm .= "\t.section .values, \"a\"\n";
		$asm .= join '', map { "\t.long ".render_value($index, $_->[1])."\n" } case_overrides($case);
	}
	write_file($path, "$asm\t.end no-transform\n");
}

# A loop whose first instruction crosses a 32-bit word breaks on hardware; the assembler only warns about it.
sub assemble {
	my ($source, $object) = @_;
	my $log = "$object.log";
	system("$TOOLS-gcc -c -Wa,--no-transform -Wa,-I$RealBin/.. -o $object $source 2>$log") == 0 or die read_file($log);
	my @unaligned = grep { /unaligned loop/ } split /^/, read_file($log);
	die @unaligned if @unaligned;
}

sub read_section {
	my ($directory, $elf, $section) = @_;
	my $path = File::Spec->catfile($directory, "section$section.bin");
	run_tool("$TOOLS-objcopy", '-O', 'binary', '-j', $section, '--set-section-flags', "$section=alloc,load,contents",
		$elf, $path);
	return read_file($path);
}

# One case: number of changed state words, pairs of word number and value, offset and size of the code, code.
sub encode_cases {
	my ($directory, $elf) = @_;
	my @values = unpack 'V*', read_section($directory, $elf, '.values');
	my @streams;
	my $code;
	for my $index (0 .. $#cases) {
		my $slot = $index % CASES_PER_SHARD;
		$code = read_section($directory, $elf, '.code'.int($index / CASES_PER_SHARD)) if $slot == 0;
		my $block = substr $code, $slot * BLOCK_BYTES, BLOCK_BYTES;
		$block =~ s/^(\0*)//;
		my $offset = length $1;
		$block =~ s/\0+$//;
		my @overrides = case_overrides($cases[$index]);
		my $stream = pack 'C', scalar @overrides;
		$stream .= pack 'CV', $_->[0], shift @values for @overrides;
		push @streams, $stream.pack('vv', $offset, length $block).$block;
	}
	die "values are left\n" if @values;
	return @streams;
}

sub format_rows {
	my ($format, $per_line, @values) = @_;
	my $text = '';
	while (my @row = splice @values, 0, $per_line) {
		$text .= "\t".join(', ', map { sprintf $format, $_ } @row).",\n";
	}
	return $text;
}

sub write_cases {
	my ($corpus, @streams) = @_;
	my @base_words = (0) x WORD_COUNT;
	$base_words[$word_index{$_}] = $base{$_} for keys %base;
	my $text = "/* Generated by gen_$corpus.pl. */\n";
	$text .= '#define DSP_CASE_COUNT '.scalar(@cases)."U\n";
	$text .= "static const uint32_t DSP_CASE_BASE[] = {\n".format_rows('0x%08X', 8, @base_words)."};\n";
	$text .= "static const uint8_t DSP_CASE_INPUTS[] = {\n".format_rows('0x%02X', 24, unpack 'C*', join '', @streams)."};\n";
	$text .= "static const char *const DSP_CASE_NAMES[] = {\n".join('', map { "\t\"$_->{name}\",\n" } @cases)."};\n";
	write_file(File::Spec->catfile($RealBin, "$corpus-cases.inc"), $text);
}

sub golden_path {
	my ($corpus) = @_;
	return File::Spec->catfile($RealBin, "$corpus-golden.inc");
}

sub write_golden {
	my ($corpus, $count, $bytes) = @_;
	my $text = "/* Generated by gen_$corpus.pl from two equal hardware captures. */\n#define DSP_CASE_GOLDEN_COUNT ${count}U\n";
	$text .= "static const uint8_t DSP_CASE_GOLDEN[] = {\n".format_rows('0x%02X', 24, unpack 'C*', $bytes)."};\n";
	$text .= "_Static_assert(DSP_CASE_GOLDEN_COUNT == DSP_CASE_COUNT, \"golden of other cases\");\n" if $count;
	write_file(golden_path($corpus), $text);
}

sub clear_golden {
	my ($corpus) = @_;
	write_golden($corpus, 0, "\0");
}

# The words of a case that differ from its input, for both cores.
sub read_capture {
	my ($path) = @_;
	my %cores;
	my $passed = 0;
	for my $line (split /\r?\n/, read_file($path)) {
		$passed = 1 if $line =~ /^# result: PASS /;
		next unless $line =~ /^# DSPCASE (\d) (\d+) "([^"]*)"((?: [0-9A-F]+=[0-9A-F]{8})*)$/;
		my ($core, $index, $name, $words) = ($1, $2, $3, $4);
		my $records = $cores{$core} //= [];
		die "$path: core $core case $index is out of order\n" if $index != @$records || $index >= @cases;
		die "$path: core $core case $index is '$name', expected '$cases[$index]{name}'\n" if $name ne $cases[$index]{name};
		push @$records, $words;
	}
	die "$path: the test did not pass\n" unless $passed;
	die "$path: expected both cores\n" unless keys %cores == 2;
	for my $core (keys %cores) {
		die "$path: core $core is incomplete\n" if @{$cores{$core}} != @cases;
	}
	return $cores{0}, $cores{1};
}

sub import_golden {
	my ($corpus, @paths) = @_;
	my @captures = map { read_capture($_) } @paths;
	my $golden = '';
	my $different = 0;
	for my $index (0 .. $#cases) {
		my @words = map { $_->[$index] } @captures;
		if (grep { $_ ne $words[0] } @words) {
			print "case $index '$cases[$index]{name}' differs:\n", map { "\t$_\n" } @words;
			$different++;
			next;
		}
		my @pairs = map { [ map { hex } split /=/ ] } split ' ', $words[0];
		$golden .= pack 'C', scalar @pairs;
		$golden .= pack 'CV', @$_ for @pairs;
	}
	die "$different cases are not stable\n" if $different;
	write_golden($corpus, scalar @cases, $golden);
	printf "%s: imported %u cases, %u bytes\n", $corpus, scalar @cases, length $golden;
}

sub build {
	my ($corpus) = @_;
	my $directory = tempdir(CLEANUP => 1, TMPDIR => 1);
	my $source = $ENV{XTENSA_CASES_KEEP} // "$directory/$corpus.S";
	write_assembly($source);
	assemble($source, "$directory/$corpus.o");
	my @sections = map { sprintf "--section-start=.code%u=0x%X", $_, CODE_BASE } 0 .. $#cases / CASES_PER_SHARD;
	run_tool("$TOOLS-ld", '--no-relax', '--no-check-sections', '-e', '0', '--section-start=.values=0x10000000', @sections,
		'-o', "$directory/$corpus.elf", "$directory/$corpus.o");
	my @streams = encode_cases($directory, "$directory/$corpus.elf");
	write_cases($corpus, @streams);
	printf "%s: %u cases, %u bytes\n", $corpus, scalar @cases, length join '', @streams;
}

# A corpus whose test compares runs with each other has no golden.
sub corpus_main {
	my (%options) = @_;
	my ($corpus) = $0 =~ /gen_([\w-]+)\.pl$/ or die "unexpected script name $0\n";
	if (@ARGV == 3 && $ARGV[0] eq '--import-hardware') {
		import_golden($corpus, @ARGV[1, 2]);
	} elsif (@ARGV == 1 && $ARGV[0] eq '--clear-golden') {
		clear_golden($corpus);
	} elsif (@ARGV == 0) {
		build($corpus);
		clear_golden($corpus) unless $options{without_golden} || -f golden_path($corpus);
	} else {
		die "usage: $0 [--clear-golden | --import-hardware CAPTURE1 CAPTURE2]\n";
	}
}

1;

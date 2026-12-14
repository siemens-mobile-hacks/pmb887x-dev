package Sie::Toml;

use warnings;
use strict;
use Exporter 'import';
use File::Slurp qw(read_file);
use TOML::Tiny;

our @EXPORT_OK = qw(parseToml);

# TOML::Tiny only implements TOML 1.0, which keeps inline tables on one line.
# Board configs use multi-line inline tables (TOML 1.1), so join them first.
sub joinInlineTables {
	my ($text) = @_;
	my $result = '';
	my $depth = 0;
	my $quote;
	my $length = length($text);

	for (my $i = 0; $i < $length; $i++) {
		my $c = substr($text, $i, 1);

		if (defined $quote) {
			if ($c eq '\\' && substr($quote, 0, 1) eq '"') {
				$result .= substr($text, $i++, 2);
			} elsif (substr($text, $i, length($quote)) eq $quote) {
				$result .= $quote;
				$i += length($quote) - 1;
				undef $quote;
			} else {
				$result .= $c;
			}
			next;
		}

		if ($c eq '"' || $c eq "'") {
			$quote = substr($text, $i, 3) eq $c x 3 ? $c x 3 : $c;
			$result .= $quote;
			$i += length($quote) - 1;
			next;
		}

		if ($c eq '#') {
			my $end = index($text, "\n", $i);
			$end = $length if $end < 0;
			$result .= substr($text, $i, $end - $i) if $depth == 0;
			$i = $end - 1;
			next;
		}

		$depth++ if $c eq '{';
		$depth-- if $c eq '}';
		$c = ' ' if $depth > 0 && ($c eq "\n" || $c eq "\r");
		$result .= $c;
	}

	return $result;
}

sub parseToml {
	my ($file) = @_;
	return TOML::Tiny::from_toml(joinInlineTables(scalar(read_file($file))));
}

1;

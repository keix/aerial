#!/usr/bin/env perl
# aerial.pl
# Unlicense

use strict;
use warnings;

$| = 1;  # autoflush

while (<STDIN>) {
    chomp;
    my $code = int($_);

    if ($code == 278) {
        print "Event driven...\n";
    } else {
        print "Unknown code: $code\n";
    }
}

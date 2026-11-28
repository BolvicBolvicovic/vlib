#!/bin/sh
# Builds tests/selftest/assert_eq_fail.c, whose tests all fail on purpose, and checks the output.
set -u
cd "$(dirname "$0")/../.." || exit 1
bin=$(mktemp)
trap 'rm -f "$bin" "$bin.t.o" "$bin.v.o"' EXIT
# The test file is strict; vtest.c itself is not -Wshadow clean (its macros shadow in main).
${CC:-gcc} -Wall -Wextra -Werror -Wshadow -Wformat=2 -I. -c tests/selftest/assert_eq_fail.c -o "$bin.t.o" || exit 1
${CC:-gcc} -Wall -Wextra -Werror -I. -c vtest.c -o "$bin.v.o" || exit 1
${CC:-gcc} "$bin.t.o" "$bin.v.o" -o "$bin" || exit 1
rc=0
expect() # test, pattern (extended grep, on the squashed output)
{
	out=$("$bin" -s tests/selftest/assert_eq_fail.c -t "$1" | tr '\n' ' ' | tr -s ' ')
	echo "$out" | grep -Eq "$2" || { echo "FAIL $1: $out"; rc=1; return; }
	echo "ok   $1"
}
expect Int       "'ASSERT_EQ\(2 \+ 2, 5\)' left: 4 right: 5"
expect Uint      "left: 255 \(0xff\) right: 256 \(0x100\)"
expect Float     "left: 0.5 right: 0.25"
expect Str       'left: "hello" right: "help"'
expect StrNull   'left: "hello" right: NULL'
expect Ptr       'left: 0x[0-9a-f]+ right: (\(nil\)|0x0|0+) $'
expect Mem       "'ASSERT_EQ\(a, b, sizeof\(a\)\)' first difference at offset 2 \(of 4 bytes\): left: 0x03 right: 0x07"
expect Msg       "'1 > 2' got 42 and text $"
expect Plain     "'1 == 2' $"
expect FirstWins "CLEANUP ran FirstWins FAILED.*'ASSERT_EQ\(1, 2\)' left: 1 right: 2 $"
exit $rc

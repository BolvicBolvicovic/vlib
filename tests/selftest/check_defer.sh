#!/bin/sh
# Builds tests/selftest/defer_fail.c, whose tests all fail on purpose, and checks the output.
set -u
cd "$(dirname "$0")/../.." || exit 1
bin=$(mktemp)
trap 'rm -f "$bin"' EXIT
${CC:-gcc} -Wall -Wextra -Werror -I. tests/selftest/defer_fail.c vtest.c -o "$bin" || exit 1
rc=0
expect() # test, pattern (extended grep, on the squashed output)
{
	out=$("$bin" -s tests/selftest/defer_fail.c -t "$1" | tr '\n' ' ' | tr -s ' ')
	echo "$out" | grep -Eq "$2" || { echo "FAIL $1: $out"; rc=1; return; }
	echo "ok   $1"
}
expect FailingTest 'CLEANUP third CLEANUP local CLEANUP first FailingTest FAILED.*defer_fail.c at line [0-9]+: .1 == 2. POST_TEST $'
expect FailingCleanup 'CLEANUP inner CLEANUP bad CLEANUP outer FailingCleanup FAILED.*cleanup assertion.* POST_TEST $'
expect FailingTestAndCleanup 'CLEANUP last CLEANUP bad FailingTestAndCleanup FAILED.*test assertion.* POST_TEST $'
expect Overflow 'Overflow FAILED.*DEFER: too many cleanups'
exit $rc

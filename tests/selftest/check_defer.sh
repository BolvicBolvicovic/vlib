#!/bin/sh
# Builds tests/selftest/defer_fail.c, whose tests all fail on purpose, and checks the output.
set -u
cd "$(dirname "$0")/../.." || exit 1
bin=$(mktemp)
post=$(mktemp)
trap 'rm -f "$bin" "$post"' EXIT
${CC:-gcc} -Wall -Wextra -Werror -I. tests/selftest/defer_fail.c vtest.c -o "$bin" || exit 1
${CC:-gcc} -Wall -Wextra -Werror -I. tests/selftest/post_fail.c vtest.c -o "$post" || exit 1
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
expect NestedBlocks 'CLEANUP inner CLEANUP outer NestedBlocks FAILED.*nested assertion.* POST_TEST $'
expect BlockExitRunsBeforeNext 'CLEANUP block AFTER BLOCK CLEANUP outer BlockExitRunsBeforeNext FAILED.*late assertion.* POST_TEST $'
expect FailingScopeCleanup 'CLEANUP bad CLEANUP outer FailingScopeCleanup FAILED.*cleanup assertion.* POST_TEST $'
expect HelperDirect 'CLEANUP block CLEANUP helper HelperDirect FAILED.*helper assertion.* POST_TEST $'
expect FailingCleanupWithScope 'CLEANUP last CLEANUP bad CLEANUP in-cleanup FailingCleanupWithScope FAILED.*cleanup assertion.* POST_TEST $'
# Every entry runs exactly once.
for t in NestedBlocks FailingScopeCleanup HelperDirect FailingCleanupWithScope; do
	n=$("$bin" -s tests/selftest/defer_fail.c -t "$t" | grep -c '^CLEANUP')
	[ "$n" -le 3 ] || { echo "FAIL $t ran $n cleanups"; rc=1; }
done
# A failure message printed before a fork is not printed again by a child that calls exit().
fork=$(mktemp)
${CC:-gcc} -Wall -Wextra -Werror -I. tests/selftest/fork_fail.c vtest.c -o "$fork" || exit 1
out=$("$fork" -s tests/selftest/fork_fail.c | cat)
rm -f "$fork"
[ "$(echo "$out" | grep -c 'FailsFirst FAILED')" = 1 ] &&
    echo "ok   ForkedChild" || { echo "FAIL ForkedChild: $out"; rc=1; }
# A failing POST_TEST fails the test and runs once.
out=$("$post" -s tests/selftest/post_fail.c -t PassingTestFailingPost | tr '\n' ' ' | tr -s ' ')
echo "$out" | grep -Eq '^POST_TEST PassingTestFailingPost FAILED.*post assertion.*$' &&
    [ "$(echo "$out" | grep -o POST_TEST: -c)$(echo "$out" | grep -o 'POST_TEST ' | wc -l)" = "01" ] &&
    echo "ok   PassingTestFailingPost" || { echo "FAIL PassingTestFailingPost: $out"; rc=1; }
exit $rc

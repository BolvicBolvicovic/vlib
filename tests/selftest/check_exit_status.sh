#!/bin/sh
# Checks the exit status of the runner: 1 when any test (or test argument) failed, 0 otherwise.
set -u
cd "$(dirname "$0")/../.." || exit 1
dir=$(mktemp -d)
trap 'rm -rf "$dir"' EXIT
${CC:-gcc} -Wall -Wextra -Werror -I. -c vtest.c -o "$dir/vtest.o" || exit 1
rc=0
t=tests/selftest
for n in exit_pass exit_fail exit_arg_fail; do
	${CC:-gcc} -Wall -Wextra -Werror -I. -c $t/$n.c -o "$dir/$n.o" || exit 1
	${CC:-gcc} "$dir/$n.o" "$dir/vtest.o" -o "$dir/$n" || exit 1
done
check() # name, expected status, binary, args...
{
	name=$1 want=$2 bin=$3
	shift 3
	"$bin" "$@" >/dev/null 2>&1
	got=$?
	if [ "$got" = "$want" ]; then echo "ok   $name (exit $got)"; else echo "FAIL $name: exit $got, want $want"; rc=1; fi
}
check "suite, all pass"          0 "$dir/exit_pass"     -s $t/exit_pass.c
check "run all, all pass"        0 "$dir/exit_pass"
check "suite, one test fails"    1 "$dir/exit_fail"     -s $t/exit_fail.c
check "run all, one test fails"  1 "$dir/exit_fail"
check "single test passes"       0 "$dir/exit_fail"     -s $t/exit_fail.c -t Passes
check "single test fails"        1 "$dir/exit_fail"     -s $t/exit_fail.c -t Fails
check "suite, one arg fails"     1 "$dir/exit_arg_fail" -s $t/exit_arg_fail.c
check "run all, one arg fails"   1 "$dir/exit_arg_fail"
exit $rc

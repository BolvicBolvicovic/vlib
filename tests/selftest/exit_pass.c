/* Not part of `make`: built and checked by tests/selftest/check_exit_status.sh. */
#include "vtest.h"

typedef struct { s32 v; } In;

TEST(Passes) { ASSERT_SUCCESS(1); }

TEST_WITH_ARG(ArgPasses, _in)
{
	In* in = _in;
	ASSERT_SUCCESS(in->v >= 0);
}

/* Without registered input: skipped, not a failure. */
TEST_WITH_ARG(NoInput, _in) { ASSERT_SUCCESS(0); }

SETUP_SUITE()
{
	TEST_INPUT(ArgPasses, In, .v = 1);
	TEST_INPUT(ArgPasses, In, .v = 2);
}

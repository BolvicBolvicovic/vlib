/* Not part of `make`: built and checked by tests/selftest/check_exit_status.sh. */
#include "vtest.h"

typedef struct { s32 v; } In;

/* Only the second argument fails. */
TEST_WITH_ARG(ArgFailsOnce, _in)
{
	In* in = _in;
	ASSERT_SUCCESS(in->v != 2);
}

SETUP_SUITE()
{
	TEST_INPUT(ArgFailsOnce, In, .v = 1);
	TEST_INPUT(ArgFailsOnce, In, .v = 2);
}

/* Not part of `make`: built and checked by tests/selftest/check_defer.sh. */
#include "vtest.h"

POST_TEST()
{
	printf("POST_TEST\n");
	ASSERT_SUCCESS(0 && "post assertion");
}

TEST(PassingTestFailingPost)
{
}

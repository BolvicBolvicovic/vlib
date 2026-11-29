/* Not part of `make`: built and checked by tests/selftest/check_defer.sh. */
#include "vtest.h"

static void
say(void* s)
{
	printf("CLEANUP %s\n", (char*)s);
}

static void
quiet(void* s)
{
	(void)s;
}

static void
failing_cleanup(void* s)
{
	printf("CLEANUP %s\n", (char*)s);
	ASSERT_SUCCESS(0 && "cleanup assertion");
}

POST_TEST()
{
	printf("POST_TEST\n");
}

TEST(FailingTest)
{
	char local[] = "local";
	DEFER(say, "first");
	DEFER(say, local); /* the frame is alive when this runs */
	DEFER(say, "third");
	ASSERT_SUCCESS(1 == 2);
	printf("UNREACHABLE\n");
}

TEST(FailingCleanup)
{
	DEFER(say, "outer");
	DEFER(failing_cleanup, "bad");
	DEFER(say, "inner");
}

TEST(FailingTestAndCleanup)
{
	DEFER(failing_cleanup, "bad");
	DEFER(say, "last");
	ASSERT_SUCCESS(0 && "test assertion");
}

static void
nest(s32 depth)
{
	DEFER(quiet, 0);
	if (depth > 0)
		nest(depth - 1);
}

TEST(Overflow)
{
	nest(VTEST_DEFER_MAX);
}

TEST(NestedBlocks)
{
	DEFER(say, "outer");
	{
		DEFER(say, "inner");
		ASSERT_SUCCESS(0 && "nested assertion");
	}
}

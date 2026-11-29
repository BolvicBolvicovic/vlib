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

/* Scopes pending at the same time (one per frame) count against VTEST_DEFER_MAX. */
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

TEST(BlockExitRunsBeforeNext)
{
	{
		DEFER(say, "block");
	}
	printf("AFTER BLOCK\n");
	DEFER(say, "outer");
	ASSERT_SUCCESS(0 && "late assertion");
}

TEST(FailingScopeCleanup)
{
	DEFER(say, "outer");
	{
		DEFER(failing_cleanup, "bad");
	}
	printf("UNREACHABLE\n");
}

static void
helper(void)
{
	vtest_defer(say, "helper", __LINE__);
}

TEST(HelperDirect)
{
	char local[] = "block";
	helper();
	DEFER(say, local);
	ASSERT_SUCCESS(0 && "helper assertion");
}

/* A cleanup with a scope of its own that fails: the scope entry runs once, in the cleanup's frame. */
static void
cleanup_with_scope(void* s)
{
	char local[] = "in-cleanup";
	DEFER(say, local);
	failing_cleanup(s);
}

TEST(FailingCleanupWithScope)
{
	DEFER(cleanup_with_scope, "bad");
	DEFER(say, "last");
}

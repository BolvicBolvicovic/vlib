#include "vtest.h"

static char g_log[64];
static u32  g_len;
static s32  g_count;

static void
log_int(void* p) /* logs the current value as a letter */
{
	g_log[g_len++] = (char)('a' + *(int*)p);
	g_log[g_len]   = 0;
}

static void
count(void* p)
{
	(void)p;
	g_count++;
}

static const char* g_expect; /* log POST_TEST must see, for cleanups running after the body */

POST_TEST()
{
	if (g_expect)
		ASSERT_SUCCESS(strcmp(g_log, g_expect) == 0);
	g_expect = 0;
	g_len    = 0;
	g_log[0] = 0;
	g_count  = 0;
}

TEST(DeferLifoOnBlockExit)
{
	{
		int a = 0, b = 0;
		DEFER(log_int, &a);
		DEFER(log_int, &b);
		a = 1; /* seen at cleanup time */
		b = 2;
	}
	ASSERT_SUCCESS(strcmp(g_log, "cb") == 0);
}

static void
early_return(void)
{
	int v = 0;
	DEFER(log_int, &v);
	return;
}

TEST(DeferEarlyReturn)
{
	early_return();
	ASSERT_SUCCESS(strcmp(g_log, "a") == 0);
}

TEST(DeferLoopBeyondLimit)
{
	for (s32 i = 0; i < 2 * VTEST_DEFER_MAX; i++)
	{
		DEFER(count, 0);
		ASSERT_SUCCESS(g_count == i);
	}
	ASSERT_SUCCESS(g_count == 2 * VTEST_DEFER_MAX);
}

static void
helper(void)
{
	static int v = 25;
	vtest_defer(log_int, &v, __LINE__);
}

TEST(DeferDirectRunsAtTestEnd)
{
	helper();
	ASSERT_SUCCESS(g_len == 0);
	g_expect = "z";
}

TEST_WITH_ARG(DeferWithArg, n)
{
	int local = *(int*)n;
	DEFER(log_int, &local);
	local += 1;
	g_expect = *(int*)n == 1 ? "c" : "d";
}

SETUP_SUITE()
{
	static int one = 1, two = 2;
	TEST_INPUT_PTR(DeferWithArg, &one);
	TEST_INPUT_PTR(DeferWithArg, &two);
}

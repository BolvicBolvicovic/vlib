#include "vtest.h"
#include <unistd.h>
#include <sys/wait.h>

static char g_log[256];
static u32  g_len;

static void
log_char(void* c)
{
	g_log[g_len++] = *(char*)c;
	g_log[g_len]   = 0;
}

/* Logs the int a cleanup points to, as a letter, so it can read a local after it changed. */
static void
log_int(void* p)
{
	char c = (char)('a' + *(int*)p);
	log_char(&c);
}

static s32 g_count;

static void
count(void* p)
{
	(void)p;
	g_count++;
}

static const char* g_expect; /* log POST_TEST must see, for cleanups that run after the test body */

/* Every test starts with an empty log. */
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
	static char a = 'a', b = 'b';
	{
		DEFER(log_char, &a);
		DEFER(log_char, &b);
		ASSERT_SUCCESS(g_len == 0);
	}
	ASSERT_SUCCESS(strcmp(g_log, "ba") == 0); /* before the next statement */
}

TEST(DeferPointsToLocals)
{
	{
		char a = 'a', b = 'b';
		DEFER(log_char, &a);
		DEFER(log_char, &b);
	}
	ASSERT_SUCCESS(strcmp(g_log, "ba") == 0);
}

TEST(DeferSeesReassignedValue)
{
	{
		int v = 0;
		DEFER(log_int, &v);
		v = 2;
	}
	ASSERT_SUCCESS(strcmp(g_log, "c") == 0);
}

TEST(DeferLoopBeyondLimit)
{
	for (s32 i = 0; i < 100; i++)
	{
		DEFER(count, 0);
		ASSERT_SUCCESS(g_count == i);
	}
	ASSERT_SUCCESS(g_count == 100);
	ASSERT_SUCCESS(g_assert_ctx.ndefer == 0);
}

TEST(DeferLoopBreakContinue)
{
	for (s32 i = 0; i < 6; i++)
	{
		int v = i;
		DEFER(log_int, &v);
		if (i == 1)
			continue;
		if (i == 3)
			break;
	}
	ASSERT_SUCCESS(strcmp(g_log, "abcd") == 0);
}

static void
early_return(s32 which)
{
	char a = 'a', b = 'b';
	DEFER(log_char, &a);
	if (which == 0)
		return;
	DEFER(log_char, &b);
}

TEST(DeferEarlyReturn)
{
	early_return(0);
	ASSERT_SUCCESS(strcmp(g_log, "a") == 0);
	early_return(1);
	ASSERT_SUCCESS(strcmp(g_log, "aba") == 0);
}

static char g_end = 'z';

/* Test-end scope: runs after the test returns, not when the helper does. */
static void
helper(void)
{
	vtest_defer(log_char, &g_end, __LINE__);
}

TEST(DeferDirectRunsAtTestEnd)
{
	helper();
	ASSERT_SUCCESS(g_len == 0);
	g_expect = "z";
}

TEST_WITH_ARG(DeferWithArg, n)
{
	int* v = n;
	int  local = *v;
	DEFER(log_int, &local);
	local += 1;
	ASSERT_SUCCESS(g_len == 0);
	g_expect = *v == 1 ? "c" : "d"; /* the cleanup sees the incremented value */
}

SETUP_SUITE()
{
	static int one = 1, two = 2;
	TEST_INPUT_PTR(DeferWithArg, &one);
	TEST_INPUT_PTR(DeferWithArg, &two);
}

TEST(DeferForkedChild)
{
	pid_t pid = fork();
	ASSERT_SUCCESS(pid >= 0);
	if (pid == 0)
		_exit(0);
	waitpid(pid, 0, 0);
}

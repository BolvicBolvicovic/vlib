#include "vtest.h"

static char g_log[16];
static u32  g_len;

static void
log_char(void* c)
{
	g_log[g_len++] = *(char*)c;
	g_log[g_len]   = 0;
}

/* Every test of this suite defers 'a' then 'b': POST_TEST sees them run LIFO. */
POST_TEST()
{
	ASSERT_SUCCESS(strcmp(g_log, "ba") == 0);
	g_len = 0;
	g_log[0] = 0;
}

TEST(DeferLifoOnReturn)
{
	static char a = 'a', b = 'b';
	DEFER(log_char, &a);
	DEFER(log_char, &b);
	ASSERT_SUCCESS(g_len == 0);
}

TEST(DeferPointsToLocals)
{
	char a = 'a', b = 'b';
	DEFER(log_char, &a);
	DEFER(log_char, &b);
}

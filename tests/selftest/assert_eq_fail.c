/* Not part of `make`: built and checked by tests/selftest/check_assert_eq.sh. */
#include "vtest.h"

static void
cleanup(void* s)
{
	printf("CLEANUP %s\n", (char*)s);
}

TEST(Int)     { ASSERT_EQ(2 + 2, 5); }
TEST(Uint)    { ASSERT_EQ(255u, 256); }
TEST(Float)   { ASSERT_EQ(0.5, 0.25); }
TEST(Str)     { ASSERT_EQ("hello", "help"); }
TEST(StrNull) { ASSERT_EQ("hello", (char*)0); }
TEST(Ptr)     { s32 x = 0; ASSERT_EQ(&x, (s32*)0); }
TEST(Mem)
{
	u8 a[] = { 1, 2, 3, 4 };
	u8 b[] = { 1, 2, 7, 4 };
	ASSERT_EQ(a, b, sizeof(a));
}
TEST(Msg)     { ASSERT_MSG(1 > 2, "got %d and %s", 42, "text"); }
TEST(Plain)   { ASSERT(1 == 2); }
/* The first failure is reported with its details, a later one in a cleanup does not replace them. */
TEST(FirstWins)
{
	DEFER(cleanup, "ran");
	ASSERT_EQ(1, 2);
}

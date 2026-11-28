/* Not part of `make`: built and checked by tests/selftest/check_assert_typed.sh. */
#include "vtest.h"

TEST(Int)    { ASSERT_EQ_INT(2 + 2, 5); }
TEST(Uint)   { ASSERT_EQ_UINT(255, 256); }
TEST(Str)    { ASSERT_EQ_STR("hello", "help"); }
TEST(StrNull){ ASSERT_EQ_STR("hello", (char*)0); }
TEST(Mem)
{
	u8 a[] = { 1, 2, 3, 4 };
	u8 b[] = { 1, 2, 7, 4 };
	ASSERT_EQ_MEM(a, b, sizeof(a));
}
TEST(Msg)    { ASSERT_MSG(1 > 2, "got %d and %s", 42, "text"); }
TEST(Plain)  { ASSERT(1 == 2); }

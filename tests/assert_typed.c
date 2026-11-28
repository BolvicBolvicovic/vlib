#include "vtest.h"

static s32
bump(s32* n)
{
	return ++*n;
}

TEST(EqIntPasses)
{
	ASSERT_EQ_INT(-5, -5);
	ASSERT_EQ_INT((s8)-1, (s64)-1);
	ASSERT_EQ_INT(1LL << 40, 1LL << 40);
}

TEST(EqUintPasses)
{
	ASSERT_EQ_UINT(0xffffffffffffffffULL, (u64)-1);
	ASSERT_EQ_UINT((u8)200, 200u);
}

TEST(EqStrPasses)
{
	char buf[] = "abc";
	ASSERT_EQ_STR(buf, "abc");
	ASSERT_EQ_STR((char*)0, (char*)0);
	ASSERT_EQ_STR("", "");
}

TEST(EqMemPasses)
{
	u8 a[] = { 1, 2, 3, 4 };
	u8 b[] = { 1, 2, 3, 9 };
	ASSERT_EQ_MEM(a, b, 3);
	ASSERT_EQ_MEM(a, b, 0);
	ASSERT_EQ_MEM((void*)0, (void*)0, 4);
}

TEST(MsgPasses)
{
	ASSERT_MSG(1 == 1, "never printed %d", 1);
	ASSERT_MSG(1 == 1, "no argument");
}

TEST(ArgumentsEvaluatedOnce)
{
	s32 n = 0;
	ASSERT_EQ_INT(bump(&n), 1);
	ASSERT_EQ_INT(n, 1);
	ASSERT_EQ_UINT(bump(&n), 2);
	ASSERT_EQ_INT(n, 2);
	ASSERT_EQ_STR((bump(&n), "x"), "x");
	ASSERT_EQ_INT(n, 3);
	u8 a[2] = { 0, 0 };
	ASSERT_EQ_MEM((bump(&n), a), (bump(&n), a), bump(&n) - 4 + 2);
	ASSERT_EQ_INT(n, 6);
	ASSERT_MSG(bump(&n) == 7, "n = %d", n);
	ASSERT_EQ_INT(n, 7);
}

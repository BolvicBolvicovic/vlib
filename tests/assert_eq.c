#include "vtest.h"
#include <stdbool.h>

typedef enum Color Color;
enum Color
{
	ColorRed,
	ColorBlue,
};

typedef struct Point Point;
struct Point
{
	s32 x;
	s32 y;
};

static s32
bump(s32* n)
{
	return ++*n;
}

TEST(EqOneArgument)
{
	ASSERT_EQ(1 == 1);
	ASSERT_EQ(memcmp("ab", "ab", 2) == 0);
}

TEST(EqIntegers)
{
	ASSERT_EQ(-5, -5);
	ASSERT_EQ((s8)-1, (s64)-1);
	ASSERT_EQ(1LL << 40, 1LL << 40);
	ASSERT_EQ(0xffffffffffffffffULL, (u64)-1);
	ASSERT_EQ((u8)200, 200u);
	ASSERT_EQ(true, 1);
	ASSERT_EQ('a', 97);
	ASSERT_EQ(ColorBlue, 1);
}

TEST(EqFloats)
{
	ASSERT_EQ(0.5, 1.0 / 2);
	ASSERT_EQ(1.5f, 1.5);
}

TEST(EqStrings)
{
	char        buf[] = "abc";
	const char* none  = 0;
	ASSERT_EQ(buf, "abc");
	ASSERT_EQ(none, (char*)0);
	ASSERT_EQ("", "");
}

TEST(EqPointers)
{
	Point  p = { 1, 2 };
	Point* q = &p;
	ASSERT_EQ(q, &p);
	ASSERT_EQ((Point*)0, NULL);
}

TEST(EqMemory)
{
	u8    a[] = { 1, 2, 3, 4 };
	u8    b[] = { 1, 2, 3, 9 };
	Point p   = { 1, 2 };
	ASSERT_EQ(a, b, 3);
	ASSERT_EQ(a, b, 0);
	ASSERT_EQ(&p, (&(Point){ 1, 2 }), sizeof(p)); /* a top-level brace comma needs parentheses */
}

TEST(MsgPasses)
{
	ASSERT_MSG(1 == 1, "never printed %d", 1);
	ASSERT_MSG(1 == 1, "no argument");
}

TEST(ArgumentsEvaluatedOnce)
{
	s32 n = 0;
	u8  a[2] = { 0, 0 };
	ASSERT_EQ(bump(&n), 1);
	ASSERT_EQ(n, 1);
	ASSERT_EQ((bump(&n), "x"), "x");
	ASSERT_EQ(n, 2);
	ASSERT_EQ((bump(&n), a), (bump(&n), a), (size_t)(bump(&n) - 3));
	ASSERT_EQ(n, 5);
	ASSERT_MSG(bump(&n) == 6, "n = %d", n);
	ASSERT_EQ(n, 6);
}

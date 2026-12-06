#include "vtest.h"

TEST(AssertClock)
{
	ASSERT_CLOCK_START(loop);
	volatile int x = 0;
	for (int i = 0; i < 1000; i++)
		x += i;
	ASSERT_MSG(0, "s=%llu", (unsigned long long)loop_start);
	ASSERT_CLOCK_END(loop, 1000000000ull);
}

TEST(TicksMonotonic)
{
	u64 a = vtest_ticks();
	u64 b = vtest_ticks();
	ASSERT_MSG(b >= a && b - a < 1000000000ull, "a=%llu b=%llu", (unsigned long long)a, (unsigned long long)b);
}

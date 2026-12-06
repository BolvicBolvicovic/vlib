#include "vtest.h"

TEST(AssertClock)
{
	ASSERT_CLOCK_START(loop);
	volatile int x = 0;
	for (int i = 0; i < 1000; i++)
		x += i;
	ASSERT_CLOCK_END(loop, 1000000000ull);
}

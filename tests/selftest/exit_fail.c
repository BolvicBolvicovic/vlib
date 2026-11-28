/* Not part of `make`: built and checked by tests/selftest/check_exit_status.sh. */
#include "vtest.h"

TEST(Passes) { ASSERT_SUCCESS(1); }
TEST(Fails)  { ASSERT_SUCCESS(0); }

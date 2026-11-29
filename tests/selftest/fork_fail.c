/* Not part of `make`: built and checked by tests/selftest/check_defer.sh. */
#include "vtest.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

/* The report of this test is still in the stdio buffer (piped output) unless the runner flushed it. */
TEST(FailsFirst)
{
	ASSERT_SUCCESS(0 && "first");
}

/* The child ends with exit(): it would print the parent's buffered output a second time. */
TEST(ForksAfter)
{
	pid_t pid = fork();
	ASSERT_SUCCESS(pid >= 0);
	if (pid == 0)
		exit(0);
	waitpid(pid, 0, 0);
}

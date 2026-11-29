/* Built and checked by tests/selftest/check_defer.sh. */
#include "vtest.h"
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>

TEST(FailsFirst)
{
	ASSERT_SUCCESS(0 && "first");
}

TEST(ForksAfter) /* a child's exit() must not reprint the parent's buffered output */
{
	pid_t pid = fork();
	ASSERT_SUCCESS(pid >= 0);
	if (pid == 0)
		exit(0);
	waitpid(pid, 0, 0);
}

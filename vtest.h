/*************************************************
 *         VTEST - Simple Test Framework         *
 *                     API                       *
 *************************************************/

/*************************************************
 * Description:                                  *
 * VTEST is test framework aimed for small size  *
 * project. It is easy to use for it has a       *
 * minimal amount of features by design.         *
 *************************************************/

/*************************************************
 * Usage:                                        *
 * A suite is a .c file containing some tests.   *
 * A good practice is to use directories if one  *
 * needs to specify a kind of suite.             *
 * Example: in test/extensions/new_extensions.c  *
 * #include "vtest.h"                            *
 * #include "new_extensions.h"                   *
 *                                               *
 * TEST(FeatureFoo)                              *
 * {                                             *
 *	ASSERT_SUCCESS(foo("bar") == FeatureOk); *
 * }                                             *
 *                                               *
 * TEST_WITH_ARG(FeatureBar, _bar)               *
 * {                                             *
 *	Bar* bar = _bar;                         *
 *	ASSERT_FAILURE(bar->func("foo") == 0);   *
 * }                                             *
 *                                               *
 * SETUP_SUITE()                                 *
 * {                                             *
 *	TEST_INPUT(FeatureBar, Bar, .func=bAR);  *
 *	TEST_INPUT(FeatureBar, Bar, .func=baR);  *
 * }                                             *
 *                                               *
 * Compile and link all tests files with vtest.c *
 * and run the executable.                       *
 * `--help` shows the available options.         *
 *************************************************/

/** TODO Roadmap!
 *  - Add a logger which prints based on an enum.
 *  - Consider tagging tests that want to execute the pre/post meta-functions.
 *  - Improve ASSERT feedback.
 *  - Filter option which would run all suites containing the user input. Same for tests.
 *  - Runtime controle options (i.e. `--repeat`, etc...).
 *  - Standard report of elapsed time. 
 *  - Wrap Vtest in the runner with a meta-Vtest which contains runtime information.
 *  - JSON output for CI.
 */

#ifndef VTEST_H
#define VTEST_H

#ifdef _MSC_VER
#error "MSVC not supported. Consider GCC or CLANG instead."
#endif

#if !defined(__i386__) && !defined(__x86_64__)
#error "Architecture currently not supported"
#endif

#include "c_types.h"
#include "bits.h"
#include "arena.h"
#include "vlist.h"  // IWYU pragma: keep
#include <stdio.h>  // IWYU pragma: keep
#include <string.h> // IWYU pragma: keep
#include <stddef.h>
#include <setjmp.h>
#include <immintrin.h>

typedef enum   VtestType   VtestType;
typedef struct Vtest       Vtest;
typedef struct AssertCtx   AssertCtx;
typedef struct DeferEntry  DeferEntry;
typedef struct VtestScope  VtestScope;
typedef enum   AssertFlags AssertFlags;
typedef void (*VtestFn)(void*);

/** struct Vtest!
 *  Contains the meta-data of each registered function
 *  whether it is a test or a meta-function.
 *  Vtest arrays are discriminated by section name.
 *  Each function is registered at compile-time in a dedicated section.
 *
 *  Because these sections are 32 bytes aligned, it is important to keep them 32 bytes long.
 *  Avoid adding the __attribute__((aligned(32))) else will silently double the size of the struct.
 *  Ta add more data in the future, consider playing with the pointers last bits.
 */
struct Vtest
{
	char*       name;
	VtestFn     func;
	void*       args;
	char*       file;
};

/*! Maximum number of pending DEFER cleanups of a single test. */
#define VTEST_DEFER_MAX 32

/** struct DeferEntry!
 *  A cleanup registered with DEFER or vtest_defer().
 *  `done` is set before the cleanup runs, so it never runs twice.
 */
struct DeferEntry
{
	VtestFn fn;
	void*   arg;
	bool    done;
};

/** struct VtestScope!
 *  Hidden variable declared by DEFER: it ends the entry when its block exits.
 */
struct VtestScope
{
	s32 index;
};

/** enum AssertFlags!
 *  State of the current test, kept in AssertCtx.flags.
 */
enum AssertFlags
{
	AssertFailed  = BIT0, /*! A failure was recorded for the current test (first one wins). */
	AssertGuarded = BIT1, /*! Cleanups or POST_TEST are running. */
	AssertPostRan = BIT2, /*! POST_TEST already ran for the current test. */
};

/*! Size of the buffer holding the details of a failed assertion. Longer details are truncated. */
#define VTEST_MSG_SIZE 512

/** struct AssertCtx!
 *  Used by all ASSERT-kind macros to register the assertion and its line in the suite.
 *  The jmp_buf is used as the checkpoint before executing a test.
 *  If the test fails, the code will jump back to the checkpoint and take the failure path.
 *  The pending DEFER entries are run LIFO before that jump, while the failing test's frame is alive.
 *  guard_jmp protects the cleanups and POST_TEST: an assertion failing there jumps to it
 *  instead of the checkpoint, so it can neither recurse nor skip the remaining cleanups.
 *  guard_base is the stack height when the guarded call started: on a failure there, the entries
 *  pushed above it (by the failing cleanup) run before the jump, while their frame is alive.
 */
struct AssertCtx
{
	jmp_buf    jmpbuffer;
	jmp_buf    guard_jmp;
	s32        line;
	char*      assertion;
	u32        flags;     /*! AssertFlags of the current test. */
	u32        ndefer;
	u32        guard_base;
	DeferEntry current;
	DeferEntry defers[VTEST_DEFER_MAX];
	char       message[VTEST_MSG_SIZE]; /*! Details of the first failure (both sides), empty if none. */
};

extern AssertCtx g_assert_ctx;

/*! Record a failure, run the pending DEFER cleanups and jump to the runner. Used by ASSERT. */
__attribute__((noreturn)) void vtest_fail(s32 line, char* assertion);
/*! Push a cleanup on the DEFER stack and return its index. Used by DEFER. */
s32 vtest_defer(VtestFn fn, void* arg, s32 line);
/*! Run the cleanup of a scope (unless a failure already did) and pop the finished entries. Used by DEFER. */
void vtest_scope_end(VtestScope* scope);
/*! Comparisons behind the two-argument ASSERT_EQ: fail with both sides when a != b. */
void vtest_eq_s(s32 line, char* assertion, long long a, long long b);
void vtest_eq_u(s32 line, char* assertion, unsigned long long a, unsigned long long b);
void vtest_eq_f(s32 line, char* assertion, double a, double b);
void vtest_eq_str(s32 line, char* assertion, const char* a, const char* b);
void vtest_eq_ptr(s32 line, char* assertion, const void* a, const void* b);
/*! Comparison behind the three-argument ASSERT_EQ: fail with the first differing byte. */
void vtest_eq_mem(s32 line, char* assertion, const void* a, const void* b, size_t n);
/*! Fail with a printf-style message (ASSERT_MSG). */
__attribute__((noreturn, format(printf, 3, 4)))
void vtest_fail_msg(s32 line, char* assertion, const char* fmt, ...);

#define ASSERT_VERBOSE 1

#define CAT_(a, b) a##b
#define CAT(a, b)  CAT_(a, b)
#define STR_(a)    #a
#define STR(a)     STR_(a)
#define UNIQUE(a)  CAT(a, __COUNTER__)

/** Section holding the Vtest array of a given type.
 *  ELF linkers define __start_<section>/__stop_<section> for such sections.
 *  PE linkers do not, but they merge "name$x" sections sorted by "x": entries go in "$m",
 *  and vtest.c puts a guard in "$a" and an end marker in "$z".
 */
#ifdef _WIN32
#define VTEST_SECTION(Type)       ".vt_" STR(Type) "$m"
#else
#define VTEST_SECTION(Type)       STR(Type)
#endif

/**
 *  Declare a global Vtest that will be stored in its dedicated section
 *  before proceding to define the test.
 */
#define __TEST(name, arg, Type)                  \
	static void  name(void*);                \
	__attribute__((section(VTEST_SECTION(Type)), used))\
	static Vtest CAT(_vtest_,name) =         \
	{ STR(name), name, 0, __FILE__ };        \
	static void  name(__attribute__((unused)) void* arg)

#define _TEST(name, Type)        __TEST(name, __unused, Type)
/** Classic test with no argument!
 *  @param name
 */
#define TEST(name)                _TEST(name, VtestTypeTest)
/*! Meta function run before every test */
#define PRE_TEST()                _TEST(UNIQUE(_vtest_pretest_), VtestTypePreTest)
/*! Meta function run after every test, passing or failing (a failing one has its DEFER cleanups run first). */
#define POST_TEST()               _TEST(UNIQUE(_vtest_posttest_), VtestTypePostTest)
/** Meta function run at the start of the suite.
 *  There are registered inputs to tests with argument.
 *  Note that you can use a hidden @param _ss_arena of type arena_t* to push stuff on the heap.
 *  That param can be passed as argument to further tests with argument.
 */
#define SETUP_SUITE()           __TEST(UNIQUE(_vtest_setupsuite_), _ss_arena, VtestTypeSetupSuite)
/*! Meta function run at the end of the suite */
#define TEARDOWN_SUITE()         _TEST(UNIQUE(_vtest_teardownsuite_), VtestTypeTeardownSuite)
/** Test with argument!
 *  @param name
 *  @param arg  Name of the argument. Assign it to a pointer to the user defined input struct.
 */
#define TEST_WITH_ARG(name, arg) __TEST(name, arg, VtestTypeTestWithArg)

/** Test input pointer!
 *  Register an input of a pointer to a user defined struct for a test with argument.
 *  @param test The name of the registered test.
 *  @param ptr  The pointer variable.
 */
#define TEST_INPUT_PTR(test, ptr)                                       \
	do                                                              \
	{                                                               \
		arena_t* ar   = _ss_arena;                              \
		VNode*   node = ARENA_PUSH_STRUCT(ar, VNode);           \
		node->data    = ptr;                                    \
		VList* list   = _vtest_##test.args;                     \
		if (list == 0)                                          \
		{                                                       \
			list = ARENA_PUSH_STRUCT(ar, VList);            \
			_vtest_##test.args = list;                      \
		}                                                       \
		VList_push_back(list, node);                            \
	} while (0)

/** Test input!
 *  Register an input of a user defined type for a test with argument.
 *  @param test        The name of the registered test.
 *  @param arg_type    The struct input type.
 *  @param __VA_ARGS__ The elements of the struct.
 */
#define TEST_INPUT(test, arg_type, ...)                                 \
	do                                                              \
	{                                                               \
		arena_t* ar   = _ss_arena;                              \
		void*    ag   = ARENA_PUSH_STRUCT(ar, arg_type);        \
		VNode*   node = ARENA_PUSH_STRUCT(ar, VNode);           \
		memmove(ag, &(arg_type){__VA_ARGS__}, sizeof(arg_type));\
		node->data  = ag;                                       \
		VList* list = _vtest_##test.args;                       \
		if (list == 0)                                          \
		{                                                       \
			list = ARENA_PUSH_STRUCT(ar, VList);            \
			_vtest_##test.args = list;                      \
		}                                                       \
		VList_push_back(list, node);                            \
	} while (0)

/** Deferred cleanup, bound to the enclosing block!
 *  Push `fn(arg)` on a LIFO stack of VTEST_DEFER_MAX entries.
 *  The cleanup runs when the enclosing block exits (end of block, return, break, continue),
 *  while the block's locals are still alive, so `arg` may point to them and the cleanup sees
 *  their current value. It also runs, LIFO with the others, right before the jump back to the
 *  runner if an assertion fails (a longjmp skips the block exits, so nothing runs twice).
 *  In a loop each iteration's cleanups run at the end of the iteration: the VTEST_DEFER_MAX limit
 *  applies to entries pending at the same time. A test that overflows the stack fails.
 *
 *  DEFER declares a hidden variable (GCC/Clang `cleanup` attribute): it cannot be the only statement
 *  of an unbraced if/else/for/while and cannot directly follow a label (before C23).
 *  A test that forks should end its children with _exit(): exit() would run their copy of
 *  the stdio buffers and cleanups of the runner.
 *
 *  To register a cleanup for the end of the whole test (from a helper function that returns
 *  before it), call vtest_defer(fn, arg, __LINE__) directly: it runs after the test returns,
 *  or on a failure, so `arg` must not point into a frame that has already returned.
 *  The order between such an entry and a block's DEFER is up to the test.
 *  @param fn  void (*)(void*)
 *  @param arg void*
 */
#define DEFER(fn, arg)                                                                \
	__attribute__((cleanup(vtest_scope_end)))                                     \
	VtestScope UNIQUE(_vtest_scope_) = { vtest_defer((fn), (arg), __LINE__) }

#ifdef ASSERT
#warning "Are you sure to use <assert.h>?"
#else
/*! Assertion routine that use jmp_buf instead of crashing. */
#define ASSERT(eq)                                        \
	do                                                \
	{                                                 \
		if (!(eq))                                \
			vtest_fail(__LINE__, #eq);        \
	} while (0)
#endif

/** Equality assertion!
 *  ASSERT_EQ(cond)     same as ASSERT(cond).
 *  ASSERT_EQ(a, b)     a == b, and on failure prints both values. The comparison follows the type of `a`
 *                      (_Generic): signed integers as long long, unsigned integers, bool and enums as
 *                      unsigned long long, floating point exactly, char* as NUL-terminated strings
 *                      (NULL-safe), any other pointer by address. Arrays decay: a char array is a string,
 *                      other arrays are compared by address, use the three-argument form for their contents.
 *  ASSERT_EQ(a, b, n)  the n bytes at a and b are equal (memcmp), and on failure prints the first difference.
 *  Each argument is evaluated exactly once. The form is picked by counting the top-level commas, and braces
 *  do not hide a comma from the preprocessor: write a compound literal argument as `((T){ 1, 2 })`.
 */
#define ASSERT_EQ(...)            CAT(VTEST_EQ_, VTEST_NARG(__VA_ARGS__))(__VA_ARGS__)
#define VTEST_NARG(...)           VTEST_NARG_(__VA_ARGS__, 3, 2, 1, 0)
#define VTEST_NARG_(_1, _2, _3, N, ...) N
#define VTEST_EQ_1(eq)            ASSERT(eq)
#define VTEST_EQ_2(a, b)                                                        \
	_Generic((a),                                                           \
		char*:              vtest_eq_str, const char*:        vtest_eq_str, \
		_Bool:              vtest_eq_u,   char:               vtest_eq_s,   \
		signed char:        vtest_eq_s,   unsigned char:      vtest_eq_u,   \
		short:              vtest_eq_s,   unsigned short:     vtest_eq_u,   \
		int:                vtest_eq_s,   unsigned int:       vtest_eq_u,   \
		long:               vtest_eq_s,   unsigned long:      vtest_eq_u,   \
		long long:          vtest_eq_s,   unsigned long long: vtest_eq_u,   \
		float:              vtest_eq_f,   double:             vtest_eq_f,   \
		long double:        vtest_eq_f,                                     \
		default:            vtest_eq_ptr)                                   \
	(__LINE__, "ASSERT_EQ(" #a ", " #b ")", (a), (b))
#define VTEST_EQ_3(a, b, n)       vtest_eq_mem(__LINE__, "ASSERT_EQ(" #a ", " #b ", " #n ")", (a), (b), (n))

/*! More specific name for should successed assertions */
#define ASSERT_SUCCESS(eq) ASSERT(eq)

/*! More specific name for should fail assertions */
#define ASSERT_FAILURE(eq) ASSERT(!(eq))

/*! Same as ASSERT with a printf-style message printed on failure. The message is only evaluated on failure. */
#define ASSERT_MSG(cond, ...)                                            \
	do                                                               \
	{                                                                \
		if (!(cond))                                             \
			vtest_fail_msg(__LINE__, #cond, __VA_ARGS__);    \
	} while (0)

/*! Assertion routine for running a test in a maximum amount of cycles start */
#define ASSERT_CLOCK_START(name)\
	u64 name##_start;       \
	u32 name##_shadow;      \
	name##_start = __rdtscp(&(name##_shadow))
/*! Assertion routine for running a test in a maximum amount of cycles end */
#define ASSERT_CLOCK_END(name, max_cycles)      \
	u64 name##_end;                         \
	name##_end = __rdtscp(&(name##_shadow));\
	__asm__ volatile("":::"memory");        \
	ASSERT((name##_end - name##_start) < max_cycles)
#endif

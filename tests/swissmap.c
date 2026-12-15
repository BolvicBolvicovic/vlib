#include "vtest.h"
#include "swissmap.h"

#include <assert.h>
#include <arena.h>

SWISSMAP_DECLARE_DEFAULT(floatmap, float);
SWISSMAP_DEFINE_FUNCTIONS_DEFAULT(floatmap, float);

static floatmap* swissmap = 0;
static char*     test     = "test";
static f64       value    = 42;

TEST(GetFailure)
{
	ASSERT_FAILURE(floatmap_get(swissmap, test));
}

TEST(FullCycleSuccess)
{
	floatmap_put(swissmap, test, value);

	ASSERT_SUCCESS(floatmap_get(swissmap, test));
	ASSERT_SUCCESS(*floatmap_get(swissmap, test) == 42);

	floatmap_delete(swissmap, test);

	ASSERT_FAILURE(floatmap_get(swissmap, test));
}

TEST_WITH_ARG(DynamicStringKey, _ss_arena)
{
	arena_t*  arena   = _ss_arena;
	char*     literal = ARENA_PUSH_ARRAY(arena, char, 5);
	const u32 sm_cap  = 16;
	floatmap* sm	  = floatmap_new(arena, sm_cap);

	memcpy(literal, test, 5);

	for (u32 i = 0; i <= sm_cap; i++)
	{
		literal[1] += i;

		char*	key = ARENA_PUSH_ARRAY(arena, char, 5);

		memcpy(key, literal, 5);
		bool	added = floatmap_put(sm, key, (f64)i);

		ASSERT_EQ(added, i != sm_cap);

		if (i == sm_cap)
			ASSERT_FAILURE(floatmap_get(sm, literal));
		else
		{
			ASSERT_SUCCESS(floatmap_get(sm, literal));
			ASSERT_SUCCESS(*floatmap_get(sm, literal) == i);
		}
	}
}

TEST_WITH_ARG(ConstStringKey, _ss_arena)
{
	const char* key = "const key";
	floatmap*   sm  = floatmap_new(_ss_arena, 16);

	ASSERT_SUCCESS(floatmap_put(sm, key, 7));
	ASSERT_EQ(*floatmap_get(sm, "const key"), 7.0f);
	ASSERT_EQ(sm->size, 1);

	floatmap_delete(sm, "const key");

	ASSERT_FAILURE(floatmap_get(sm, key));
}

TEST_WITH_ARG(Iteration, _ss_arena)
{
	arena_t*  arena = _ss_arena;
	floatmap* sm	= floatmap_new(arena, 32);
	char*     keys[20];
	bool      seen[20] = {0};
	u32       count    = 0;

	for (u32 i = 0; i < 20; i++)
	{
		keys[i] = ARENA_PUSH_ARRAY(arena, char, 8);
		keys[i][0] = 'i';
		keys[i][1] = 'a' + i;
		keys[i][2] = 0;
		floatmap_put(sm, keys[i], i);
	}

	for (u32 i = 0; i < 20; i += 4)
		floatmap_delete(sm, keys[i]);

	SWISSMAP_FOREACH(sm, it)
	{
		u32 i = (u32)sm->values[it];

		ASSERT_EQ(sm->keys[it] == keys[i], true);
		ASSERT_EQ(seen[i], false);
		seen[i] = true;
		count++;
	}

	ASSERT_EQ(count, sm->size);

	for (u32 i = 0; i < 20; i++)
		ASSERT_EQ(seen[i], i % 4 != 0);

	count = 0;

	floatmap* empty = floatmap_new(arena, 16);

	SWISSMAP_FOREACH(empty, it)
		count++;

	ASSERT_EQ(count, 0);
}

TEST_WITH_ARG(CtrlTailMirrorsHead, _ss_arena)
{
	arena_t*  arena = _ss_arena;
	floatmap* sm	= floatmap_new(arena, 32);
	char*     keys[24];

	ASSERT_EQ(sm->capacity, 32);

	for (u32 i = 0; i < 24; i++)
	{
		keys[i] = ARENA_PUSH_ARRAY(arena, char, 8);
		keys[i][0] = 'k';
		keys[i][1] = 'a' + i;
		keys[i][2] = 0;
		floatmap_put(sm, keys[i], i);
	}

	for (u32 i = 0; i < 24; i += 2)
		floatmap_delete(sm, keys[i]);

	for (u32 i = 0; i < SWISSMAP_GROUP_SIZE; i++)
		ASSERT_EQ(sm->ctrl[sm->capacity + i], sm->ctrl[i]);

	for (u32 i = 1; i < 24; i += 2)
	{
		ASSERT_SUCCESS(floatmap_get(sm, keys[i]));
		ASSERT_EQ(*floatmap_get(sm, keys[i]), (f32)i);
	}
}

TEST_WITH_ARG(MissStopsAtEmptySlot, _ss_arena)
{
	arena_t*  arena = _ss_arena;
	floatmap* sm	= floatmap_new(arena, 64);
	char*     keys[32];

	for (u32 i = 0; i < 32; i++)
	{
		keys[i] = ARENA_PUSH_ARRAY(arena, char, 8);
		keys[i][0] = 'm';
		keys[i][1] = 'a' + i;
		keys[i][2] = 0;
	}

	for (u32 i = 0; i < 16; i++)
		floatmap_put(sm, keys[i], i);

	for (u32 i = 0; i < 16; i += 3)
		floatmap_delete(sm, keys[i]);

	for (u32 i = 0; i < 16; i++)
	{
		if (i % 3 == 0)
			ASSERT_FAILURE(floatmap_get(sm, keys[i]));
		else
		{
			ASSERT_SUCCESS(floatmap_get(sm, keys[i]));
			ASSERT_EQ(*floatmap_get(sm, keys[i]), (f32)i);
		}
	}

	for (u32 i = 16; i < 32; i++)
	{
		ASSERT_FAILURE(floatmap_get(sm, keys[i]));
		floatmap_delete(sm, keys[i]);
	}
}

TEST_WITH_ARG(PutAfterDeleteKeepsKeysUnique, _ss_arena)
{
	arena_t*  arena = _ss_arena;
	floatmap* sm	= floatmap_new(arena, 64);
	char*     keys[64];

	for (u32 i = 0; i < 64; i++)
	{
		keys[i] = ARENA_PUSH_ARRAY(arena, char, 8);
		keys[i][0] = 'u';
		keys[i][1] = '0' + i;
		keys[i][2] = 0;
		floatmap_put(sm, keys[i], i);
	}

	ASSERT_EQ(sm->size, 64);

	for (u32 i = 0; i < 64; i += 2)
		floatmap_delete(sm, keys[i]);

	ASSERT_EQ(sm->size, 32);

	for (u32 i = 1; i < 64; i += 2)
		floatmap_put(sm, keys[i], i + 100);

	ASSERT_EQ(sm->size, 32);

	for (u32 i = 1; i < 64; i += 2)
		ASSERT_EQ(*floatmap_get(sm, keys[i]), (f32)(i + 100));

	for (u32 i = 1; i < 64; i += 2)
		floatmap_delete(sm, keys[i]);

	for (u32 i = 1; i < 64; i += 2)
		ASSERT_FAILURE(floatmap_get(sm, keys[i]));

	ASSERT_EQ(sm->size, 0);

	floatmap_delete(sm, keys[1]);

	ASSERT_EQ(sm->size, 0);
}

TEST_WITH_ARG(FullTableRejectsNewKeys, _ss_arena)
{
	arena_t*  arena = _ss_arena;
	floatmap* sm	= floatmap_new(arena, 16);
	char*     keys[17];

	for (u32 i = 0; i < 17; i++)
	{
		keys[i] = ARENA_PUSH_ARRAY(arena, char, 8);
		keys[i][0] = 'f';
		keys[i][1] = 'a' + i;
		keys[i][2] = 0;
	}

	for (u32 i = 0; i < 16; i++)
		ASSERT_SUCCESS(floatmap_put(sm, keys[i], i));

	ASSERT_EQ(sm->size, 16);
	ASSERT_FAILURE(floatmap_put(sm, keys[16], 16));
	ASSERT_SUCCESS(floatmap_put(sm, keys[3], 33));
	ASSERT_EQ(*floatmap_get(sm, keys[3]), 33.0f);
	ASSERT_EQ(sm->size, 16);

	floatmap_delete(sm, keys[5]);

	ASSERT_SUCCESS(floatmap_put(sm, keys[16], 16));
	ASSERT_EQ(sm->size, 16);
}

SETUP_SUITE()
{
	swissmap   = floatmap_new(_ss_arena, 1);

	TEST_INPUT_PTR(DynamicStringKey, _ss_arena);
	TEST_INPUT_PTR(ConstStringKey, _ss_arena);
	TEST_INPUT_PTR(Iteration, _ss_arena);
	TEST_INPUT_PTR(CtrlTailMirrorsHead, _ss_arena);
	TEST_INPUT_PTR(MissStopsAtEmptySlot, _ss_arena);
	TEST_INPUT_PTR(PutAfterDeleteKeepsKeysUnique, _ss_arena);
	TEST_INPUT_PTR(FullTableRejectsNewKeys, _ss_arena);
	ASSERT_SUCCESS(swissmap);
}

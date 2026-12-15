#ifndef SWISSMAP_H
#define SWISSMAP_H

#include "arena.h"
#include "c_types.h"

#include <stdbool.h>

// Note: Vectorization based on architecture.
#if defined(__SSE2__)
#include <emmintrin.h>
#elif defined(__aarch64__)
#include <arm_neon.h>
#endif

/* Name: SWISS_EMPTY, SWISS_DELETED
 * Description: Control bits to check weather a slot in the map is empty or deleted.
 * Delation is not handled yet.
 * */
#define SWISS_EMPTY	0x80
#define SWISS_DELETED	0xFE

/* Name: SWISS_H2_MASK
 * Description: The seven first bits of a hash. They are used to efficiently prob.
 * */
#define SWISS_H2_MASK	0x7F

/* Name: SWISSMAP_GROUP_SIZE
 * Description: Size of a control bytes group.
 * */
#define SWISSMAP_GROUP_SIZE	16

/* Name: SWISSMAP_DECLARE
 * Description: The structure for the swissmap with the name, the key and value types decided by the user.
 * - ctrl	: control bytes array, capacity + SWISSMAP_GROUP_SIZE bytes long: the last
 *		  SWISSMAP_GROUP_SIZE bytes mirror the first ones so that a group load
 *		  starting near the end of the array never reads out of bounds
 * - keys	: keys array. Keys are stored as given (a pointer for K_t = const char*), not
 *		  copied: the caller must keep them alive as long as the map, e.g. by
 *		  copying them into an arena first
 * - values	: values array
 * - capacity	: user defined maximal capacity for each array
 * - size	: current number of elements in the map
 * */
#define SWISSMAP_DECLARE(name, K_t, V_t)	\
typedef struct name	name;			\
struct name					\
{						\
	u8*	ctrl;				\
	K_t*	keys;				\
	V_t*	values;				\
	u64	capacity;			\
	u64	size;				\
};

/* Name: swiss_h1
 * Description: first part of the hash (last bits).
 * h2 is popped and h1 is masked with the biggest index possible.
 * */
u64	swiss_h1(u64 hash, u64 cap);

/* Name: swiss_h2
 * Description: second part of the hash (first bits).
 * The hash is masked with SWISS_H2_MASK.
 * */
u8	swiss_h2(u64 hash);

/* Name: swiss_init_ctrl
 * Description: memset ctrl array (tail included) with SWISS_EMPTY.
 * */
void	swiss_init_ctrl(u8* ctrl, u64 cap);

/* Name: swiss_set_ctrl
 * Description: sets ctrl[idx] and, if idx lies in the first group, its mirror in the tail.
 * */
void	swiss_set_ctrl(u8* ctrl, u64 cap, u64 idx, u8 val);

/* Name: swiss_next
 * Description: index of the first occupied slot at or after idx, or cap if there is none.
 * */
u64	swiss_next(const u8* ctrl, u64 cap, u64 idx);

/* Name: SWISSMAP_FOREACH
 * Description: iterates over the occupied slots of a map in slot order (not insertion order).
 * idx is the name of the u64 slot index declared by the macro: map->keys[idx] and
 * map->values[idx] are the entry. map is evaluated several times and must not be
 * modified during the iteration.
 * */
#define SWISSMAP_FOREACH(map, idx)					\
	for (u64 idx = swiss_next((map)->ctrl, (map)->capacity, 0);	\
	     idx < (map)->capacity;					\
	     idx = swiss_next((map)->ctrl, (map)->capacity, idx + 1))

/* Name: swiss_match_h2
 * Description: h2 is matched with 16 control bytes (SWISSMAP_GROUP_SIZE) of the ctrl array starting at offset.
 * The nth index of the matching byte is returned under the form of a mask
 * with the nth bit set matching the nth index.
 * If SSE2 is available, this can be done for 16 bytes in 3 instructions.
 * */
u16	swiss_match_h2(const u8* ctrl, u8 h2, u64 offset);

/* Name: swiss_djb2_hash
 * Description: default hash when K_t is const char*.
 * */
u64	swiss_djb2_hash(const char* str);

/* Name: swiss_strcmp_wrapper
 * Description: default key comparison function when K_t is const char*.
 * */
s32	swiss_strcmp_wrapper(const char* s1, const char* s2);

/* Name: SWISSMAP_DEFINE_NEW
 * Description: macro that defines the new function for a user defined swissmap.
 * Note: You need to #include <arena.h> to use this macro.
 * */
#define SWISSMAP_DEFINE_NEW(name, K_t, V_t)			\
name*								\
name##_new(arena_t* arena, u64 capacity)			\
{								\
	name*	map	= ARENA_PUSH_STRUCT(arena, name);	\
	u64	new_cap	= 16;					\
								\
	while (new_cap < capacity)				\
		new_cap <<= 1;					\
	map->ctrl	= ARENA_PUSH_ARRAY(arena, u8, new_cap + SWISSMAP_GROUP_SIZE);\
	map->keys	= ARENA_PUSH_ARRAY(arena, K_t, new_cap);\
	map->values	= ARENA_PUSH_ARRAY(arena, V_t, new_cap);\
	map->capacity	= new_cap;				\
	map->size	= 0;					\
								\
	swiss_init_ctrl(map->ctrl, new_cap);			\
								\
	return map;						\
}

/* Name: SWISSMAP_DEFINE_GET
 * Description: macro that defines the get function for a user defined swissmap.
 * Requires a hash function and a comparison function.
 * Checks each group starting by the one defined by h1 for a matching h2.
 * If match, returns a pointer to the value else returns a null pointer.
 * The probing stops at the first group that has an EMPTY slot: an entry is only ever
 * inserted past a group that has no EMPTY slot, and slots never become EMPTY again.
 * */
#define SWISSMAP_DEFINE_GET(name, K_t, V_t, hash_fn, eq_fn)	\
V_t*								\
name##_get(name* map, K_t key)					\
{								\
	u64	hash	= hash_fn(key);				\
	u8	h2	= swiss_h2(hash);			\
	u64	mask	= map->capacity - 1;			\
	u64	group	= swiss_h1(hash, map->capacity);	\
	u64	start	= group;				\
								\
	do							\
	{							\
		u16	m = swiss_match_h2(map->ctrl, h2, group & mask);\
								\
		while (m)					\
		{						\
			s32	i	= __builtin_ctz(m);	\
			u64	idx	= (group + i) & mask;	\
								\
			if (eq_fn(map->keys[idx], key))		\
				return &map->values[idx];	\
								\
			m &= m - 1;				\
		}						\
								\
		if (swiss_match_h2(map->ctrl, SWISS_EMPTY, group & mask))\
			return 0;				\
								\
		group = (group + SWISSMAP_GROUP_SIZE) & mask;	\
	}							\
	while (group != start);					\
								\
	return 0;						\
}

/* Name: SWISSMAP_DEFINE_PUT
 * Description: macro that defines the put function for a user defined swissmap.
 * Requires a hash function and a comparison function.
 * Checks each group starting by the one defined by h1 for a matching h2 until a group
 * has an EMPTY slot (the key cannot be further). If match, updates the value.
 * Else the entry goes in the first EMPTY or DELETED slot met on the way.
 * Returns true if the entry was added or updated, false if the table is full and the
 * key is new (nothing is done in that case).
 * */
#define SWISSMAP_DEFINE_PUT(name, K_t, V_t, hash_fn, eq_fn)	\
bool								\
name##_put(name* map, K_t key, V_t value)			\
{								\
	u64	hash	= hash_fn(key);				\
	u8	h2	= swiss_h2(hash);			\
	u64	mask	= map->capacity - 1;			\
	u64	group	= swiss_h1(hash, map->capacity);	\
	u64	start	= group;				\
	u64	slot	= map->capacity;			\
								\
	do							\
	{							\
		u16	m = swiss_match_h2(map->ctrl, h2, group & mask);\
								\
		while (m)					\
		{						\
			s32	i	= __builtin_ctz(m);	\
			u64	idx	= (group + i) & mask;	\
								\
			if (eq_fn(map->keys[idx], key))		\
			{					\
				map->values[idx] = value;	\
				return true;			\
			}					\
								\
			m &= m - 1;				\
		}						\
								\
		u16	empty = swiss_match_h2(map->ctrl, SWISS_EMPTY, group & mask);\
								\
		if (slot == map->capacity)			\
		{						\
			u16	free = empty | swiss_match_h2(map->ctrl, SWISS_DELETED, group & mask);\
								\
			if (free)				\
				slot = (group + __builtin_ctz(free)) & mask;\
		}						\
								\
		if (empty)					\
			break;					\
								\
		group = (group + SWISSMAP_GROUP_SIZE) & mask;	\
	}							\
	while (group != start);					\
								\
	if (slot == map->capacity)				\
		return false;					\
								\
	swiss_set_ctrl(map->ctrl, map->capacity, slot, h2);	\
	map->keys[slot]		= key;				\
	map->values[slot]	= value;			\
	map->size++;						\
								\
	return true;						\
}

/* Name: SWISSMAP_DEFINE_DELETE
 * Description: macro that defines the delete function for a user defined swissmap.
 * Requires a hash function and a comparison function.
 * If match, sets the entry as SWISS_DELETED and decrements size.
 * The probing stops at the first group that has an EMPTY slot, like get.
 * */
#define SWISSMAP_DEFINE_DELETE(name, K_t, V_t, hash_fn, eq_fn)	\
void								\
name##_delete(name* map, K_t key)				\
{								\
	u64	hash	= hash_fn(key);				\
	u8	h2	= swiss_h2(hash);			\
	u64	mask	= map->capacity - 1;			\
	u64	group	= swiss_h1(hash, map->capacity);	\
	u64	start	= group;				\
								\
	do							\
	{							\
		u16	m = swiss_match_h2(map->ctrl, h2, group & mask);\
								\
		while (m)					\
		{						\
			s32	i	= __builtin_ctz(m);	\
			u64	idx	= (group + i) & mask;	\
								\
			if (eq_fn(map->keys[idx], key))		\
			{					\
				swiss_set_ctrl(map->ctrl, map->capacity, idx, SWISS_DELETED);\
				map->size--;			\
				return;				\
			}					\
								\
			m &= m - 1;				\
		}						\
								\
		if (swiss_match_h2(map->ctrl, SWISS_EMPTY, group & mask))\
			return;					\
								\
		group = (group + SWISSMAP_GROUP_SIZE) & mask;	\
	}							\
	while (group != start);					\
}

/* Name: SWISSMAP_DEFINE_FUNCTIONS
 * Description: Single macro that defines all functions for a user defined swissmap.
 * */
#define SWISSMAP_DEFINE_FUNCTIONS(name, K_t, V_t, hash_fn, eq_fn)\
SWISSMAP_DEFINE_NEW(name, K_t, V_t)			\
SWISSMAP_DEFINE_GET(name, K_t, V_t, hash_fn, eq_fn)	\
SWISSMAP_DEFINE_PUT(name, K_t, V_t, hash_fn, eq_fn)	\
SWISSMAP_DEFINE_DELETE(name, K_t, V_t, hash_fn, eq_fn)

/* Name: SWISSMAP_DEFINE_FUNCTIONS_DEFAULT
 * Description: Single macro that defines all functions for the default swissmap.
 * K_t is const char*, swiss_djb2_hash is the hash and swiss_strcmp_wrapper is the comparison function.
 * */
#define SWISSMAP_DEFINE_FUNCTIONS_DEFAULT(name, V_t)	\
SWISSMAP_DEFINE_FUNCTIONS(name, const char*, V_t, swiss_djb2_hash, swiss_strcmp_wrapper)

/* Name: SWISSMAP_DECLARE_FUNCTIONS
 * Description: Single macro that declares all functions for a user defined swissmap.
 * */
#define SWISSMAP_DECLARE_FUNCTIONS(name, K_t, V_t)	\
name*	name##_new(arena_t* arena, u64 capacity);	\
bool	name##_put(name* map, K_t key, V_t value);	\
V_t*	name##_get(name* map, K_t key);			\
void	name##_delete(name* map, K_t key);

/* Name: SWISSMAP_DECLARE_DEFAULT
 * Description: Single macro that declares the default swissmap and its functions.
 * */
#define SWISSMAP_DECLARE_DEFAULT(name, V_t)		\
SWISSMAP_DECLARE(name, const char*, V_t)		\
SWISSMAP_DECLARE_FUNCTIONS(name, const char*, V_t)

#ifdef TESTER

void	test_swissmap(void);

#endif // TESTER

#ifdef SWISSMAP_IMPL
#include <string.h>

__always_inline u64
swiss_h1(u64 hash, u64 cap)
{
	return (hash >> 7) & (cap - 1);
}

/* Name: swiss_h2
 * Description: second part of the hash (first bits).
 * The hash is masked with SWISS_H2_MASK.
 * */
__always_inline u8
swiss_h2(u64 hash)
{
	return (u8)(hash & SWISS_H2_MASK);
}

/* Name: swiss_init_ctrl
 * Description: memset ctrl array (tail included) with SWISS_EMPTY.
 * */
__always_inline void
swiss_init_ctrl(u8* ctrl, u64 cap)
{
	memset(ctrl, SWISS_EMPTY, cap + SWISSMAP_GROUP_SIZE);
}

/* Name: swiss_set_ctrl
 * Description: sets ctrl[idx] and, if idx lies in the first group, its mirror in the tail.
 * */
__always_inline void
swiss_set_ctrl(u8* ctrl, u64 cap, u64 idx, u8 val)
{
	ctrl[idx] = val;

	if (idx < SWISSMAP_GROUP_SIZE)
		ctrl[cap + idx] = val;
}

/* Name: swiss_next
 * Description: index of the first occupied slot at or after idx, or cap if there is none.
 * */
__always_inline u64
swiss_next(const u8* ctrl, u64 cap, u64 idx)
{
	// Note: SWISS_EMPTY and SWISS_DELETED both have the high bit set, h2 never has.
	while (idx < cap && (ctrl[idx] & SWISS_EMPTY))
		idx++;

	return idx;
}

/* Name: swiss_match_h2
 * Description: h2 is matched with 16 control bytes (SWISSMAP_GROUP_SIZE) of the ctrl array starting at offset.
 * The nth index of the matching byte is returned under the form of a mask
 * with the nth bit set matching the nth index.
 * If SSE2 is available, this can be done for 16 bytes in 3 instructions.
 * */
__always_inline u16
swiss_match_h2(const u8* ctrl, u8 h2, u64 offset)
{
#if defined(__SSE2__)
	__m128i	grp = _mm_loadu_si128((const __m128i*)(ctrl + offset));
	return _mm_movemask_epi8(_mm_cmpeq_epi8(_mm_set1_epi8(h2), grp));
#elif defined(__aarch64__)
	// TODO: Test this on aarch64.
	uint8x16_t	cmp = vceqq_u8(vdupq_n_u8(h2),vld1q_u8(ctrl + offset));

	// Note: Equivalence to _mm_movemask_epi8 from x86.
	// Example input (half scale):
	// 0x89 FF 1D C0 00 10 99 33
	
	// Shift out everything but the sign bits
	// 0x01 01 00 01 00 00 01 00
	uint16x8_t	high_bits = vreinterpretq_u16_u8(vshrq_n_u8(cmp, 7));
	
	// Merge the even lanes together with vsra. The '??' bytes are garbage.
	// vsri could also be used, but it is slightly slower on aarch64.
	// 0x??03 ??02 ??00 ??01
	uint32x4_t	paired16 = vreinterpretq_u32_u16(
				vsraq_n_u16(high_bits, high_bits, 7));
	// Repeat with wider lanes.
	// 0x??????0B ??????04
	uint64x2_t	paired32 = vreinterpretq_u64_u32(
				vsraq_n_u32(paired16, paired16, 14));
	// 0x??????????????4B
	uint8x16_t	paired64 = vreinterpretq_u8_u64(
				vsraq_n_u64(paired32, paired32, 28));
	// Extract the low 8 bits from each lane and join.
	// 0x4B
	return vgetq_lane_u8(paired64, 0) | ((u16)vgetq_lane_u8(paired64, 8) << 8);
#else
	u16	mask = 0;

	for (u32 i = 0; i < SWISSMAP_GROUP_SIZE; i++)
		if (ctrl[offset +i] == h2)
			mask |= (1u << i);

	return mask;
#endif
}

/* Name: swiss_djb2_hash
 * Description: default hash when K_t is const char*.
 * */
__always_inline u64
swiss_djb2_hash(const char* str)
{
	u64	hash = 5381;
	s32	c;

	while ((c = *str++))
		hash = ((hash << 5) + hash) + c;

	return hash;
}

/* Name: swiss_strcmp_wrapper
 * Description: default key comparison function when K_t is const char*.
 * */
__always_inline s32
swiss_strcmp_wrapper(const char* s1, const char* s2)
{
	return s1 && s2 ? strcmp(s1, s2) == 0 : 0;
}

#endif // SWISSMAP_IMPL

#endif // SWISSMAP_H

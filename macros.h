#ifndef MACROS_H
#define MACROS_H

#ifndef __always_inline
#define __always_inline	inline __attribute__((__always_inline__))
#endif
#ifndef __packed
#define	__packed	__attribute__((__packed__))
#endif
#ifndef __aligned
#define __aligned(x)	__attribute__((__aligned__(x)))
#endif
#ifndef __counted_by
#define __counted_by(x)	__attribute__((__counted_by(x)))
#endif
#ifndef __may_alias
#define __may_alias	__attribute__((__may_alias__))
#endif

#define	ALIGN(x, b)		(((x) + (b) - 1)&(~((b) - 1)))
#define ALIGN_DOWN(x, b)	((x)&(~((b) - 1)))
#define MIN(a, b)		((a) < (b) ? (a) : (b))
#define MAX(a, b)		((a) > (b) ? (a) : (b))
#define CLAMP_TOP(a, x)		MIN(a, x)
#define CLAMP_BOT(x, b)		MAX(x, b)
#define ERROR(line, err)	fprintf(stderr, "[line %d] Error %s\n", line, err)
#define ARRAY_COUNT(arr)	(sizeof(arr)/sizeof(*(arr)))

#endif

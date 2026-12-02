/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
/*
 * Miscellaneous system-dependent types.
 */
#ifndef	ASN_SYSTEM_H
#define	ASN_SYSTEM_H

#ifdef	HAVE_CONFIG_H
#include "config.h"
#endif

/* The generated code writes 64-bit constants with INT64_C()/UINT64_C(); a
 * pre-C++11 <stdint.h> defines those only with this macro. */
#if defined(__cplusplus) && !defined(__STDC_CONSTANT_MACROS)
#define __STDC_CONSTANT_MACROS
#endif

/*
 * JER (X.697, JSON Encoding Rules) is opt-in. The runtime sources test
 * ASN_DISABLE_JER_SUPPORT (the convention of the other codecs), so JER is
 * compiled out unless the build defines ASN_ENABLE_JER_SUPPORT. This header
 * is included first by every runtime file, which makes the rule global.
 * If both macros are defined, ASN_DISABLE_JER_SUPPORT wins.
 * The JER slots in the type descriptors exist (zeroed) either way, so the
 * layout does not depend on this switch.
 */
#if !defined(ASN_ENABLE_JER_SUPPORT) && !defined(ASN_DISABLE_JER_SUPPORT)
#define ASN_DISABLE_JER_SUPPORT
#endif

#ifndef _DEFAULT_SOURCE
#define _DEFAULT_SOURCE 1
#endif

#ifndef _BSD_SOURCE
#define _BSD_SOURCE /* for snprintf() on some linux systems  */
#endif

#if defined(__MINGW32__) && !defined(__USE_MINGW_ANSI_STDIO)
/* C99 printf family (%zu, %lld, snprintf) on mingw-w64 with msvcrt or ucrt */
#define __USE_MINGW_ANSI_STDIO 1
#endif

#include <stdio.h>	/* For snprintf(3) */
#include <stdlib.h>	/* For *alloc(3) */
#include <string.h>	/* For memcpy(3) */
#include <sys/types.h>	/* For size_t */
#include <limits.h>	/* For LONG_MAX */
#include <stdarg.h>	/* For va_start */
#include <stddef.h>	/* for offsetof and ptrdiff_t */

#ifdef	_WIN32

#include <malloc.h>
#ifndef __MINGW32__	/* mingw-w64 provides C99 snprintf() itself */
#define	 snprintf	_snprintf
#define	 vsnprintf	_vsnprintf
#endif

/* To avoid linking with ws2_32.lib, here's the definition of ntohl() */
#define sys_ntohl(l)	((((l) << 24)  & 0xff000000)	\
			| (((l) << 8) & 0xff0000)	\
			| (((l) >> 8)  & 0xff00)	\
			| ((l >> 24) & 0xff))

#ifdef _MSC_VER			/* MSVS.Net */
#ifndef __cplusplus
#define inline __inline
#endif
#ifndef	ASSUMESTDTYPES	/* Standard types have been defined elsewhere */
#define	ssize_t		SSIZE_T
#if _MSC_VER < 1600
typedef	char		int8_t;
typedef	short		int16_t;
typedef	int		int32_t;
typedef	unsigned char	uint8_t;
typedef	unsigned short	uint16_t;
typedef	unsigned int	uint32_t;
#else /* _MSC_VER >= 1600 */
#include <stdint.h>
#endif /* _MSC_VER < 1600 */
#endif	/* ASSUMESTDTYPES */
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <float.h>
#define isnan _isnan
#define finite _finite
#define copysign _copysign
#define	ilogb	_logb
#else	/* !_MSC_VER */
#include <stdint.h>
#include <inttypes.h>	/* For PRIdMAX */
#endif	/* _MSC_VER */

#else	/* !_WIN32 */

#if defined(__vxworks)
#include <types/vxTypes.h>
#else	/* !defined(__vxworks) */

#include <inttypes.h>	/* C99 specifies this file */
#include <netinet/in.h> /* for ntohl() */
#define	sys_ntohl(foo)	ntohl(foo)
#endif	/* defined(__vxworks) */

#endif	/* _WIN32 */

#if	__GNUC__ >= 3 || defined(__clang__)
#define CC_ATTRIBUTE(attr)    __attribute__((attr))
#else
#define CC_ATTRIBUTE(attr)
#endif
#ifdef	__MINGW_PRINTF_FORMAT	/* mingw-w64: ms_printf or gnu_printf */
#define CC_PRINTFLIKE(fmt, var)     CC_ATTRIBUTE(format(__MINGW_PRINTF_FORMAT, fmt, var))
#else
#define CC_PRINTFLIKE(fmt, var)     CC_ATTRIBUTE(format(printf, fmt, var))
#endif
#define	CC_NOTUSED                  CC_ATTRIBUTE(unused)
#ifndef CC_ATTR_NO_SANITIZE
#define CC_ATTR_NO_SANITIZE(what)   CC_ATTRIBUTE(no_sanitize(what))
#endif

/* Figure out if thread safety is requested */
#if !defined(ASN_THREAD_SAFE) && (defined(THREAD_SAFE) || defined(_REENTRANT))
#define	ASN_THREAD_SAFE
#endif	/* Thread safety */

#ifndef	offsetof	/* If not defined by <stddef.h> */
#define	offsetof(s, m)	((ptrdiff_t)&(((s *)0)->m) - (ptrdiff_t)((s *)0))
#endif	/* offsetof */

#ifndef	MIN		/* Suitable for comparing primitive types (integers) */
#if defined(__GNUC__)
#define	MIN(a,b)	({ __typeof a _a = a; __typeof b _b = b;	\
	((_a)<(_b)?(_a):(_b)); })
#else	/* !__GNUC__ */
#define	MIN(a,b)	((a)<(b)?(a):(b))	/* Unsafe variant */
#endif /* __GNUC__ */
#endif	/* MIN */

#if __STDC_VERSION__ >= 199901L
#ifndef SIZE_MAX
#define SIZE_MAX   ((~((size_t)0)) >> 1)
#endif

#ifndef RSIZE_MAX   /* C11, Annex K */
#define RSIZE_MAX   (SIZE_MAX >> 1)
#endif
#ifndef RSSIZE_MAX   /* Halve signed size even further than unsigned */
#define RSSIZE_MAX   ((ssize_t)(RSIZE_MAX >> 1))
#endif
#else   /* Old compiler */
#undef  SIZE_MAX
#undef  RSIZE_MAX
#undef  RSSIZE_MAX
#define SIZE_MAX   ((~((size_t)0)) >> 1)
#define RSIZE_MAX   (SIZE_MAX >> 1)
#define RSSIZE_MAX   ((ssize_t)(RSIZE_MAX >> 1))
#endif

#if __STDC_VERSION__ >= 199901L
#define ASN_PRI_SIZE "zu"
#define ASN_PRI_SSIZE "zd"
#define ASN_PRIuMAX PRIuMAX
#define ASN_PRIdMAX PRIdMAX
#else
#if defined(_WIN64)	/* LLP64: long is 32 bits */
#define ASN_PRI_SIZE "llu"
#define ASN_PRI_SSIZE "lld"
#else
#define ASN_PRI_SIZE "lu"
#define ASN_PRI_SSIZE "ld"
#endif
#if LLONG_MAX > LONG_MAX
#define ASN_PRIuMAX "llu"
#define ASN_PRIdMAX "lld"
#else
#define ASN_PRIuMAX "lu"
#define ASN_PRIdMAX "ld"
#endif
#endif

/*
 * Canonical native ASN.1 INTEGER representation: exactly 64 bits on every
 * platform (LP64: identical to long/unsigned long; LLP64/ILP32: wider than
 * long). <stdint.h>/<inttypes.h> are included on every branch above.
 */
#ifndef PRId64	/* pre-C99 MSVC has no <inttypes.h> */
#define PRId64 "I64d"
#define PRIu64 "I64u"
#endif
#ifndef INT64_MIN
#define INT64_MIN  (-9223372036854775807LL - 1)
#define INT64_MAX  9223372036854775807LL
#define UINT64_MAX 18446744073709551615ULL
#endif
#ifndef INT64_C	/* pre-C99 MSVC */
#ifdef _MSC_VER
#define INT64_C(c)  c ## i64
#define UINT64_C(c) c ## ui64
#else
#define INT64_C(c)  c ## LL
#define UINT64_C(c) c ## ULL
#endif
#endif
typedef int64_t  asn_int_t;
typedef uint64_t asn_uint_t;
#define ASN_PRId_INT PRId64
#define ASN_PRIu_INT PRIu64
#define ASN_INT_MIN  INT64_MIN
#define ASN_INT_MAX  INT64_MAX
#define ASN_UINT_MAX UINT64_MAX

#endif	/* ASN_SYSTEM_H */

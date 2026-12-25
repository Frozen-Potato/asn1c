/*
 * Copyright (c) 2003-2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
/*
 * Declarations internally useful for the ASN.1 support code.
 */
#ifndef	ASN_INTERNAL_H
#define	ASN_INTERNAL_H
#define __EXTENSIONS__          /* for Sun */

#include "asn_application.h"	/* Application-visible API */

#ifndef	__NO_ASSERT_H__		/* Include assert.h only for internal use. */
#include <assert.h>		/* for assert() macro */
#endif

#ifdef	__cplusplus
extern "C" {
#endif

/* Environment version might be used to avoid running with the old library */
#define	ASN1C_ENVIRONMENT_VERSION	923	/* Compile-time version */
int get_asn1c_environment_version(void);	/* Run-time version */

#define	CALLOC(nmemb, size)	calloc(nmemb, size)
#define	MALLOC(size)		malloc(size)
#define	REALLOC(oldptr, size)	realloc(oldptr, size)
#define	FREEMEM(ptr)		free(ptr)

/* Puts a 0 after the first len elements of buf, which has room for it. */
#define	ASN__NUL_TERMINATE(buf, len)	(*((buf) + (len)) = 0)

/*
 * Memory of a value. It belongs to the value from the moment it is allocated:
 * the owner of the value frees it (ASN_STRUCT_FREE), also when the function
 * that allocated it fails later on.
 */
/* A zeroed structure of size octets in *sptr. Returns *sptr, NULL if out of
 * memory. What *sptr pointed to is not freed. */
void *asn__struct_new(void **sptr, size_t size);
/* Room for size octets in *buf, keeping the contents. 0, or -1 if out of
 * memory: *buf is as it was. */
int asn__buf_resize(uint8_t **buf, size_t size);
/* Frees *buf, then a new one of size octets, not set. 0, or -1 if out of
 * memory: *buf is NULL. */
int asn__buf_renew(uint8_t **buf, size_t size);
/* Replaces *buf by a copy of size octets and a 0 after them. 0, or -1 if out
 * of memory: *buf is as it was. */
int asn__buf_assign(uint8_t **buf, const void *from, size_t size);

#define	asn_debug_indent	0
#define ASN_DEBUG_INDENT_ADD(i) do{}while(0)

#ifdef  EMIT_ASN_DEBUG
#warning "Use ASN_EMIT_DEBUG instead of EMIT_ASN_DEBUG"
#define ASN_EMIT_DEBUG  EMIT_ASN_DEBUG
#endif

/*
 * A macro for debugging the ASN.1 internals.
 * You may enable or override it.
 */
#ifndef	ASN_DEBUG	/* If debugging code is not defined elsewhere... */
#if	ASN_EMIT_DEBUG == 1	/* And it was asked to emit this code... */
#if !defined(BELL_LABS) /* Bell Labs */
  //#if __STDC_VERSION__ >= 199901L
#ifdef	ASN_THREAD_SAFE
/* Thread safety requires sacrifice in output indentation:
 * Retain empty definition of ASN_DEBUG_INDENT_ADD. */
#else	/* !ASN_THREAD_SAFE */
#undef  ASN_DEBUG_INDENT_ADD
#undef  asn_debug_indent
extern int asn_debug_indent;	/* defined once in asn_internal.c */
#define ASN_DEBUG_INDENT_VARIABLE 1
#define ASN_DEBUG_INDENT_ADD(i) do { asn_debug_indent += i; } while(0)
#endif	/* ASN_THREAD_SAFE */
#if defined(BELL_LABS) /* Bell Labs version */
extern int logAsn1c(const char *filename, int linenumber, const char *format, ...);  
#define	ASN_DEBUG(fmt, args...)	do {		        \
    (void) logAsn1c(__FILE__, __LINE__, fmt, ##args);	\
  } while(0)
#else  
#define	ASN_DEBUG(fmt, args...)	do {			\
		int adi = asn_debug_indent;		\
		while(adi--) fprintf(stderr, " ");	\
		fprintf(stderr, fmt, ##args);		\
		fprintf(stderr, " (%s:%d)\n",		\
			__FILE__, __LINE__);		\
	} while(0)
#endif /* BELL_LABS */  
#else	/* !C99 */
void CC_PRINTFLIKE(1, 2) ASN_DEBUG_f(const char *fmt, ...);
#define	ASN_DEBUG	ASN_DEBUG_f
#endif	/* C99 */
#else	/* ASN_EMIT_DEBUG != 1 */
#if __STDC_VERSION__ >= 199901L
#define ASN_DEBUG(...) do{}while(0)
#else   /* not C99 */
static void CC_PRINTFLIKE(1, 2) ASN_DEBUG(const char *fmt, ...) { (void)fmt; }
#endif  /* C99 or better */
#endif	/* ASN_EMIT_DEBUG */
#endif	/* ASN_DEBUG */

/*
 * Print to a callback.
 * The callback is expected to return negative values on error.
 * 0 and positive values are treated as success.
 * RETURN VALUES:
 *  -1: Failed to format or invoke the callback.
 *  >0: Size of the data that got delivered to the callback.
 */
ssize_t CC_PRINTFLIKE(3, 4)
asn__format_to_callback(
    int (*callback)(const void *, size_t, void *key), void *key,
    const char *fmt, ...);

/*
 * Invoke the application-supplied callback and fail, if something is wrong.
 */
#define ASN__E_cbc(buf, size) (cb((buf), (size), app_key) < 0)
#define ASN__E_CALLBACK(size, foo) \
    do {                           \
        if(foo) goto cb_failed;    \
        er.encoded += (size);      \
    } while(0)
#define ASN__CALLBACK(buf, size) ASN__E_CALLBACK(size, ASN__E_cbc(buf, size))
#define ASN__CALLBACK2(buf1, size1, buf2, size2) \
    ASN__E_CALLBACK((size1) + (size2),           \
                    ASN__E_cbc(buf1, size1) || ASN__E_cbc(buf2, size2))
#define ASN__CALLBACK3(buf1, size1, buf2, size2, buf3, size3)          \
    ASN__E_CALLBACK((size1) + (size2) + (size3),                       \
                    ASN__E_cbc(buf1, size1) || ASN__E_cbc(buf2, size2) \
                        || ASN__E_cbc(buf3, size3))

#define ASN__TEXT_INDENT(nl, level)                                          \
    do {                                                                     \
        int tmp_level = (level);                                             \
        int tmp_nl = ((nl) != 0);                                            \
        int tmp_i;                                                           \
        if(tmp_nl) ASN__CALLBACK("\n", 1);                                   \
        if(tmp_level < 0) tmp_level = 0;                                     \
        for(tmp_i = 0; tmp_i < tmp_level; tmp_i++) ASN__CALLBACK("    ", 4); \
    } while(0)

#define	_i_INDENT(nl)	do {                        \
        int tmp_i;                                  \
        if((nl) && cb("\n", 1, app_key) < 0)        \
            return -1;                              \
        for(tmp_i = 0; tmp_i < ilevel; tmp_i++)     \
            if(cb("    ", 4, app_key) < 0)          \
                return -1;                          \
    } while(0)

/*
 * Check stack against overflow, if limit is set.
 */
/*
 * AddressSanitizer with detect_stack_use_after_return=1 (the default since
 * GCC 13 and Clang 15) moves stack locals to a heap-allocated "fake stack",
 * so the distance between two locals no longer measures the stack in use.
 * ASN__REAL_STACK_ADDR() maps such an address back to the real stack frame
 * that owns it; without AddressSanitizer it returns the address unchanged.
 */
#if defined(__SANITIZE_ADDRESS__)
#define ASN__ASAN_ENABLED 1
#elif defined(__has_feature)
#if __has_feature(address_sanitizer)
#define ASN__ASAN_ENABLED 1
#endif
#endif
#ifdef ASN__ASAN_ENABLED
#if defined(__has_include)
#if __has_include(<sanitizer/asan_interface.h>)
#include <sanitizer/asan_interface.h>
#define ASN__HAVE_ASAN_INTERFACE_H 1
#endif
#endif
#ifndef ASN__HAVE_ASAN_INTERFACE_H
void *__asan_get_current_fake_stack(void);
void *__asan_addr_is_in_fake_stack(void *fake_stack, void *addr, void **beg,
                                   void **end);
#endif
static const void *CC_NOTUSED
ASN__REAL_STACK_ADDR(const void *addr) {
	void *fake_stack = __asan_get_current_fake_stack();
	if(fake_stack) {
		void *real = __asan_addr_is_in_fake_stack(
			fake_stack, (void *)(uintptr_t)addr, NULL, NULL);
		if(real) return real;
	}
	return addr;
}
#else
#define ASN__REAL_STACK_ADDR(addr) ((const void *)(addr))
#endif

/*
 * Unoptimised (-O0) code built with AddressSanitizer and UndefinedBehavior-
 * Sanitizer has very large frames (the BER decoders of SEQUENCE and
 * OCTET_STRING take 11 and 16 KB each on aarch64 clang), so a three-level
 * decode already exceeds 30000 bytes. Scale the default limit then.
 */
#ifdef ASN__ASAN_ENABLED
#define	ASN__DEFAULT_STACK_MAX	(30000 * 8)
#else
#define	ASN__DEFAULT_STACK_MAX	(30000)
#endif
/*
 * A list may have elements that take no bit (PER) or no octet (OER) of a
 * message: NULL, a constant, a SEQUENCE of such. A short message can name
 * any number of them, and nested lists multiply. This implementation limits
 * the memory they take, in all the lists of one decoded message together:
 * ASN_DECODE_ZERO_MEMORY_BASE bytes, and ASN_DECODE_ZERO_MEMORY_PER_OCTET
 * bytes for each octet of the message read so far. The memory is estimated
 * from the type of the element, in units of 32 bytes. A message over the
 * limit is refused (RC_FAIL; PER diagnostics: ASN_DDR_LENGTH).
 * Define the macros when compiling to change the limit.
 */
#ifndef	ASN_DECODE_ZERO_MEMORY_BASE
#define	ASN_DECODE_ZERO_MEMORY_BASE	(4 * 1024 * 1024)
#endif
#ifndef	ASN_DECODE_ZERO_MEMORY_PER_OCTET
#define	ASN_DECODE_ZERO_MEMORY_PER_OCTET	1024
#endif
#define	ASN__ZERO_UNIT	32

static int CC_NOTUSED
ASN__STACK_OVERFLOW_CHECK(const asn_codec_ctx_t *ctx) {
	if(ctx && ctx->max_stack_size) {

		/* ctx MUST be allocated on the stack */
		ptrdiff_t usedstack = ((const char *)ASN__REAL_STACK_ADDR(ctx)
				       - (const char *)ASN__REAL_STACK_ADDR(&ctx));
		if(usedstack > 0) usedstack = -usedstack; /* grows up! */

		/* double negative required to avoid int wrap-around */
		if(usedstack < -(ptrdiff_t)ctx->max_stack_size) {
			ASN_DEBUG("Stack limit %ld reached",
				(long)ctx->max_stack_size);
			return -1;
		}
	}
	return 0;
}

#ifdef	__cplusplus
}
#endif

#endif	/* ASN_INTERNAL_H */

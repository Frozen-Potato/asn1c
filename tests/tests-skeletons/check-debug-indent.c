/*
 * KNOWN-ISSUES row 98: with -DASN_EMIT_DEBUG=1 the variable asn_debug_indent
 * must be declared extern in asn_internal.h and defined once (asn_internal.c),
 * not tentatively defined in every translation unit (link error with
 * -fno-common). This program and debug-indent-aux.c both include the header;
 * asn_internal.c is compiled in with the same flags.
 */
#include <stdio.h>
#include <assert.h>

#include <asn_internal.h>

int debug_indent_aux(void);

int
main(void) {
	int base;

#if ASN_EMIT_DEBUG == 1 && !defined(ASN_THREAD_SAFE)
	base = asn_debug_indent;
	ASN_DEBUG_INDENT_ADD(2);
	assert(asn_debug_indent == base + 2);
	assert(debug_indent_aux() == base + 2);	/* the same variable */
	ASN_DEBUG_INDENT_ADD(-2);
	assert(asn_debug_indent == base);
#else
	base = 0;
	(void)base;
#endif
	printf("PASS: asn_debug_indent defined once\n");
	return 0;
}

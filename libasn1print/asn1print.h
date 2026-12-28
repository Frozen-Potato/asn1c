#ifndef	ASN1PRINT_H
#define	ASN1PRINT_H

#include <asn1_buffer.h>

enum asn1print_flags {
	APF_NOFLAGS,
	APF_NOINDENT		= 0x01,	/* Disable indentation */
	APF_LINE_COMMENTS	= 0x02, /* Include line comments */
	APF_PRINT_XML_DTD	= 0x04,	/* Generate XML DTD */
	APF_PRINT_CONSTRAINTS	= 0x08,	/* Explain constraints */
	APF_PRINT_CLASS_MATRIX	= 0x10,	/* Dump class matrix */
	/* 0x20 is APF_DIAGNOSTIC (asn1print.c) */
	APF_EXPANDED		= 0x40,	/* The values, not a subtype's name */
};

/*
 * Print the contents of the parsed ASN.1 syntax tree.
 */
int asn1print(asn1p_t *asn, enum asn1print_flags flags);

const char *asn1p_constraint_string(const asn1p_constraint_t *ct);
void asn1print_constraint_append(abuf *buf, const asn1p_constraint_t *ct);
void asn1print_type_append(abuf *buf, asn1p_expr_t *expr);

/*
 * Print the object set (a set of the module made of the notation written in a
 * table constraint) with that notation, "{ ... }", and not with the text the
 * fixer has made of it.  NULL takes it back.
 */
void asn1print_set_notation(const asn1p_expr_t *set, const char *notation);

#endif	/* ASN1PRINT_H */

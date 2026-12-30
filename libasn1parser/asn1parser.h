/*
 * This is a parser of the ASN.1 grammar.
 */
#ifndef	ASN1PARSER_H
#define	ASN1PARSER_H

#ifdef	HAVE_CONFIG_H
#include "config.h"
#endif	/* HAVE_CONFIG_H */

#include "asn1_ref.h"
#include "asn1_buffer.h"
#include "asn1_namespace.h"

#include "asn1p_integer.h"
#include "asn1p_list.h"
#include "asn1p_oid.h"		/* Object identifiers (OIDs) */
#include "asn1p_module.h"	/* ASN.1 definition module */
#include "asn1p_value.h"	/* Value definition */
#include "asn1p_param.h"	/* Parameterization */
#include "asn1p_constr.h"	/* Type Constraints */
#include "asn1p_xports.h"	/* IMports/EXports */
#include "asn1p_class.h"	/* CLASS-related stuff */
#include "asn1p_expr.h"		/* A single ASN.1 expression */

/*
 * Parser flags.
 */
enum asn1p_flags {
    A1P_NOFLAGS,
    /*
     * Enable verbose debugging output from lexer and parser.
     */
    A1P_DEBUG_LEXER = 0x01,
    A1P_DEBUG_PARSER = 0x02,
    /*
     * Unlock internal helper value types.
     */
    A1P_EXTENDED_VALUES = 0x04,
    /*
     * The text is of a module whose tag default is IMPLICIT or AUTOMATIC
     * (the module header made around it does not say).
     */
    A1P_IMPLICIT_TAGS = 0x08,
    /*
     * A trial parse: a text which does not parse prints nothing, the
     * caller says what is wrong, if anything is.
     */
    A1P_QUIET = 0x10
};

/* A1P_IMPLICIT_TAGS as the module of a text needs it */
#define	A1P_TAGS_OF(mod)						\
	(((mod)->module_flags & (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS)) \
		? A1P_IMPLICIT_TAGS : A1P_NOFLAGS)

/*
 * Perform low-level parsing of ASN.1 module[s]
 * and return a list of module trees.
 */
asn1p_t	*asn1p_parse_file(const char *filename,
	enum asn1p_flags);
asn1p_t	*asn1p_parse_buffer(const char *buffer, int size /* = -1 */,
	const char *debug_filename, int initial_lineno,
	enum asn1p_flags);

extern const char *asn1p_parse_debug_filename;

/*
 * INSTANCE OF is read as its associated SEQUENCE (X.681 C.7), with a simple
 * table constraint moved to the two components (X.682 A.2). Set for the code
 * generator only: the printers keep the notation as written.
 */
extern int asn1p_expand_instance_of;

/*
 * Make the INSTANCE OF type (expr) its associated SEQUENCE.
 * Returns 1, leaving it as it is, if it has a general constraint other than
 * a simple table constraint (X.682 A.2), 0 if done, -1 if out of memory.
 */
int asn1p_instance_of_expand(asn1p_expr_t *expr);

int asn1p_lex_destroy();

#endif	/* ASN1PARSER_H */

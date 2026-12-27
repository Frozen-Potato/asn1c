#ifndef	ASN1_COMPILER_H
#define	ASN1_COMPILER_H

#include <asn1parser.h>

enum asn1c_flags {
	A1C_NOFLAGS,
	/*
	 * Debug the compiler.
	 */
	A1C_DEBUG		= 0x0001,
	/*
	 * Do not split the target output in several files, just print it.
	 * (Note: the output is not likely to be compilable in this case).
	 */
	A1C_PRINT_COMPILED	= 0x0002,
	/*
	 * Generate only the tables for ASN.1 types,
	 * do not emit ASN.1 parsing support code.
	 */
	A1C_OMIT_SUPPORT_CODE	= 0x0004,
	/*
	 * Use wide types by default (INTEGER_t etc) instead of native/long.
	 */
	A1C_USE_WIDE_TYPES	= 0x0008,
	/*
	 * Do not use C99 extensions.
	 */
	A1C_NO_C99		= 0x0010,
	/*
	 * Enable use of unnamed unions (non-portable feature).
	 */
	A1C_UNNAMED_UNIONS	= 0x0020,
	/*
	 * Don't make the asn1_DEF_'s of structure members "static".
	 */
	A1C_ALL_DEFS_GLOBAL	= 0x0040,
	/*
	 * Do not generate constraint checking code.
	 */
	A1C_NO_CONSTRAINTS	= 0x0080,
	/*
	 * Generate type_id_PR_member things identifiers of id_PR_member.
	 */
	A1C_COMPOUND_NAMES	= 0x0100,
	/*
	 * Do not generate courtesy #includes for external dependencies.
	 */
	A1C_NO_INCLUDE_DEPS	= 0x0200,
	/*
	 * Compile members of CHOICE as indirect pointers.
	 */
	A1C_INDIRECT_CHOICE	= 0x0400,
	/*
	 * -flink-skeletons
	 * Symlink support files rather than copy them.
	 */
	A1C_LINK_SKELETONS	= 0x0800,

	/*
	 * -pdu={all|auto|Type}
	 * Generate PDU table
	 */
	A1C_PDU_ALL			= 0x2000,
	A1C_PDU_AUTO		= 0x4000,
	A1C_PDU_TYPE		= 0x8000,
	/*
	 * -fincludes-quoted
	 * Avoid generating #include <foo>, generate "foo" instead.
	 */
	A1C_INCLUDES_QUOTED	= 0x10000,
	/*
	 * -fline-refs
	 * Include ASN.1 module's line numbers in comments.
	 */
	A1C_LINE_REFS       = 0x20000,
	/*
	 * -gen-OER
	 * Generate Octet Encoding Rules support code
	 */
	A1C_GEN_OER			= 0x40000,
	/*
	 * -gen-PER
	 * Generate Packed Encoding Rules support code
	 */
	A1C_GEN_PER			= 0x80000,
	/*
	 * Generate converter-example.c and converter-example.mk
	 */
	A1C_GEN_EXAMPLE			= 0x100000,
	/*
	 * Generate top-level configure.ac and Makefile.am
	 */
	A1C_GEN_AUTOTOOLS_EXAMPLE	= 0x200000,
	/*
	 * Print the source of generated lines.
	 * -debug-output-origin-lines
	 */
	A1C_DEBUG_OUTPUT_ORIGIN_LINES = 0x400000,

	/*
	 * Generate JSON Encoding Rules (X.697) support code.
	 * -gen-JER
	 */
	A1C_GEN_JER = 0x800000,

	/*
	 * Keep an open type value whose identifier is not in the extensible
	 * object set that governs it (X.681 14.10) as the extra alternative
	 * <T>_PR_unknown (OPEN_TYPE_raw_t) instead of failing to decode it.
	 * Likewise an extensible CHOICE gets <T>_PR_unknown (CHOICE_unknown_t)
	 * for an alternative it does not know (X.680 6 b).
	 * -fopen-type-unknown
	 */
	A1C_OPEN_TYPE_UNKNOWN = 0x1000000,

	/*
	 * The Go backend (-Fgo) runs after the C pass: set by the driver so
	 * that C diagnostics need not suggest options that do not apply.
	 */
	A1C_GO_BACKEND = 0x2000000,
};

/*
 * Compile the ASN.1 specification.
 */
int asn1_compile(asn1p_t *asn, const char *datadir, const char *destdir, enum asn1c_flags,
	int argc, int optc, char **argv);

void asn1c_debug_type_naming(asn1p_t *asn, enum asn1c_flags,
                             char **asn_type_names);

void asn1c__add_pdu_type(const char *typename);

int asn1c_attach_streams(asn1p_expr_t *expr);

/*
 * Components selected by a component relation whose open type is named
 * through defined types are given the type of the class field. asn1_compile()
 * does it; the Go backend also before its checks.
 */
void asn1c_open_types_of_defined_types(asn1p_t *asn, enum asn1c_flags flags);
int asn1c_is_open_type_alias(const asn1p_expr_t *expr);

/*
 * A table constraint of a component in addition to the one it is generated
 * with: a component relation constraint, or the object set of a simple one.
 */
typedef struct asn1c_further_table_s {
	asn1p_constraint_t *relation;
	asn1p_expr_t *set;
} asn1c_further_table_t;
typedef struct asn1c_tables_s {
	const asn1p_expr_t *expr;
	asn1c_further_table_t *item;
	size_t count;
} asn1c_tables_t;
/* NULL when there is none */
const asn1c_tables_t *asn1c_further_tables(const asn1p_expr_t *expr);

#endif	/* ASN1_COMPILER_H */

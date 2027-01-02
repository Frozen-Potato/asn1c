#ifndef	ASN1FIX_INTERNAL_H
#define	ASN1FIX_INTERNAL_H

#ifdef	HAVE_CONFIG_H
#include <config.h>
#endif

/*
 * System headers required in various modules.
 */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <ctype.h>		/* isupper() */
#include <errno.h>
#include <assert.h>

#ifdef	HAVE_UNISTD_H
#include <unistd.h>
#endif

#include <asn1parser.h>		/* Our lovely ASN.1 parser module */
#include <asn1_namespace.h>
#include <genhash.h>
#include "asn1fix.h"

#ifdef	_WIN32
#define	EX_NOINPUT	66
#define	EX_DATAERR	65
#ifndef	__MINGW32__	/* mingw-w64 has the C99 one */
#define	snprintf	_snprintf
#endif
#if defined HAVE_DECL_STRCASECMP && !HAVE_DECL_STRCASECMP
#define	strcasecmp	stricmp
#endif
#endif

#ifndef	ETOOMANYREFS
#define	ETOOMANYREFS	144
#endif

/*
 * A definition of a function that will log error messages.
 */
typedef void (*error_logger_f)(int _is_fatal, const char *fmt, ...);

/* Instances needed only to check a CONTAINING type, scoped to that lookup. */
typedef struct asn1f_opaque_instance_s {
    struct asn1f_opaque_instance_s *next;
    const asn1p_expr_t *definition;
    asn1p_expr_t *actuals;
    asn1p_expr_t *instance;
    int failed;
} asn1f_opaque_instance_t;

/*
 * Universal argument.
 */
typedef struct arg_s {
    asn1p_t *asn;
    asn1_namespace_t *ns;
    asn1p_module_t *mod;
    asn1p_expr_t *expr;
    error_logger_f eh;
    error_logger_f debug;
    void *key; /* The next level key */
    enum asn1f_flags flags;
    asn1f_opaque_instance_t **opaque_instances;
	int check_only;		/* a check of a copy: marks no type as used */
    asn1p_expr_t *governed_actual;
} arg_t;

/*
 * Functions performing normalization of various types.
 */
#include "asn1fix_misc.h"		/* Support functions */
#include "asn1fix_value.h"		/* Value processing */
#include "asn1fix_time.h"		/* Time types (X.680 38) */
#include "asn1fix_cstring.h"		/* Fix cstring values */
#include "asn1fix_compat.h"		/* Data compatibility */
#include "asn1fix_constr.h"		/* Constructed types */
#include "asn1fix_class.h"		/* CLASS support */
#include "asn1fix_cws.h"		/* CLASS WITH SYNTAX support */
#include "asn1fix_param.h"		/* Parameterization */
#include "asn1fix_retrieve.h"		/* Data retrieval */
#include "asn1fix_enum.h"		/* Process ENUMERATED */
#include "asn1fix_integer.h"		/* Process INTEGER */
#include "asn1fix_bitstring.h"		/* Process BIT STRING */
#include "asn1fix_dereft.h"		/* Dereference types */
#include "asn1fix_derefv.h"		/* Dereference values */
#include "asn1fix_tags.h"		/* Tags-related stuff */
#include "asn1fix_constraint.h"		/* Constraint manipulation */
#include "asn1fix_crange.h"		/* Constraint groking, exportable */
#include "asn1fix_export.h"		/* Exported functions */


/*
 * Merge the return value of the called function with the already
 * partially computed return value of the current function.
 */
#define RET2RVAL(ret, rv)                      \
    do {                                       \
        int __ret = ret;                       \
        switch(__ret) {                        \
        case 0:                                \
            break;                             \
        case 1:                                \
            if(rv) break;                      \
            /* Fall through */                 \
        case -1:                               \
            rv = __ret;                        \
            break;                             \
        default:                               \
            assert(__ret >= -1 && __ret <= 1); \
            rv = -1;                           \
        }                                      \
    } while(0)

/*
 * Temporary substitute module for the purposes of evaluating expression.
 */
#define WITH_MODULE(tmp_mod, code)                            \
    ({                                                        \
        void *_saved_mod = arg->mod;                          \
        asn1_namespace_t *_saved_ns = arg->ns;                \
        arg->mod = tmp_mod;                                   \
        arg->ns = asn1_namespace_new_from_module(tmp_mod, 1); \
        typeof(code) ret = code;                              \
        asn1_namespace_free(arg->ns);                         \
        arg->ns = _saved_ns;                                  \
        arg->mod = _saved_mod;                                \
        ret;                                                  \
    })

#define LOG(code, fmt, args...)                                          \
    do {                                                                 \
        int _save_errno = errno;                                         \
        if(code < 0) {                                                   \
            if(arg->debug) {                                             \
                arg->debug(code, "%s: " fmt " in %s (%s:%d)", __func__,  \
                           ##args, arg->mod->source_file_name, __FILE__, \
                           __LINE__);                                    \
            }                                                            \
        } else if(arg->eh) {                                             \
            if(arg->debug) {                                             \
                arg->eh(code, fmt " in %s (%s:%d)", ##args,              \
                        arg->mod->source_file_name, __FILE__, __LINE__); \
            } else {                                                     \
                arg->eh(code, fmt " in %s", ##args,                      \
                        arg->mod->source_file_name);                     \
            }                                                            \
            errno = _save_errno;                                         \
        }                                                                \
    } while(0)

#define	DEBUG(fmt, args...)	LOG(-1, fmt, ##args)
/* How often an object was found not to match the syntax of its class: a
 * caller which sees this change says nothing more about that object set */
extern int asn1f_mismatches;
void asn1f_forget_mismatches(void);

#define	FATAL(fmt, args...)	LOG( 1, fmt, ##args)
#define	WARNING(fmt, args...)	LOG( 0, fmt, ##args)


/*
 * Define the symbol corresponding to the name of the current function.
 */
#if __STDC_VERSION__ < 199901
#if !(__GNUC__ == 2 && __GNUC_MINOR__ >= 7 || __GNUC__ >= 3)
#define __func__	(char *)0	/* Name of the current function */
#endif	/* GNUC */
/* __func__ is supposed to be defined */
#endif

/*
 * A DEFAULT name in the body of a parameterized object set of another module
 * M, where the using module has a value of the same name, is written as
 * "Asn1cBodyValue-M.name" in the text of the instance: what it means is
 * decided where the type of the member is known (asn1fix_derefv.c).
 */
#define ASN1F_BODY_VALUE "Asn1cBodyValue-"
/* "Asn1cBodyType-M.Name": a type name of the body of a parameterized set */
/* A type member of the actual's module for it; a reference to it (param.c) */
asn1p_expr_t *asn1f_reference_actual(asn1p_expr_t *actual, int lineno);

/*
 * Written before the actual parameter of a dummy which is a component in the
 * body of a parameterized object or object set: a tag which no module writes.
 */
#define ASN1F_DUMMY_NUMBER 2147483646
#define ASN1F_DUMMY_TAG "[PRIVATE 2147483646] "

/* The token before a name in the text of a body (cws.c) */
enum {
	ASN1F_PLACE_TAG = 1,		/* "]" */
	ASN1F_PLACE_ACTUAL = 2,		/* "{" or "," */
	ASN1F_PLACE_IMPLICIT = 4,	/* IMPLICIT */
	ASN1F_PLACE_NAME = 8,		/* an identifier */
	ASN1F_PLACE_COMPONENT = 16	/* one naming a component */
};
struct asn1f_place_scan {
    char lists[64];
    size_t i, w, wl;
    char last, before;
    int depth;
};
int asn1f_dummy_place(struct asn1f_place_scan *scan, const char *body,
                      size_t at);

#define ASN1F_BODY_TYPE "Asn1cBodyType-"
/*
 * Before the module name of an ASN1F_BODY_TYPE mark: the type is a dummy
 * reference of a component, whose automatic tag is explicit (X.680 31.2.7).
 */
#define ASN1F_AS_DUMMY "Asn1cAsDummy-"
/*
 * A comment at the start of the text of an object of a parameterized object
 * of module M, made of this, the name of M and the end of the comment: the
 * types written in the text have the tagging and extensibility defaults of
 * M.  It is a comment (X.680 12.6) for all who read the text, and the
 * control character keeps it apart from a comment of the specification.
 */
#define ASN1F_DEFAULTS "/*\001"
/*
 * The same, in a text which is parsed again after it was written: this one is
 * not blanked with the comments (asn1p_text_blank_comments()).
 */
#define ASN1F_DEFAULTS_KEPT ASN1F_DEFAULTS "\002"

/* What the TagDefault decides in a text of a module (asn1fix_cws.c) */
void asn1f_count_defaulted(const char *t, size_t len, int *tags, int *lists);
int asn1f_defaults_differ(const asn1p_module_t *a, const asn1p_module_t *b,
                          int tags, int lists);

/* The DEFAULT of a member is a value of its subtype (asn1fix.c) */
int asn1f_check_default_in_subtype(arg_t *arg);

#endif	/* ASN1FIX_INTERNAL_H */

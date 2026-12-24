/*
 * go_builtin.c — EXTERNAL, EMBEDDED PDV and CHARACTER STRING in the Go
 * backend.
 *
 * The C pass takes the three from the skeletons (EXTERNAL_type.h,
 * EMBEDDED_PDV.h, CHARACTER_STRING.h). The Go passes see them as three
 * ordinary types of one more module, Asn1builtin (Go package asn1builtin),
 * whose members carry the C member names of those headers: after the C pass
 * every use of one of the three becomes a reference to its type there, and
 * the walk, the converters and the Go declarations treat it as any other
 * type reference. The C descriptors stay those of the skeletons.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <asn1parser.h>
#include <asn1p_list.h>
#include <genhash.h>

#include "asn1c_internal.h"   /* arg_t, before asn1c_misc.h */
#include "asn1c_misc.h"       /* asn1c_make_identifier */
#include "go_constructs.h"

/* The wire types of the skeletons. What C holds as an ANY is written as an
 * OCTET STRING: ANY_t and OCTET_STRING_t have one layout, and the value is
 * the undecoded bytes. INTEGER is INTEGER_t in C whatever the options
 * (go_is_builtin: the content octets in Go). */
#define ID_CHOICE                                                          \
    "identification CHOICE {"                                              \
    " syntaxes SEQUENCE { abstract OBJECT IDENTIFIER,"                     \
    " transfer OBJECT IDENTIFIER },"                                       \
    " syntax OBJECT IDENTIFIER,"                                           \
    " presentation-context-id INTEGER,"                                    \
    " context-negotiation SEQUENCE { presentation-context-id INTEGER,"     \
    " transfer-syntax OBJECT IDENTIFIER },"                                \
    " transfer-syntax OBJECT IDENTIFIER,"                                  \
    " fixed NULL }"

static const char builtin_text[] =
    "Asn1builtin DEFINITIONS ::= BEGIN\n"
    "External ::= SEQUENCE {"
    " direct-reference OBJECT IDENTIFIER OPTIONAL,"
    " indirect-reference INTEGER OPTIONAL,"
    " data-value-descriptor ObjectDescriptor OPTIONAL,"
    " encoding CHOICE { single-ASN1-type OCTET STRING,"
    " octet-aligned OCTET STRING, arbitrary BIT STRING } }\n"
    "EmbeddedPDV ::= SEQUENCE { " ID_CHOICE ", data-value OCTET STRING }\n"
    "CharacterString ::= SEQUENCE { " ID_CHOICE ", string-value OCTET STRING }\n"
    "END\n";

static const struct builtin_type {
    int expr_type;
    const char *go_name;  /* the Go type, the name in builtin_text */
    const char *c_name;   /* GO_MKID of it is the C name of the skeleton */
} builtins[] = {
    { ASN_BASIC_EXTERNAL,         "External",        "EXTERNAL" },
    { ASN_BASIC_EMBEDDED_PDV,     "EmbeddedPDV",     "EMBEDDED-PDV" },
    { ASN_BASIC_CHARACTER_STRING, "CharacterString", "CHARACTER-STRING" },
};
#define N_BUILTINS (sizeof builtins / sizeof builtins[0])

static asn1p_module_t *builtin_module;
static int uses[N_BUILTINS];
static int renamed[N_BUILTINS]; /* a user type has the Go name: Asn1<name> */
int go_builtin_declaring;

static const char *
go_name_of(size_t i) {
    static const char *const other[N_BUILTINS] = {
        "Asn1External", "Asn1EmbeddedPDV", "Asn1CharacterString"
    };
    return renamed[i] ? other[i] : builtins[i].go_name;
}

/* The generator keeps one table of Go type names for all packages: a user
 * type named like one of the three, or like one of their inline types, gets
 * the name, and the built-in type is Asn1<name>. */
static void
note_user_names(asn1p_t *asn) {
    static const char *const tails[] = {
        "", "Encoding", "Identification", "IdentificationSyntaxes",
        "IdentificationContextNegotiation"
    };
    asn1p_module_t *mod;
    asn1p_expr_t *e;
    memset(renamed, 0, sizeof renamed);
    TQ_FOR(mod, &(asn->modules), mod_next) {
        TQ_FOR(e, &(mod->members), next) {
            char *name;
            if((e->meta_type != AMT_TYPE && e->meta_type != AMT_TYPEREF)
               || !e->Identifier || (e->_mark & TM_STD_UNUSED))
                continue;
            name = go_cid_to_go_name(
                asn1c_make_identifier(AMI_USE_PREFIX, e, 0));
            if(!name) continue;
            for(size_t i = 0; i < N_BUILTINS; i++) {
                size_t n = strlen(builtins[i].go_name);
                if(strncmp(name, builtins[i].go_name, n)) continue;
                for(size_t t = 0; t < sizeof tails / sizeof tails[0]; t++)
                    if(strcmp(name + n, tails[t]) == 0) renamed[i] = 1;
            }
            free(name);
        }
    }
}

int
go_is_builtin(const asn1p_expr_t *t) {
    return t && builtin_module && t->module == builtin_module;
}

const asn1p_module_t *
go_builtin_module(void) {
    return builtin_module;
}

/* The Go name of one of the three types (not of their inline types). */
const char *
go_builtin_go_name(const asn1p_expr_t *t) {
    if(!go_is_builtin(t) || !t->Identifier) return NULL;
    for(size_t i = 0; i < N_BUILTINS; i++)
        if(strcmp(t->Identifier, builtins[i].c_name) == 0)
            return go_name_of(i);
    return NULL;
}

/* A node of the module Asn1builtin, whose name in the camel case of the glue
 * starts with the C name (EXTERNALEncoding): change that start to the Go name
 * (ExternalEncoding). *camel is malloc'd and may be replaced. */
void
go_builtin_camel(const char *module, char **camel) {
    static const char *const from[N_BUILTINS] = {
        "EXTERNAL", "EMBEDDEDPDV", "CHARACTERSTRING"
    };
    if(!builtin_module || !module || !*camel
       || strcmp(module, builtin_module->ModuleName))
        return;
    for(size_t i = 0; i < N_BUILTINS; i++) {
        const char *to = go_name_of(i);
        size_t n = strlen(from[i]), len = strlen(to);
        char *out;
        if(strncmp(*camel, from[i], n)) continue;
        out = malloc(len + strlen(*camel + n) + 1);
        if(!out) return;
        memcpy(out, to, len);
        strcpy(out + len, *camel + n);
        free(*camel);
        *camel = out;
        return;
    }
}

static int rewrite(asn1p_expr_t *e, int depth);

static int
rewrite_members(asn1p_expr_t *e, int depth) {
    asn1p_expr_t *m;
    TQ_FOR(m, &(e->members), next)
        if(rewrite(m, depth)) return -1;
    return 0;
}

static int
rewrite(asn1p_expr_t *e, int depth) {
    size_t i;
    if(!e || depth > 64 || e->meta_type == AMT_VALUE) return 0;
    for(i = 0; i < N_BUILTINS; i++) {
        asn1p_ref_t *ref;
        if((int)e->expr_type != builtins[i].expr_type) continue;
        ref = asn1p_ref_new(e->_lineno, builtin_module);
        if(!ref
           || asn1p_ref_add_component(ref, builtins[i].c_name, RLT_CAPITALS)) {
            fprintf(stderr, "asn1cgo: out of memory\n");
            return -1;
        }
        e->reference = ref;
        e->expr_type = A1TC_REFERENCE;
        e->meta_type = AMT_TYPEREF;
        uses[i] = 1;
        break;
    }
    if(rewrite_members(e, depth + 1)) return -1;
    /* actual parameters, instances, the types of the objects of a set */
    if(e->rhs_pspecs && rewrite(e->rhs_pspecs, depth + 1)) return -1;
    for(int k = 0; k < e->specializations.pspecs_count; k++) {
        if(rewrite(e->specializations.pspec[k].rhs_pspecs, depth + 1)
           || rewrite(e->specializations.pspec[k].my_clone, depth + 1))
            return -1;
    }
    if(e->ioc_table) {
        for(size_t r = 0; r < e->ioc_table->rows; r++) {
            asn1p_ioc_row_t *row = e->ioc_table->row[r];
            for(size_t c = 0; c < row->columns; c++)
                if(rewrite(row->column[c].value, depth + 1)) return -1;
        }
    }
    return 0;
}

/* Parse builtin_text and, if asn uses one of the three types, make every use
 * a reference and add the module to asn. 0, or -1 (diagnostic printed). */
int
go_builtin_types(asn1p_t *asn) {
    asn1p_t *parsed;
    asn1p_module_t *mod, *bmod;
    asn1p_expr_t *e;
    int rc = 0;

    parsed = asn1p_parse_buffer(builtin_text, -1, "asn1cgo-builtin", 1,
                                A1P_NOFLAGS);
    if(!parsed || !(bmod = TQ_FIRST(&(parsed->modules)))) {
        fprintf(stderr, "asn1cgo: cannot read the built-in types\n");
        return -1;
    }
    builtin_module = bmod;
    memset(uses, 0, sizeof uses);
    note_user_names(asn);
    TQ_FOR(mod, &(asn->modules), mod_next) {
        TQ_FOR(e, &(mod->members), next)
            if((rc = rewrite(e, 0)) != 0) break;
        if(rc) break;
    }
    /* only the types used: C has no header for another (builtin_text lists
     * them in the order of builtins[]). The module is emptied, its name index
     * too, and the used types are added again under the C name. */
    {
        asn1p_expr_t *all[N_BUILTINS];
        for(size_t i = 0; i < N_BUILTINS; i++)
            all[i] = TQ_REMOVE(&(bmod->members), next);
        /* the index points to the identifiers, which are replaced below */
        genhash_empty(bmod->members_hash, 0, 0);
        for(size_t i = 0; i < N_BUILTINS; i++) {
            char *name = uses[i] ? strdup(builtins[i].c_name) : NULL;
            if(!name) {
                if(uses[i]) rc = -1;   /* out of memory */
                asn1p_expr_free(all[i]);
                continue;
            }
            free(all[i]->Identifier);
            all[i]->Identifier = name;
            asn1p_module_member_add(bmod, all[i]);
        }
    }
    if(rc || !(uses[0] || uses[1] || uses[2])) {
        builtin_module = NULL;
        /* after an error, references in asn may still name bmod */
        if(!rc) asn1p_delete(parsed);
        return rc;
    }
    TQ_REMOVE(&(parsed->modules), mod_next);
    bmod->asn1p = asn;
    TQ_ADD(&(asn->modules), bmod, mod_next);
    asn1p_delete(parsed);
    return 0;
}

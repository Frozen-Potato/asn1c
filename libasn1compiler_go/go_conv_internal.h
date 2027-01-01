/*
 * go_conv_internal.h — shared state/helpers of the conv/entry emission TUs
 * (go_conv_to.c: _to_tree emission, go_conv_from.c: _from_tree emission,
 * go_ioc.c: IOC tables, go_entry.c: entry points).
 *
 * The Flat IR (go_flat.c) is the single structural source; these TUs read it
 * through the go_flat_ir_* accessors (go_conv.h documents the recording
 * surface the walk drives). The naming rule — every identifier string that
 * appears in output is produced by go_names.c — is kept per-TU: each conv TU
 * holds its own static naming helpers derived from IR cids, mirroring the
 * go_flat.c precedent (no cross-TU name surface is added).
 *
 * Naming (derived from the IR, whose cid IS the walk's GO_MKID output):
 *   function name  <Base>_to_tree / <Base>_from_tree   (Base = prefixed cid,
 *                 underscores kept — e.g. Item_Name_to_tree,
 *                 Range_Value_to_tree; prefix INCLUDED per the per-spec prefix rule)
 *   flat type      go_flat_ir_name(t)   (<P><cid>_flat already)
 *   tree type      tree_typename(t)     (<P><cid>_t; go_conv_tree_typename)
 *   asn_DEF_       "asn_DEF_" + tree base (asn_DEF_<P><cid>)
 *   type label     the comparison set' hyphenated display name is a hand-authored
 *                 comparison artifact; the generator uses the tree base verbatim
 *                 (the identifier the emitted code can always reconstruct).
 */
#ifndef GO_CONV_INTERNAL_H
#define GO_CONV_INTERNAL_H

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <asn1_portable.h>     /* ASN1_PRINTF */

/* ---- shared emission helpers (defined once in go_conv_to.c) ------------- */

/* Append b to a (malloc growth; a returned unchanged on OOM). */
char *go_ca(char *a, const char *b);

/* printf into a fresh malloc'd string. */
__attribute__((format(ASN1_PRINTF, 1, 2)))
char *go_cfmt(const char *fmt, ...);

/* strdup that never returns NULL ("" on OOM). */
char *go_cstrdup(const char *s);

/* The one failed flag shared by the conv emission TUs. */
extern int g_go_conv_failed_;
#define conv_failed_set() do { g_go_conv_failed_ = 1; } while(0)

/* tree type base of a node: cid with the run prefix ensured ONCE (the IR
 * cid is already prefix-stripped; the tree typedef is <P><cid>_t). NULL for
 * an anonymous nested node (no converter of its own). Shared static buffer
 * per call site is unsafe across nested use — RETURNS A MALLOC'D STRING the
 * caller frees. */
char *go_conv_tree_base(const void *t);
char *go_conv_c_base(const void *t);

/* The flat type name of a node (malloc'd copy of go_flat_ir_name). */
char *go_conv_flat_name(const void *t);

/* One converter pair's emitted "type label": the display label — the
 * recorded td->name string (ASN.1 Identifier verbatim, prefix-free,
 * hyphens kept) — falling back to the prefixed tree base when unrecorded.
 * Malloc'd. */
char *go_conv_type_label(const void *t);

/* A member's emitted display label: its recorded ASN.1 Identifier
 * (hyphens kept, asn1c_C.c:3119), falling back to the member token.
 * Malloc'd. */
char *go_conv_member_label(const void *m);

/* ---- the recorded-fact tables (defined in go_ioc.c) ---------------------- */

typedef struct {
    char *spec_cid;      /* prefix-stripped spec node cid (<X>_IEs / envelope) */
    char *id_member;     /* the C member name of the id member (the one the
                          * component relation constraint's @ names) */
    char *id_go;         /* its Go struct field name */
    char *crit_member;   /* the criticality member's C name; NULL = none */
    char *crit_go;       /* its Go struct field name; NULL = none */
    char *value_member;  /* the open type member's C name */
    int value_opt;       /* 1 = the open type member is OPTIONAL: a pointer
                          * slot (NULL = absent) in the tree and the Flat */
    int64_t id;
    int64_t criticality;    /* Criticality numbering: reject=0/ignore=1/notify=2;
                          * -1 when the class has no &criticality column */
    int present;         /* the row's __value_PR slot (deduped alt sequence) */
    char *alt_token;     /* the value-union member token */
    char *alt_msg;       /* the alt payload's own cid ("" = not a named msg) */
    int is_envelope;     /* procedure-dispatch envelope (InitiatingMessage/...) */
    char *id_type, *id_type_module; /* the defined type of the id member,
                                     * NULL if it is the class field's */
    char *id_gov;        /* governing Go type of the id column (GoName of its
                          * declared type; "" = unresolvable) */
    char *crit_gov;      /* governing Go type of the criticality column, or
                          * NULL when the class declares no &criticality */
    char *crit_lit;      /* the row's value as a Go literal, for a column with
                          * no enumerand to name (INTEGER, BOOLEAN) */
    int id_literal;      /* 1 = the id cell was an INTEGER literal (no value
                          * assignment to reference; the ctor body carries a
                          * typed conversion and the name suffix Id<decimal>) */
    char *id_pred;       /* NULL = the id is an INTEGER or ENUMERATED value (the
                          * field id). Else the id is of another kind (OCTET
                          * STRING, BOOLEAN, a character string or time type,
                          * NULL, REAL): a C condition on the Flat id, the
                          * token $ID standing for the Flat id slot, that holds
                          * when the id is the id of this row. A condition that
                          * starts with "T:" is made on the C tree id instead
                          * ($ID is the tree slot, $TD the descriptor of its
                          * type): OBJECT IDENTIFIER, RELATIVE-OID and the
                          * constructed types, whose Flat form has no fixed
                          * layout to compare */
    int unlisted;        /* the row is of an extensible linked set: its id
                          * also takes the Unknown alternative (X.681 12.5) */
} conv_ioc_row;

extern conv_ioc_row *g_go_conv_iocs;
extern int g_go_conv_n_iocs;

typedef struct { char *node_cid, *alt_token, *tree_member; int tree_ptr; } conv_null_alt;
extern conv_null_alt *g_go_conv_nullalts;
extern int g_go_conv_n_nullalts;

/* A PDU root. cid is the Flat node whose converters the entry points use.
 * For a type assignment that only renames another (Alias ::= Msg, also
 * tagged), alias_cid is the assignment's own C name: its entry points are
 * asn1cgo_*_<alias_cid> on asn_DEF_<alias_cid>, alias_go its Go type,
 * alias_label its ASN.1 name and alias_module its module; NULL otherwise. */
typedef struct {
    char *cid;
    char *alias_cid, *alias_go, *alias_label, *alias_module;
} conv_pdu;
extern conv_pdu *g_go_conv_pdus;
extern int g_go_conv_n_pdus;

typedef struct { char *cid; } conv_wide;

/* Prefix-stripping equality: does recorded cid equal the node's cid (either
 * side may carry the run prefix)? */
int go_conv_cid_eq(const char *a, const char *b);

/* Is node cid a recorded wide-INTEGER leaf (the native-width INTEGER Flat rule)? */
int go_conv_is_wide(const char *cid);
int go_conv_wide_unsigned(void *t);
/* How the tree holds an IOC spec node's id column: 0 native, 1 INTEGER_t read
 * signed, 2 INTEGER_t read unsigned. */
int go_conv_ioc_id_wide(void *spec, const char *id_member);
int go_conv_ioc_member_is64(void *spec, const char *member);
int go_conv_ioc_id_tptr(void *t, const char *id_member);
/* The value-union slot of an IOC spec node's alt when it is a PRIM (a
 * built-in type written directly in the object, `TYPE BOOLEAN`); NULL for a
 * named-type alt (converted through its own <T>_to_tree / _from_tree).
 * *union_node receives the value-union node (the arm's owner). */
void *go_conv_ioc_alt_prim(void *spec, const char *alt_token, void **union_node);
void *go_conv_ioc_unknown_prim(void *spec, void **union_node);
/* The converter base (<base>_to_tree / _from_tree) of an IOC spec node's
 * named-type alt, from its value-union slot (the resolved Flat ref, so a
 * module-prefixed type name is right); malloc'd, NULL when the slot is not a
 * resolvable ref. */
char *go_conv_ioc_alt_base(void *spec, const char *alt_token);
/* The Flat type a named-type alt of an IOC spec node's value union refers to
 * (NULL when the slot is not a resolvable ref). *stars is 1 when the slot is
 * a pointer (an alternative that can contain the type with the open type
 * again). */
void *go_conv_ioc_alt_ref(void *spec, const char *alt_token, int *stars);
/* The C statements converting a named-type alt of an IOC spec node to the
 * tree (to_tree) or from it (from_tree), indented 12 spaces; malloc'd.
 * `base` is the converter base, `label` the type label. */
char *go_conv_ioc_alt_to_stmt(void *spec, const char *alt_token,
                              const char *base, const char *label);
char *go_conv_ioc_alt_from_stmt(void *spec, const char *alt_token,
                                const char *base, const char *label);

/* Is (node_cid, alt_token) a recorded NULL alt? */
int go_conv_is_null_alt(const char *node_cid, const char *alt_token);
/* 1 iff the IOC row's &Value is a NULL written in the object (TYPE NULL):
 * no union payload, the conv arm is a bare break. */
int go_conv_ioc_row_null_alt(const conv_ioc_row *r);
/* For a table whose id is no INTEGER: the C statements finding the row of
 * the Flat id acc into the local row_ (go_conv_to.c) */
char *go_conv_ioc_row_select(const conv_ioc_row **rows, int nrows,
                             const char *acc, const char *tacc, const char *td,
                             const char *pre);
/* The case of row i of the switch from an id to its alternative */
char *go_conv_ioc_want_pr_case(const conv_ioc_row **rows, int nrows, int i,
                               int pk, const char *prbase, int has_unknown);
/* The descriptor expression of the (named) type of the id member of the
 * spec node t, "0" when its type has no name of its own. */
char *go_conv_ioc_id_td(void *t, const char *id_member);

/* The open type member's name in an IOC spec node ("value" when none is
 * recorded), and the renaming of the fixed spelling used by the IOC body
 * emitters: ->value. and ->criticality in s become the node's own member
 * names. Frees s, returns a malloc'd string. */
const char *go_conv_ioc_value_member(const char *spec_cid);
char *go_conv_ioc_rename(char *s, const char *spec_cid);
/* 1 iff the open type member of an IOC spec node is OPTIONAL (a pointer
 * slot, NULL = absent); 0 when not or unrecorded. */
int go_conv_ioc_value_opt(const char *spec_cid);
/* Appends to rows the rows without a type; returns the new count */
int go_conv_ioc_add_bare_rows(const char *spec_cid, const conv_ioc_row **rows,
                              int nrows);
extern int g_go_conv_n_bare;
/* 1 iff the member with C token tok of an IOC spec node is none of the id,
 * the criticality and the open type (an ordinary member). */
int go_conv_ioc_is_extra(const conv_ioc_row *r, const char *tok);
/* Replace every occurrence of `from` in s by `to`; frees s, returns the
 * result (s itself when there is no occurrence). */
char *go_conv_replace_all(char *s, const char *from, const char *to);

/* Does spec node cid have ANY recorded IOC row? */
int go_conv_ioc_has(const char *spec_cid);
char *go_conv_cross_check(char *s, const char *cid, const char *label);
char *go_conv_cross_rename(char *s, const char *spec_cid, const char *tb);

/* ---- per-node emission surface (implemented in the owning TUs) ----------- */

/* is node cid in a recursion SCC (Tarjan over IR one-hop ref edges)?
 * Computed once by the first caller; returns 0/1. */
int go_conv_is_scc(const void *t);

/* The per-node from_tree body (go_conv_from.c) and the per-node
 * to_tree body's public form (go_conv_to.c) — both called by the emit
 * driver / go_entry.c; declared here to keep -Wmissing-prototypes quiet.
 * Malloc'd; caller frees. */
char *go_conv_from_node(void *t, int scc);
char *go_node_to_body_pub(void *t);
char *go_conv_member_from_pub(void *t, void *m, const char *in_acc, const char *out_acc);

/* Emit the whole conv/entry output for go_conv_emit (go_conv_to.c drives the
 * per-node to/from emission in dependency order and the package writing). */
struct conv_out;

#endif /* GO_CONV_INTERNAL_H */

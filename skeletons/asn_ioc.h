/*
 * Run-time support for Information Object Classes.
 * Copyright (c) 2017 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef	ASN_IOC_H
#define	ASN_IOC_H

#include <asn_system.h>		/* Platform-specific types */

#ifdef __cplusplus
extern "C" {
#endif

struct asn_TYPE_descriptor_s;
struct asn_ioc_cell_s;

/*
 * X.681, #13
 */
typedef struct asn_ioc_set_s {
    size_t rows_count;
    size_t columns_count;
    const struct asn_ioc_cell_s *rows;
} asn_ioc_set_t;


typedef struct asn_ioc_cell_s {
    const char *field_name; /* Is equal to corresponding column_name */
    enum {
        aioc__undefined = 0,
        aioc__value,
        aioc__type,
        aioc__open_type,
        /*
         * A value of a SEQUENCE, SET, CHOICE, SEQUENCE OF or SET OF value
         * field: value_sptr is the XER document (root element d, as the
         * generated DEFAULT code writes it) of the value, as a string, and
         * type_descriptor the type of the field. The value is decoded by
         * the xer_decoder of that type and compared by compare_struct().
         * type_descriptor is NULL when the type is written in the class and
         * the file has no component of it: the cell only keeps the value.
         */
        aioc__xer_value,
    } cell_kind;
    struct asn_TYPE_descriptor_s *type_descriptor;
    const void *value_sptr;
    struct {
        size_t types_count;
        struct {
            unsigned choice_position;
        } *types;
    } open_type;
} asn_ioc_cell_t;

/*
 * The column of the table of an object set that holds the values of a
 * component constrained by a simple table constraint (id C.&id ({S}), X.682
 * 10.6 b). Random filling draws the value of such a component from it.
 */
typedef struct asn_ioc_key_s {
    const asn_ioc_set_t *set;
    size_t column;
} asn_ioc_key_t;

/*
 * A component or type with several table constraints (X.682 10.21) has as its
 * ioc_key the `none` of this: a key without a set.
 */
typedef struct asn_table_key_s {
    asn_ioc_key_t none;                          /* { 0, 0 } */
    const asn_ioc_key_t *draw;                   /* The key to draw from, or 0 */
    const struct asn_table_check_s *checks;      /* What else has to hold */
    const asn_ioc_key_t *first; /* Of the first set, when draw is not */
} asn_table_key_t;

/* The key to draw a value from, and the further checks, of an ioc_key */
#define asn_draw_key(k)                                              \
    ((k) && !(k)->set ? ((const asn_table_key_t *)(const void *)(k))->draw \
                      : (k))
#define asn_table_checks(k)                                            \
    ((k) && !(k)->set ? ((const asn_table_key_t *)(const void *)(k))->checks \
                      : 0)


#ifdef __cplusplus
}
#endif

#endif	/* ASN_IOC_H */

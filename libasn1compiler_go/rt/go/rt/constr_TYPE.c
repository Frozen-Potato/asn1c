/*-
 * Copyright (c) 2003, 2004 Lev Walkin <vlm@lionet.info>. All rights reserved.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#include <asn_internal.h>
#include <constr_TYPE.h>
#include <errno.h>

/*
 * Version of the ASN.1 infrastructure shipped with compiler.
 */
int get_asn1c_environment_version(void) { return ASN1C_ENVIRONMENT_VERSION; }

static asn_app_consume_bytes_f _print2fp;

/*
 * Return the outmost tag of the type.
 */
ber_tlv_tag_t
asn_TYPE_outmost_tag(const asn_TYPE_descriptor_t *type_descriptor,
		const void *struct_ptr, int tag_mode, ber_tlv_tag_t tag) {

	if(tag_mode)
		return tag;

	if(type_descriptor->tags_count)
		return type_descriptor->tags[0];

	/* An open type has no tag of its own */
	if(!type_descriptor->op->outmost_tag)
		return 0;

	return type_descriptor->op->outmost_tag(type_descriptor, struct_ptr, 0, 0);
}

/*
 * Print the target language's structure in human readable form.
 */
int
asn_fprint(FILE *stream, const asn_TYPE_descriptor_t *td,
           const void *struct_ptr) {
    if(!stream) stream = stdout;
    if(!td || !struct_ptr) {
        errno = EINVAL;
        return -1;
	}

	/* Invoke type-specific printer */
    if(td->op->print_struct(td, struct_ptr, 1, _print2fp, stream)) {
        return -1;
    }

    /* Terminate the output */
    if(_print2fp("\n", 1, stream)) {
        return -1;
    }

    return fflush(stream);
}

/* Dump the data into the specified stdio stream */
static int
_print2fp(const void *buffer, size_t size, void *app_key) {
	FILE *stream = (FILE *)app_key;

	if(fwrite(buffer, 1, size, stream) != size)
		return -1;

	return 0;
}


/*
 * Some compilers do not support variable args macros.
 * This function is a replacement of ASN_DEBUG() macro.
 */
void ASN_DEBUG_f(const char *fmt, ...);
void ASN_DEBUG_f(const char *fmt, ...) {
	va_list ap;
	va_start(ap, fmt);
	vfprintf(stderr, fmt, ap);
	fprintf(stderr, "\n");
	va_end(ap);
}

int
asn_default_cmp(const asn_TYPE_descriptor_t *td, const void *vptr,
                const void *def_ptr) {
	if(!td || !td->op) return -1;
	if(td->op->default_cmp)
		return td->op->default_cmp(td, vptr, def_ptr);
	if(td->op->compare_struct)
		return td->op->compare_struct(td, vptr, def_ptr);
	return -1;
}

int
asn_xer_value_differs(const asn_TYPE_descriptor_t *td, const void *value,
                      const void *xer) {
    void *ptr = 0;
    asn_dec_rval_t dr;
    int differs = 0;

    if(!td->op->xer_decoder || !td->op->compare_struct) return 0;
    dr = td->op->xer_decoder(0, td, &ptr, "d", xer, strlen((const char *)xer));
    if(dr.code == RC_OK)
        differs = td->op->compare_struct(td, value, ptr) != 0;
    ASN_STRUCT_FREE(*td, ptr);
    return differs;
}

void *
asn_open_type_value(const asn_TYPE_member_t *elm, const void *choice,
                    asn_type_selector_result_t sel,
                    const asn_TYPE_descriptor_t **td) {
    const asn_TYPE_member_t *alt;
    const char *ptr;

    if(!sel.presence_index || sel.presence_index > elm->type->elements_count)
        return 0;
    alt = &elm->type->elements[sel.presence_index - 1];
    ptr = (const char *)choice + alt->memb_offset;
    if(alt->flags & ATF_POINTER) ptr = *(const char *const *)ptr;
    *td = alt->type;
    return (void *)(uintptr_t)ptr;
}

int
asn_open_type_set_value(const asn_TYPE_member_t *elm, void *choice,
                        asn_type_selector_result_t sel) {
    const asn_TYPE_descriptor_t *td = 0;
    void *value, *ptr;
    asn_dec_rval_t dr;

    if(sel.value_cmp != asn_xer_value_differs) return 0;
    value = asn_open_type_value(elm, choice, sel, &td);
    if(!value) return -1;
    if(!td->op->xer_decoder) return 0;
    ptr = value;
    ASN_STRUCT_RESET(*td, value);
    dr = td->op->xer_decoder(0, td, &ptr, "d", sel.value_sptr,
                             strlen((const char *)sel.value_sptr));
    return dr.code == RC_OK ? 0 : -1;
}

int
asn_any_permitted_value(const asn_TYPE_descriptor_t *td, const void *a,
                        const void *b) {
    (void)td;
    (void)a;
    (void)b;
    return 0;
}

int
asn_no_permitted_value(const asn_TYPE_descriptor_t *td, const void *a,
                       const void *b) {
    (void)td;
    (void)a;
    (void)b;
    return 1;
}

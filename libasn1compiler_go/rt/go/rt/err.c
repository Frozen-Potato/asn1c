/*
 * asn1cgo error model.
 */
#include "err.h"

#include <stdio.h>
#include <stdarg.h>
#include <string.h>

int asn1cgo_fail(asn1cgo_err *e, asn1cgo_err_code c, const char *type,
                 const char *field, const char *msg_fmt, ...) {
    if (e) {
        e->code = c;
        e->type_name = type;
        e->field = field;
        e->msg[0] = '\0';
        e->dec_reason = 0;
        e->dec_type = NULL;
        e->dec_bit = -1;
        if (msg_fmt) {
            va_list ap;
            va_start(ap, msg_fmt);
            (void)vsnprintf(e->msg, sizeof(e->msg), msg_fmt, ap);
            va_end(ap);
        }
        /* an open type whose key, outside its pair, is in no row of the
         * object set: the error of such a key inside the pair */
        if (c == ASN1CGO_E_CONSTRAINT && strstr(e->msg, ": unknown IE id,")) {
            c = e->code = ASN1CGO_E_IOC_UNKNOWN;
            e->field = "id";
        }
    }
    return (int)c;
}

static const char *dec_reason_text(int r) {
    /* Indexed by asn_dec_diag_reason_e. */
    switch (r) {
    case 1:  return "input truncated";
    case 2:  return "value out of range";
    case 3:  return "bad length or size";
    case 4:  return "CHOICE index out of range";
    case 5:  return "ENUMERATED value not defined";
    case 6:  return "bad extension or open type";
    case 7:  return "not supported";
    case 8:  return "out of memory";
    case 9:  return "C stack budget exceeded";
    case 10: return "invalid data";
    default: return NULL;
    }
}

int asn1cgo_fail_decode(asn1cgo_err *e, const char *type, const char *word,
                        int rc, int reason, const char *dtype, long bit) {
    const char *why = rc == 1
        ? ": the input ended before the value was complete"
        : rc == 2
        ? ": invalid encoding or a value outside its constraints (or the C stack budget ASN1CGO_C_STACK_MAX was exceeded)"
        : "";
    const char *rt = dec_reason_text(reason);
    char detail[96];
    detail[0] = '\0';
    if (rt) {
        if (dtype && bit >= 0)
            snprintf(detail, sizeof(detail), ": %s (type %s, bit %ld)", rt, dtype, bit);
        else if (dtype)
            snprintf(detail, sizeof(detail), ": %s (type %s)", rt, dtype);
        else if (bit >= 0)
            snprintf(detail, sizeof(detail), ": %s (bit %ld)", rt, bit);
        else
            snprintf(detail, sizeof(detail), ": %s", rt);
    }
    int c = asn1cgo_fail(e, ASN1CGO_E_DECODE, type, NULL, "%s decode RC=%d%s%s",
                         word, rc, why, detail);
    if (e && rt) {
        e->dec_reason = reason;
        e->dec_type = dtype;
        e->dec_bit = bit;
    }
    return c;
}

size_t asn1cgo_err_msg_len(const asn1cgo_err *e) {
    if (!e) return 0;
    return strlen(e->msg);
}

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "asn1parser.h"
#include "asn1p_expr.h"
#include <float.h>
#include <math.h>
#include <stdint.h>

void
asn1p_value_set_source(asn1p_value_t *value, asn1p_module_t *module,
                       int lineno) {
    if(value) {
        switch(value->type) {
        case ATV_TYPE:
            asn1p_expr_set_source(value->value.v_type, module, lineno);
            break;
        case ATV_REFERENCED:
            asn1p_ref_set_source(value->value.reference, module, lineno);
            break;
        case ATV_VALUESET:
            asn1p_constraint_set_source(value->value.constraint, module,
                                        lineno);
            break;
        default:
            break;
        }
    }
}

/*
 * Exact arithmetic on the decimal exponent of a realnumber (X.680 12.9: the
 * exponent has any number of digits). An exponent is kept as the text of a
 * signed decimal integer without leading zeros ("0", "-12", "340"), the
 * text of "dec + delta" is malloc'ed by asn1p_value_decimal_add().
 */
static int
mag_cmp(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b);
    int c;
    if(la != lb) return la < lb ? -1 : 1;
    c = strcmp(a, b);
    return c < 0 ? -1 : c > 0;
}

/* a + b, magnitudes (digits only), no leading zeros in the result */
static char *
mag_add(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b), n = (la > lb ? la : lb) + 1, i;
    unsigned carry = 0;
    char *r = malloc(n + 1);
    if(!r) return NULL;
    r[n] = '\0';
    for(i = 0; i < n; i++) {
        unsigned x = i < la ? (unsigned)(a[la - 1 - i] - '0') : 0;
        unsigned y = i < lb ? (unsigned)(b[lb - 1 - i] - '0') : 0;
        unsigned v = x + y + carry;
        r[n - 1 - i] = (char)('0' + v % 10);
        carry = v / 10;
    }
    for(i = 0; i + 1 < n && r[i] == '0'; i++) ;
    memmove(r, r + i, n - i + 1);
    return r;
}

/* a - b, magnitudes with a >= b */
static char *
mag_sub(const char *a, const char *b) {
    size_t la = strlen(a), lb = strlen(b), i;
    int borrow = 0;
    char *r = malloc(la + 1);
    if(!r) return NULL;
    r[la] = '\0';
    for(i = 0; i < la; i++) {
        int x = a[la - 1 - i] - '0';
        int y = i < lb ? b[lb - 1 - i] - '0' : 0;
        int v = x - y - borrow;
        borrow = v < 0;
        if(v < 0) v += 10;
        r[la - 1 - i] = (char)('0' + v);
    }
    for(i = 0; i + 1 < la && r[i] == '0'; i++) ;
    memmove(r, r + i, la - i + 1);
    return r;
}

/* The text of dec + delta (dec: [+-]?digits); NULL if out of memory or not a number. */
char *
asn1p_value_decimal_add(const char *dec, long long delta) {
    int an = 0, dn = delta < 0, rn;
    char dm[32], *r, *m;
    const char *ad;
    unsigned long long u;

    if(*dec == '-') { an = 1; dec++; }
    else if(*dec == '+') dec++;
    if(!*dec) return NULL;
    for(ad = dec; *ad; ad++)
        if(*ad < '0' || *ad > '9') return NULL;
    while(dec[0] == '0' && dec[1]) dec++;
    u = dn ? (unsigned long long)(-(delta + 1)) + 1u
           : (unsigned long long)delta;
    snprintf(dm, sizeof(dm), "%llu", u);
    if(an == dn) {
        m = mag_add(dec, dm);
        rn = an;
    } else if(mag_cmp(dec, dm) >= 0) {
        m = mag_sub(dec, dm);
        rn = an;
    } else {
        m = mag_sub(dm, dec);
        rn = dn;
    }
    if(!m) return NULL;
    if(!strcmp(m, "0")) rn = 0;
    if(rn) {
        r = malloc(strlen(m) + 2);
        if(!r) { free(m); return NULL; }
        r[0] = '-';
        strcpy(r + 1, m);
        free(m);
        return r;
    }
    return m;
}

/* <0, 0, >0 as the exponent text a is below, equal to or above b (both normalised) */
static int
decimal_cmp(const char *a, const char *b) {
    int an = (*a == '-'), bn = (*b == '-');
    if(an != bn) return an ? -1 : 1;
    return an ? mag_cmp(b + 1, a + 1) : mag_cmp(a, b);
}

/*
 * The sign, the significant digits (no leading or trailing zeros, malloc'ed,
 * any number of them, none for a zero) and the decimal exponent, as text of
 * any length, of the first digit of the realnumber text t (n characters). 1,
 * or 0 if the text is no finite realnumber ("1.5E3", "-0.25", ".5", "7.", an
 * optional + sign, X.680 12.9). The caller frees *dg and *ex.
 */
int
asn1p_value_real_split(const char *t, size_t n, int *neg, char **dg,
                       size_t *nd, char **ex) {
    const char *e = t + n, *xs = NULL;
    char *d = NULL, *et = NULL;
    size_t nn = 0, i;
    long long fl = 0, trimmed = 0;
    int seen_dot = 0, any = 0, anyd = 0, eneg = 0;

    *neg = 0;
    d = malloc(n + 1);
    if(!d) return 0;
    if(t < e && *t == '-') { *neg = 1; t++; }
    else if(t < e && *t == '+') t++;
    for(; t < e && ((*t >= '0' && *t <= '9') || *t == '.'); t++) {
        if(*t == '.') {
            if(seen_dot) goto bad;
            seen_dot = 1;
            continue;
        }
        anyd = 1;
        if(*t == '0' && !any) {
            if(seen_dot) fl++;
            continue;	/* a leading zero */
        }
        any = 1;
        d[nn++] = *t;
        if(seen_dot) fl++;
    }
    if(!anyd) goto bad;
    if(t < e && (*t == 'e' || *t == 'E')) {
        t++;
        if(t < e && (*t == '-' || *t == '+')) eneg = (*t++ == '-');
        if(!(t < e && *t >= '0' && *t <= '9')) goto bad;
        xs = t;
        while(t < e && *t >= '0' && *t <= '9') t++;
        /* the exponent text without leading zeros, and without a - for 0 */
        while(xs + 1 < t && *xs == '0') xs++;
        i = (size_t)(t - xs);
        et = malloc(i + 2);
        if(!et) goto bad;
        eneg = eneg && !(i == 1 && *xs == '0');
        if(eneg) et[0] = '-';
        memcpy(et + eneg, xs, i);
        et[i + (size_t)eneg] = '\0';
    } else {
        et = strdup("0");
        if(!et) goto bad;
    }
    if(t != e) goto bad;
    if(!any) {	/* a zero */
        free(et);
        et = strdup("0");
        if(!et) goto bad;
        d[0] = '\0';
        *dg = d; *nd = 0; *ex = et;
        return 1;
    }
    while(nn > 1 && d[nn - 1] == '0') { nn--; trimmed++; }
    d[nn] = '\0';
    {
        char *r = asn1p_value_decimal_add(et, trimmed - fl + (long long)nn - 1);
        free(et);
        if(!r) { free(d); return 0; }
        *dg = d; *nd = nn; *ex = r;
    }
    return 1;
bad:
    free(d);
    free(et);
    return 0;
}

/*
 * The significant digits and the decimal exponent of a realnumber text
 * (X.680 12.9): the same key "[-]digitsE<exp>" for 0.1, 0.10, 1E-1 and
 * 10E-2, whatever the number of digits of the mantissa and the exponent.
 * NULL if the text is not a finite non-zero realnumber. The caller frees it.
 */
static char *
real_text_key(const char *t) {
    char *dg = NULL, *ex = NULL, *e2, *key;
    size_t nd;
    int neg;

    if(!asn1p_value_real_split(t, strlen(t), &neg, &dg, &nd, &ex)) return NULL;
    if(!nd) { free(dg); free(ex); return NULL; }
    e2 = asn1p_value_decimal_add(ex, -(long long)(nd - 1));
    free(ex);
    key = e2 ? malloc(nd + strlen(e2) + 4) : NULL;
    if(key) sprintf(key, "%s%sE%s", neg ? "-" : "", dg, e2);
    free(dg);
    free(e2);
    return key;
}

/*
 * The number a realnumber text writes, beyond a double (X.680 12.9): 1 and,
 * in *clamp, the largest or the smallest non-zero double of its sign (so that
 * it is neither an infinity nor a zero), else 0. A text that a double holds,
 * or only holds as a subnormal, is not beyond.
 */
static int
real_text_beyond(const char *text, double *clamp) {
    const char *t;
    double d;
    int neg = (*text == '-'), nz = 0;

    d = strtod(text, NULL);
    errno = 0;
    if(d - d != 0.0) {
        *clamp = neg ? -DBL_MAX : DBL_MAX;
        return 1;
    }
    if(d != 0.0) return 0;
    for(t = text; *t && *t != 'e' && *t != 'E'; t++)
        if(*t >= '1' && *t <= '9') nz = 1;
    if(!nz) return 0;
    *clamp = neg ? -4.9406564584124654e-324 : 4.9406564584124654e-324;
    return 1;
}

double
asn1p_value_real_clamp(const char *text, double d) {
    double c;
    return real_text_beyond(text, &c) ? c : d;
}

/*
 * One text for one number: the digits of a realnumber as d.dddEexp, without
 * trailing zeros ("1.0E400" and "10E399" are "1E400"), of any length. NULL
 * if the text is not a finite non-zero realnumber. The caller frees it.
 */
char *
asn1p_value_real_canon(const char *text) {
    char *dg = NULL, *ex = NULL, *out;
    size_t nd, o = 0;
    int neg;

    if(!asn1p_value_real_split(text, strlen(text), &neg, &dg, &nd, &ex))
        return NULL;
    if(!nd) { free(dg); free(ex); return NULL; }
    out = malloc(nd + strlen(ex) + 8);
    if(out) {
        if(neg) out[o++] = '-';
        out[o++] = dg[0];
        if(nd > 1) {
            out[o++] = '.';
            memcpy(out + o, dg + 1, nd - 1);
            o += nd - 1;
        }
        sprintf(out + o, "E%s", ex);
    }
    free(dg);
    free(ex);
    return out;
}

/*
 * <0, 0, >0 as the number written by text a is below, equal to or above the
 * number of b, by their digits (no double, whatever the number of digits and
 * of exponent digits). 2 if a text is no finite realnumber (PLUS-INFINITY,
 * NaN: the caller goes by the doubles).
 */
int
asn1p_value_real_text_cmp(const char *a, const char *b) {
    const char *t[2];
    int sign[2], neg[2], i, r = 2;
    char *dg[2] = { NULL, NULL }, *ex[2] = { NULL, NULL };
    size_t nd[2];

    t[0] = a; t[1] = b;
    for(i = 0; i < 2; i++) {
        if(!asn1p_value_real_split(t[i], strlen(t[i]), &neg[i], &dg[i],
                                   &nd[i], &ex[i]))
            goto out;
        sign[i] = !nd[i] ? 0 : neg[i] ? -1 : 1;
    }
    if(sign[0] != sign[1]) r = sign[0] < sign[1] ? -1 : 1;
    else if(sign[0] == 0) r = 0;
    else {
        int c = decimal_cmp(ex[0], ex[1]);
        if(c) r = (c < 0 ? -1 : 1) * sign[0];
        else {
            c = strcmp(dg[0], dg[1]);	/* same length or a prefix: "15" < "151" */
            r = (c < 0 ? -1 : c > 0 ? 1 : 0) * sign[0];
        }
    }
out:
    for(i = 0; i < 2; i++) { free(dg[i]); free(ex[i]); }
    return r;
}

int
asn1p_value_real_beyond(const asn1p_value_t *v) {
    double c;
    if(v && v->type == ATV_REAL && v->real_b2m) {
        /* a base 2 value M x 2^E: beyond when the double next to it is not it */
        return asn1p_real2_to_double(v->real_b2m, v->real_b2e, &c) != 0;
    }
    return v && v->type == ATV_REAL && v->real_text
           && real_text_beyond(v->real_text, &c);
}

/* An INTEGER and a REAL value of one number are one value (X.680 21.8). */
static int
real_integer_same(const asn1p_value_t *r, const asn1p_value_t *i) {
    char t[40];

    if(i->value.v_integer == 0)
        return r->value.v_double == 0.0 && 1.0 / r->value.v_double > 0.0
               && !asn1p_value_real_beyond(r);
    if(r->real_text) {
        char *ka, *kb;
        snprintf(t, sizeof(t), "%lld", (long long)i->value.v_integer);
        ka = real_text_key(r->real_text);
        kb = real_text_key(t);
        if(ka && kb) {
            int same = strcmp(ka, kb) == 0;
            free(ka);
            free(kb);
            return same;
        }
        free(ka);
        free(kb);
    }
    return r->value.v_double == (double)i->value.v_integer
           && i->value.v_integer < 9007199254740992LL
           && i->value.v_integer > -9007199254740992LL;
}

int
asn1p_value_compare(const asn1p_value_t *a, const asn1p_value_t *b) {
    if(a->type != b->type) {
        if(a->type == ATV_REAL && b->type == ATV_INTEGER)
            return real_integer_same(a, b) ? 0 : -1;
        if(a->type == ATV_INTEGER && b->type == ATV_REAL)
            return real_integer_same(b, a) ? 0 : -1;
        return -1;
    }

    switch(a->type) {
    case ATV_NULL:
    case ATV_NOVALUE:
    case ATV_MAX:
    case ATV_MIN:
    case ATV_FALSE:
    case ATV_TRUE:
        break;
    case ATV_TYPE:
        return asn1p_expr_compare(a->value.v_type, b->value.v_type);
    case ATV_REAL:
        if(a->real_b2m || b->real_b2m) {
            /* a base 2 value is another value than the base 10 one of its number */
            if(!a->real_b2m || !b->real_b2m) return -1;
            return asn1p_real2_cmp(a->real_b2m, a->real_b2e, b->real_b2m,
                                   b->real_b2e) == 0 ? 0 : -1;
        }
        if(a->value.v_double != b->value.v_double) return -1;
        /*
         * Two realnumbers are two values when their digits differ although
         * they read back as one double (X.680 21.3, 21.8): 0.1 and
         * 0.1000000000000000055511151231257827.
         */
        if(a->real_text && b->real_text
           && a->value.v_double - a->value.v_double == 0.0
           && a->value.v_double != 0.0) {
            char *ka = real_text_key(a->real_text);
            char *kb = real_text_key(b->real_text);
            if(ka && kb) {
                int diff = strcmp(ka, kb) != 0;
                free(ka);
                free(kb);
                return diff ? -1 : 0;
            }
            free(ka);
            free(kb);
        }
        return 0;
    case ATV_INTEGER:
    case ATV_TUPLE:
    case ATV_QUADRUPLE:
        return (a->value.v_integer == b->value.v_integer) ? 0 : -1;
    case ATV_STRING:
    case ATV_UNPARSED:
        if(a->value.string.size != b->value.string.size
           || memcmp(a->value.string.buf, b->value.string.buf,
                     a->value.string.size)
                  != 0) {
            return -1;
        }
        return 0;
    case ATV_BITVECTOR:
        if(a->value.binary_vector.size_in_bits
               != b->value.binary_vector.size_in_bits
           || memcmp(a->value.binary_vector.bits, b->value.binary_vector.bits,
                     (a->value.binary_vector.size_in_bits+7) >> 3)
                  != 0) {
            return -1;
        }
        return 0;
    case ATV_VALUESET:
        return asn1p_constraint_compare(a->value.constraint,
                                        b->value.constraint);
    case ATV_REFERENCED:
        return asn1p_ref_compare(a->value.reference, b->value.reference);
    case ATV_CHOICE_IDENTIFIER:
        if(strcmp(a->value.choice_identifier.identifier,
                  b->value.choice_identifier.identifier)
           != 0) {
            return -1;
        }
        return asn1p_value_compare(a->value.choice_identifier.value,
                                   b->value.choice_identifier.value);
    }

    return 0;
}

asn1p_value_t *
asn1p_value_fromref(asn1p_ref_t *ref, int do_copy) {
	if(ref) {
		asn1p_value_t *v = calloc(1, sizeof *v);
		if(v) {
			if(do_copy) {
				v->value.reference = asn1p_ref_clone(ref);
				if(v->value.reference == NULL) {
					free(v);
					return NULL;
				}
			} else {
				v->value.reference = ref;
			}
			v->type = ATV_REFERENCED;
		}
		return v;
	} else {
		errno = EINVAL;
		return NULL;
	}
}

asn1p_value_t *
asn1p_value_fromconstr(asn1p_constraint_t *ct, int do_copy) {
	if(ct) {
		asn1p_value_t *v = calloc(1, sizeof *v);
		if(v) {
			if(do_copy) {
				v->value.constraint
					= asn1p_constraint_clone(ct);
				if(v->value.constraint == NULL) {
					free(v);
					return NULL;
				}
			} else {
				v->value.constraint = ct;
			}
			v->type = ATV_VALUESET;
		}
		return v;
	} else {
		errno = EINVAL;
		return NULL;
	}
}

asn1p_value_t *
asn1p_value_frombits(uint8_t *bits, int size_in_bits, int do_copy) {
	if(bits) {
		asn1p_value_t *v = calloc(1, sizeof *v);
		assert(size_in_bits >= 0);
		if(v) {
			if(do_copy) {
				int size = ((size_in_bits + 7) >> 3);
				void *p;
				p = malloc(size + 1);
				if(p) {
					memcpy(p, bits, size);
					((char *)p)[size] = '\0'; /* JIC */
				} else {
					free(v);
					return NULL;
				}
				v->value.binary_vector.bits = p;
			} else {
				v->value.binary_vector.bits = (void *)bits;
			}
			v->value.binary_vector.size_in_bits = size_in_bits;
			v->type = ATV_BITVECTOR;
		}
		return v;
	} else {
		errno = EINVAL;
		return NULL;
	}
}

asn1p_value_t *
asn1p_value_frombuf(char *buffer, int size, int do_copy) {
	if(buffer) {
		asn1p_value_t *v = calloc(1, sizeof *v);
		assert(size >= 0);
		if(v) {
			if(do_copy) {
				void *p = malloc(size + 1);
				if(p) {
					memcpy(p, buffer, size);
					((char *)p)[size] = '\0'; /* JIC */
				} else {
					free(v);
					return NULL;
				}
				v->value.string.buf = p;
			} else {
				v->value.string.buf = (uint8_t *)buffer;
			}
			v->value.string.size = size;
			v->type = ATV_STRING;
		}
		return v;
	} else {
		errno = EINVAL;
		return NULL;
	}
}

/*
 * The text of the realnumber token that the lexer read last, until the
 * grammar action that makes its value takes it (the token is reduced right
 * away). It is used only for the double it reads back as.
 */
static char *real_text_pending;

void
asn1p_value_note_real_text(const char *text) {
	free(real_text_pending);
	real_text_pending = text ? strdup(text) : NULL;
	if(real_text_pending && real_text_pending[0] == '+') {
		memmove(real_text_pending, real_text_pending + 1,
			strlen(real_text_pending));
	}
}

asn1p_value_t *
asn1p_value_fromdouble(double d) {
	asn1p_value_t *v = calloc(1, sizeof *v);
	if(v) {
		v->value.v_double = d;
		v->type = ATV_REAL;
		if(real_text_pending) {
			if(strtod(real_text_pending, NULL) == d
			   || asn1p_value_real_clamp(real_text_pending, 0.0) == d) {
				v->real_text = real_text_pending;
				real_text_pending = NULL;
			}
		}
	}
	return v;
}

asn1p_value_t *
asn1p_value_fromint(asn1c_integer_t i) {
	asn1p_value_t *v = calloc(1, sizeof *v);
	if(v) {
		v->value.v_integer = i;
		v->type = ATV_INTEGER;
	}
	return v;
}

asn1p_value_t *
asn1p_value_fromtype(asn1p_expr_t *expr) {
	asn1p_value_t *v = calloc(1, sizeof *v);
	if(v) {
		v->value.v_type = expr;
		v->type = ATV_TYPE;
		expr->ref_cnt++;
	}
	return v;
}

asn1p_value_t *
asn1p_value_clone(asn1p_value_t *v) {
	return asn1p_value_clone_with_resolver(v, 0, 0);
}

asn1p_value_t *
asn1p_value_clone_with_resolver(asn1p_value_t *v,
		asn1p_value_t *(*resolver)(asn1p_value_t *, void *rarg),
		void *rarg) {
	asn1p_value_t *clone = NULL;
	if(v) {
		switch(v->type) {
		case ATV_NOVALUE:
		case ATV_NULL:
			clone = calloc(1, sizeof(*clone));
			if(clone) clone->type = v->type;
			return clone;
		case ATV_REAL:
			clone = asn1p_value_fromdouble(v->value.v_double);
			if(clone && v->real_text) {
				free(clone->real_text);
				clone->real_text = strdup(v->real_text);
			}
			if(clone && v->real_b2m) {
				clone->real_b2m = strdup(v->real_b2m);
				clone->real_b2e = v->real_b2e;
			}
			return clone;
		case ATV_TYPE:
			return asn1p_value_fromtype(v->value.v_type);
		case ATV_INTEGER:
		case ATV_MIN:
		case ATV_MAX:
		case ATV_FALSE:
		case ATV_TRUE:
		case ATV_TUPLE:
		case ATV_QUADRUPLE:
			clone = asn1p_value_fromint(v->value.v_integer);
			if(clone) clone->type = v->type;
			return clone;
		case ATV_STRING:
			clone = asn1p_value_frombuf((char *)v->value.string.buf,
				v->value.string.size, 1);
			if(clone) clone->type = v->type;
			return clone;
		case ATV_UNPARSED:
			clone = asn1p_value_frombuf((char *)v->value.string.buf,
				v->value.string.size, 1);
			if(clone) clone->type = ATV_UNPARSED;
			return clone;
		case ATV_BITVECTOR:
			return asn1p_value_frombits(v->value.binary_vector.bits,
				v->value.binary_vector.size_in_bits, 1);
		case ATV_REFERENCED:
			if(resolver) {
				clone = resolver(v, rarg);
				if(clone) return clone;
				else if(errno != ESRCH) return NULL;
			}
			return asn1p_value_fromref(v->value.reference, 1);
		case ATV_VALUESET:
			if(resolver) {
				clone = resolver(v, rarg);
				if(clone) return clone;
				else if(errno != ESRCH) return NULL;
			}
			return asn1p_value_fromconstr(v->value.constraint, 1);
		case ATV_CHOICE_IDENTIFIER: {
			char *id = v->value.choice_identifier.identifier;
			clone = calloc(1, sizeof(*clone));
			if(!clone) return NULL;
			clone->type = v->type;
			id = strdup(id);
			if(!id) { asn1p_value_free(clone); return NULL; }
			clone->value.choice_identifier.identifier = id;
			v = asn1p_value_clone(v->value.choice_identifier.value);
			if(!v) { asn1p_value_free(clone); return NULL; }
			clone->value.choice_identifier.value = v;
			return clone;
		    }
		}

		assert(!"UNREACHABLE");
	}
	return v;
}

void
asn1p_value_free(asn1p_value_t *v) {
	if(v) {
		switch(v->type) {
		case ATV_NOVALUE:
		case ATV_NULL:
			break;
		case ATV_TYPE:
			asn1p_expr_free(v->value.v_type);
			break;
		case ATV_REAL:
			free(v->real_text);
			free(v->real_b2m);
			break;
		case ATV_INTEGER:
		case ATV_MIN:
		case ATV_MAX:
		case ATV_FALSE:
		case ATV_TRUE:
		case ATV_TUPLE:
		case ATV_QUADRUPLE:
			/* No freeing necessary */
			break;
		case ATV_STRING:
		case ATV_UNPARSED:
			assert(v->value.string.buf);
			free(v->value.string.buf);
			break;
		case ATV_BITVECTOR:
			assert(v->value.binary_vector.bits);
			free(v->value.binary_vector.bits);
			break;
		case ATV_REFERENCED:
			asn1p_ref_free(v->value.reference);
			break;
		case ATV_VALUESET:
			asn1p_constraint_free(v->value.constraint);
			break;
		case ATV_CHOICE_IDENTIFIER:
			free(v->value.choice_identifier.identifier);
			asn1p_value_free(v->value.choice_identifier.value);
			break;
		}
		memset(v, 0, sizeof(*v));
		free(v);
	}
}

/*
 * Exact order of base 2 REAL values M x 2^E (X.680 21.5: the exponent of
 * { mantissa M, base 2, exponent E } is any integer) against other base 2
 * values, against doubles and against base 10 realnumbers of any length.
 *
 * The values are never turned into decimal text: M is kept as its digits (any
 * number of them) and E as a 64 bit integer, |E| at most 2^61 (about 2.3E18;
 * the readers refuse a larger exponent with a message). The order is decided
 *  - exactly, by exponent of the leading bit and then by the bits, for two
 *    base 2 values;
 *  - for a base 10 number D x 10^X, by a rigorous estimate of both
 *    magnitudes, then exactly with integers of limbs when the sizes are
 *    small, and by logarithms in fixed point (256, 1024, 2048 bits, with
 *    error bounds) when they are large.
 * Worst case cost: quadratic in the number of digits of M and of D (the
 * conversion of the digits to limbs), the shifts and powers of five bounded
 * by 10^6 bits / 10^5 digits as in the run time (skeletons/REAL.c, whose
 * comparison this is the copy of: keep the two in step), and about 10^7
 * limb operations for the logarithms, whatever E and X are. Two numbers that
 * differ by less than a part in about 2^1900 of their size while their
 * exponents are beyond those bounds are not told apart (2 is returned).
 */
typedef struct {
    int neg;
    int64_t msb;         /* the binary exponent of the leading bit */
    const uint8_t *np;   /* the octets of N, the first one not zero */
    size_t nl;
    int lead;            /* the zero bits at the top of the first octet */
} r2_t;

#define R2_MAXEXP ((int64_t)1 << 61)

static int
r2_parts(const r2_t *b, int *neg, int64_t *msb, const uint8_t **n, size_t *nlen,
         int *lead) {
    if(!b || !b->np || !b->nl) return 0;
    *neg = b->neg;
    *msb = b->msb;
    *n = b->np;
    *nlen = b->nl;
    *lead = b->lead;
    return 1;
}

/* 1 and the number in *v if it has at most 18 digits, else 0. */
static int
r2_ex_i64(const char *ex, int64_t *v) {
    int neg = ex[0] == '-';
    const char *m = ex + neg;
    int64_t r = 0;

    if(strlen(m) > 18) return 0;
    for(; *m; m++) r = r * 10 + (*m - '0');
    *v = neg ? -r : r;
    return 1;
}

static int
r2_bit(const uint8_t *n, size_t nlen, int lead, size_t i) {
	size_t k = (size_t)lead + i;
	return (k >> 3) < nlen ? (n[k >> 3] >> (7 - (k & 7))) & 1 : 0;
}

/*
 * Exact order of two binary values of one sign: by the exponent of the
 * leading bit, then by the bits of N (X.690 11.3.1 gives the same order for
 * the canonical form). Returns 2 if a value cannot be read.
 */
static int
r2_cmp_binary(const r2_t *a, const r2_t *b) {
	int na, nb, la = 0, lb = 0, r;
	int64_t ma, mb;
	const uint8_t *pa, *pb;
	size_t lena, lenb, i, bits;

	if(!r2_parts(a, &na, &ma, &pa, &lena, &la)
	   || !r2_parts(b, &nb, &mb, &pb, &lenb, &lb))
		return 2;
	if(na != nb) return na ? -1 : 1;
	if(ma != mb) r = ma < mb ? -1 : 1;
	else {
		bits = lena > lenb ? lena * 8 : lenb * 8;
		r = 0;
		for(i = 0; i < bits && !r; i++) {
			int x = r2_bit(pa, lena, la, i);
			int y = r2_bit(pb, lenb, lb, i);
			if(x != y) r = x < y ? -1 : 1;
		}
	}
	return na ? -r : r;
}

/*
 * Exact order of a binary value and a decimal one. Unsigned numbers of any
 * size are kept as arrays of 32-bit limbs, least significant first, and
 * scaled to integers: N x 2^E against D x 10^X is
 *   N x 2^(E-X) x 5^(-X)  against  D        (X < 0), and
 *   N x 2^(E-X)           against  D x 5^X  (X >= 0, E >= X), else
 *   N                     against  D x 5^X x 2^(X-E).
 * A size cap keeps the work and the memory bounded: |X| and the number of
 * decimal digits D are at most R2_EXACT_MAX (100000) and the scaling shifts
 * at most 1000000 bits; beyond that the order is decided by the logarithms
 * of both numbers in fixed point of up to 2048 bits with rigorous error
 * bounds (r2_cmp_bin_dec_prec()), and is left open (2) only when the
 * two numbers differ by less than a part in about 2^1900 of their size.
 */
#define	R2_EXACT_MAX	100000

/* limbs x m + a, in place (the array has room); returns the new length */
static size_t
r2_big_muladd(uint32_t *a, size_t len, uint32_t m, uint32_t add) {
	uint64_t carry = add;
	size_t i;

	for(i = 0; i < len; i++) {
		uint64_t t = (uint64_t)a[i] * m + carry;
		a[i] = (uint32_t)(t & 0xFFFFFFFFu);
		carry = t >> 32;
	}
	if(carry) a[len++] = (uint32_t)carry;
	return len;
}

static size_t
r2_big_mul5pow(uint32_t *a, size_t len, int64_t k) {
	while(k >= 13) {
		len = r2_big_muladd(a, len, 1220703125u, 0);
		k -= 13;
	}
	if(k > 0) {
		uint32_t m = 1;
		while(k-- > 0) m *= 5;
		len = r2_big_muladd(a, len, m, 0);
	}
	return len;
}

/* a x 2^bits into out (zeroed, len + bits / 32 + 2 limbs); the new length */
static size_t
r2_big_shl(const uint32_t *a, size_t len, int64_t bits, uint32_t *out) {
	size_t word = (size_t)(bits / 32), i;
	unsigned int rem = (unsigned int)(bits % 32);

	for(i = 0; i < len; i++) {
		uint64_t v = (uint64_t)a[i] << rem;
		out[i + word] |= (uint32_t)(v & 0xFFFFFFFFu);
		out[i + word + 1] |= (uint32_t)(v >> 32);
	}
	len += word + 1;
	while(len && out[len - 1] == 0) len--;
	return len;
}

static int
r2_big_cmp(const uint32_t *a, size_t la, const uint32_t *b, size_t lb) {
	size_t i;

	while(la && a[la - 1] == 0) la--;
	while(lb && b[lb - 1] == 0) lb--;
	if(la != lb) return la < lb ? -1 : 1;
	for(i = la; i > 0; i--)
		if(a[i - 1] != b[i - 1]) return a[i - 1] < b[i - 1] ? -1 : 1;
	return 0;
}

/*
 * The order of a binary value and a decimal one that the exact comparison
 * above does not take (a decimal exponent beyond R2_EXACT_MAX, a shift
 * beyond a million bits, a mantissa of millions of octets): the logarithms
 * of both, evaluated with rigorous bounds in fixed point numbers of 256, 1024
 * and 2048 bits (the limit of the work: about 1e7 limb operations, whatever
 * the input). Only the leading 700 digits of the decimal number and the
 * leading 2100 bits of the binary one are read. Returns <0 or >0 as |bin|
 * is below or above the decimal number, or 2 if the numbers are closer in
 * size than the error of the last precision (they may be equal, which
 * decides nothing here). Unsigned numbers of R2_FX_MAXT limbs at most,
 * little endian, with r2_FX_NF limbs below the binary point at the
 * largest precision; ln x = 2 atanh((x - 1) / (x + 1)), 1 <= x < 2.
 */
#define	R2_FX_MAXT	68
#define	R2_FX_MAXNF	64

static void
r2_fx_add(uint32_t *a, const uint32_t *b, size_t t) {
	uint64_t c = 0;
	size_t i;

	for(i = 0; i < t; i++) {
		c += (uint64_t)a[i] + b[i];
		a[i] = (uint32_t)(c & 0xFFFFFFFFu);
		c >>= 32;
	}
}

/* a - b for a >= b */
static void
r2_fx_sub(uint32_t *a, const uint32_t *b, size_t t) {
	int64_t br = 0, v;
	size_t i;

	for(i = 0; i < t; i++) {
		v = (int64_t)a[i] - (int64_t)b[i] - br;
		if(v < 0) { v += (int64_t)4294967296u; br = 1; } else br = 0;
		a[i] = (uint32_t)v;
	}
}

static int
r2_fx_cmp(const uint32_t *a, const uint32_t *b, size_t t) {
	size_t i;

	for(i = t; i > 0; i--)
		if(a[i - 1] != b[i - 1]) return a[i - 1] < b[i - 1] ? -1 : 1;
	return 0;
}

static int
r2_fx_zero(const uint32_t *a, size_t t) {
	size_t i;

	for(i = 0; i < t; i++)
		if(a[i]) return 0;
	return 1;
}

static void
r2_fx_divsmall(uint32_t *a, size_t t, uint32_t d) {
	uint64_t r = 0, cur;
	size_t i;

	for(i = t; i > 0; i--) {
		cur = (r << 32) | a[i - 1];
		a[i - 1] = (uint32_t)(cur / d);
		r = cur % d;
	}
}

static void
r2_fx_shl1(uint32_t *a, size_t t) {
	uint32_t c = 0, n;
	size_t i;

	for(i = 0; i < t; i++) {
		n = a[i] >> 31;
		a[i] = (a[i] << 1) | c;
		c = n;
	}
}

/* acc += a x m, m an integer of 64 bits */
static void
r2_fx_addmul(uint32_t *acc, const uint32_t *a, size_t t, uint64_t m) {
	int pass;
	size_t i;

	for(pass = 0; pass < 2; pass++) {
		uint32_t mm = pass ? (uint32_t)(m >> 32)
		                   : (uint32_t)(m & 0xFFFFFFFFu);
		uint64_t carry = 0, cur;
		if(!mm) continue;
		for(i = 0; i + (size_t)pass < t; i++) {
			cur = (uint64_t)a[i] * mm + acc[i + pass] + carry;
			acc[i + pass] = (uint32_t)(cur & 0xFFFFFFFFu);
			carry = cur >> 32;
		}
	}
}

/* c = a x b, the fixed point product (nf limbs below the point) */
static void
r2_fx_mul(uint32_t *c, const uint32_t *a, const uint32_t *b, size_t t,
             size_t nf) {
	uint32_t p[2 * R2_FX_MAXT];
	uint64_t carry, cur;
	size_t i, j;

	memset(p, 0, 2 * t * sizeof(p[0]));
	for(i = 0; i < t; i++) {
		if(!a[i]) continue;
		carry = 0;
		for(j = 0; j < t; j++) {
			cur = (uint64_t)a[i] * b[j] + p[i + j] + carry;
			p[i + j] = (uint32_t)(cur & 0xFFFFFFFFu);
			carry = cur >> 32;
		}
		p[i + t] = (uint32_t)carry;
	}
	for(i = 0; i < t; i++) c[i] = p[i + nf];
}

/* out = atanh(z) for z < 1/2 (a series; the error is a few ulps per term) */
static void
r2_fx_atanh(uint32_t *out, const uint32_t *z, size_t t, size_t nf) {
	uint32_t z2[R2_FX_MAXT], p[R2_FX_MAXT], q[R2_FX_MAXT];
	uint32_t k;

	memcpy(out, z, t * sizeof(out[0]));
	if(r2_fx_zero(z, t)) return;
	r2_fx_mul(z2, z, z, t, nf);
	memcpy(p, z, t * sizeof(p[0]));
	for(k = 1;; k++) {
		r2_fx_mul(p, p, z2, t, nf);
		if(r2_fx_zero(p, t)) break;
		memcpy(q, p, t * sizeof(q[0]));
		r2_fx_divsmall(q, t, 2 * k + 1);
		r2_fx_add(out, q, t);
	}
}

/* out = ln y = 2 atanh((y - 1) / (y + 1)) for 1 <= y < 2 */
static void
r2_fx_ln(uint32_t *out, const uint32_t *y, size_t t, size_t nf) {
	uint32_t u[R2_FX_MAXT], v[R2_FX_MAXT], z[R2_FX_MAXT] = { 0 };
	uint32_t one[R2_FX_MAXT];
	size_t j;

	memset(one, 0, t * sizeof(one[0]));
	one[nf] = 1;
	memcpy(u, y, t * sizeof(u[0]));
	r2_fx_sub(u, one, t);
	memcpy(v, y, t * sizeof(v[0]));
	r2_fx_add(v, one, t);
	/* z = u / v bit by bit (u < v) */
	memset(z, 0, t * sizeof(z[0]));
	for(j = 1; j <= nf * 32; j++) {
		r2_fx_shl1(u, t);
		if(r2_fx_cmp(u, v, t) >= 0) {
			size_t bit = nf * 32 - j;
			r2_fx_sub(u, v, t);
			z[bit >> 5] |= (uint32_t)1 << (bit & 31);
		}
	}
	r2_fx_atanh(out, z, t, nf);
	r2_fx_shl1(out, t);
}

static void
r2_fx_setbit(uint32_t *a, size_t t, int64_t pos) {
	if(pos >= 0 && (size_t)pos < t * 32)
		a[(size_t)pos >> 5] |= (uint32_t)1 << ((size_t)pos & 31);
}

/* acc += coefficient c (signed) x v: into pos for c >= 0, else into neg */
static void
r2_fx_term(uint32_t *pos, uint32_t *neg, const uint32_t *v, size_t t,
              int64_t c) {
	if(c >= 0) r2_fx_addmul(pos, v, t, (uint64_t)c);
	else r2_fx_addmul(neg, v, t, (uint64_t)(-(c + 1)) + 1u);
}

static int
r2_cmp_bin_dec_prec(const r2_t *bin, const char *digits, int nd,
                       const char *ex) {
	static const size_t levels[3] = { 8, 32, R2_FX_MAXNF };
	int neg, lead = 0, lv, K, bl, i, r = 2;
	int64_t msb, xe, q, c2, cL;
	const uint8_t *np;
	size_t nl, nf, t, k, l;
	uint32_t ln2[R2_FX_MAXT], l125[R2_FX_MAXT];
	uint32_t yb[R2_FX_MAXT], yd[R2_FX_MAXT];
	uint32_t lyb[R2_FX_MAXT], lyd[R2_FX_MAXT];
	uint32_t pos[R2_FX_MAXT], ngv[R2_FX_MAXT], eps[R2_FX_MAXT];
	uint32_t z[R2_FX_MAXT], dk[R2_FX_MAXT + 12];
	uint64_t es;

	if(nd < 1 || !r2_parts(bin, &neg, &msb, &np, &nl, &lead)
	   || !r2_ex_i64(ex, &xe))
		return 2;
	if(xe > ((int64_t)1 << 61) || xe < -((int64_t)1 << 61)
	   || msb > ((int64_t)1 << 61) || msb < -((int64_t)1 << 61))
		return 2;

	for(lv = 0; lv < 3 && r == 2; lv++) {
		int cmp, dn;
		nf = levels[lv];
		t = nf + 4;
		/* the leading digits of the decimal number, as an integer */
		K = (int)(nf * 32 * 30103 / 100000) + 12;
		if(K > nd) K = nd;
		memset(dk, 0, sizeof(dk));
		for(i = 0, l = 0; i < K;) {
			uint32_t chunk = 0, mul = 1;
			int j;
			for(j = 0; j < 9 && i < K; j++, i++) {
				chunk = chunk * 10 + (uint32_t)(digits[i] - '0');
				mul *= 10;
			}
			l = r2_big_muladd(dk, l, mul, chunk);
		}
		while(l && dk[l - 1] == 0) l--;
		if(!l) return 2;
		bl = 0;
		for(k = 0; k < 32 && (dk[l - 1] >> k); k++) bl++;
		bl += (int)(l - 1) * 32;
		/* y of the decimal number and y of the binary one, in [1, 2) */
		memset(yd, 0, sizeof(yd[0]) * t);
		for(i = 0; i < bl; i++)
			if((dk[i >> 5] >> (i & 31)) & 1)
				r2_fx_setbit(yd, t,
				    (int64_t)(nf * 32) - (bl - 1) + i);
		memset(yb, 0, sizeof(yb[0]) * t);
		for(k = 0; k <= nf * 32; k++)
			if(r2_bit(np, nl, lead, k))
				r2_fx_setbit(yb, t, (int64_t)(nf * 32 - k));
		/* ln 2 = 2 atanh(1/3), ln 1.25 = 2 atanh(1/9) */
		memset(z, 0, sizeof(z[0]) * t);
		z[nf] = 1;
		r2_fx_divsmall(z, t, 3);
		r2_fx_atanh(ln2, z, t, nf);
		r2_fx_shl1(ln2, t);
		memset(z, 0, sizeof(z[0]) * t);
		z[nf] = 1;
		r2_fx_divsmall(z, t, 9);
		r2_fx_atanh(l125, z, t, nf);
		r2_fx_shl1(l125, t);
		r2_fx_ln(lyb, yb, t, nf);
		r2_fx_ln(lyd, yd, t, nf);
		/* ln|bin| - ln dec = c2 ln 2 + cL ln 1.25 + ln yb - ln yd */
		q = xe - (int64_t)K + 1;
		c2 = msb - ((int64_t)bl - 1) - 3 * q;
		cL = -q;
		memset(pos, 0, sizeof(pos[0]) * t);
		memset(ngv, 0, sizeof(ngv[0]) * t);
		r2_fx_term(pos, ngv, ln2, t, c2);
		r2_fx_term(pos, ngv, l125, t, cL);
		r2_fx_add(pos, lyb, t);
		r2_fx_add(ngv, lyd, t);
		/* the error: 2^14 ulps per logarithm and coefficient */
		es = (uint64_t)(c2 < 0 ? -c2 : c2) + (uint64_t)(cL < 0 ? -cL : cL)
		     + 8;
		memset(eps, 0, sizeof(eps[0]) * t);
		eps[0] = (uint32_t)(es & 0xFFFFFFFFu);
		eps[1] = (uint32_t)(es >> 32);
		for(dn = 0; dn < 14; dn++) r2_fx_shl1(eps, t);
		cmp = r2_fx_cmp(pos, ngv, t);
		if(cmp >= 0) r2_fx_sub(pos, ngv, t);
		else r2_fx_sub(ngv, pos, t);
		if(r2_fx_cmp(cmp >= 0 ? pos : ngv, eps, t) > 0)
			r = cmp >= 0 ? 1 : -1;
	}
	return r;
}

/*
 * The binary value bin against the decimal number digits[0..nd) x 10^(ex -
 * nd + 1), both unsigned: <0, 0, >0 as |bin| is below, equal to or above
 * it, or 2 if the sizes are beyond the cap (see above) and the logarithms do
 * not tell them apart.
 */
static int
r2_cmp_bin_dec_mag(const r2_t *bin, const char *digits, int nd,
                      const char *ex) {
	int neg, lead = 0, r = 2;
	int64_t msb, E, X, s;
	const uint8_t *np;
	size_t nl, i, capl, capr, lenl, lenr, k;
	double lb, ld, margin;
	uint32_t *L = NULL, *R = NULL, *T = NULL;

	if(!r2_parts(bin, &neg, &msb, &np, &nl, &lead)) return 2;
	/* A rigorous estimate first: 2^msb <= |bin| < 2^(msb+1), 10^ex <= dec < 10^(ex+1) */
	lb = (double)msb * 0.30102999566398120;
	ld = strtod(ex, NULL);
	if(ld - ld != 0.0) return ex[0] == '-' ? 1 : -1;
	margin = 1.0 + 1e-13 * (fabs(lb) + fabs(ld));
	if(lb > ld + 1.0 + margin) return 1;
	if(lb + 0.31 + margin < ld) return -1;
	/* close: exactly */
	{
		int64_t xe;
		if(!r2_ex_i64(ex, &xe)) return 2;
		X = xe - ((int64_t)nd - 1);
	}
	if(X > R2_EXACT_MAX || X < -R2_EXACT_MAX || nd > R2_EXACT_MAX
	   || nl > 1000000)
		return r2_cmp_bin_dec_prec(bin, digits, nd, ex);
	E = msb - ((int64_t)nl * 8 - lead - 1);
	if(E > 4 * R2_EXACT_MAX || E < -4 * R2_EXACT_MAX)
		return r2_cmp_bin_dec_prec(bin, digits, nd, ex);
	s = E - X;
	if(s > 1000000 || s < -1000000)
		return r2_cmp_bin_dec_prec(bin, digits, nd, ex);
	capl = (nl + 3) / 4 + (size_t)(s > 0 ? s : 0) / 32
	       + (size_t)(X < 0 ? -X : 0) * 3 / 32 + 8;
	capr = (size_t)nd / 9 + 2 + (size_t)(X > 0 ? X : 0) * 3 / 32
	       + (size_t)(s < 0 ? -s : 0) / 32 + 8;
	L = (uint32_t *)calloc(capl + capr, sizeof(uint32_t));
	T = (uint32_t *)calloc(capl + capr, sizeof(uint32_t));
	if(!L || !T) goto done;
	R = L + capl;
	/* N: big-endian octets to limbs */
	lenl = 0;
	for(i = 0; i < nl; i++)
		lenl = r2_big_muladd(L, lenl, 256, np[i]);
	/* D */
	lenr = 0;
	for(k = 0; k < (size_t)nd;) {
		uint32_t chunk = 0, mul = 1;
		size_t j;
		for(j = 0; j < 9 && k < (size_t)nd; j++, k++) {
			chunk = chunk * 10 + (uint32_t)(digits[k] - '0');
			mul *= 10;
		}
		lenr = r2_big_muladd(R, lenr, mul, chunk);
	}
	if(X < 0) lenl = r2_big_mul5pow(L, lenl, -X);
	else lenr = r2_big_mul5pow(R, lenr, X);
	if(s > 0) {
		/* the scaled copy needs more room than L has: T is that large */
		lenl = r2_big_shl(L, lenl, s, T);
		r = r2_big_cmp(T, lenl, R, lenr);
	} else if(s < 0) {
		lenr = r2_big_shl(R, lenr, -s, T);
		r = r2_big_cmp(L, lenl, T, lenr);
	} else {
		r = r2_big_cmp(L, lenl, R, lenr);
	}
done:
	if(L) free(L);
	if(T) free(T);
	return r;
}


/* ---- the values: M as digits, E as an integer --------------------------- */

/* -1, 0, 1 as the signed integer text m is negative, zero or positive; 2 if no integer. */
static int
r2_sign(const char *m) {
    int neg = (*m == '-'), nz = 0;
    const char *p = m + neg;

    if(!*p) return 2;
    for(; *p; p++) {
        if(*p < '0' || *p > '9') return 2;
        if(*p != '0') nz = 1;
    }
    return nz ? (neg ? -1 : 1) : 0;
}

/*
 * M x 2^E as bits: the octets of |M| (malloc'ed in *buf) and the parts. 1, or
 * 0 for zero, no integer, |E| beyond 2^61 or no memory.
 */
static int
r2_make(const char *mtxt, long long e, r2_t *r, uint8_t **buf) {
    int neg = (*mtxt == '-');
    const char *d = mtxt + neg, *p;
    size_t nd, cap, len = 0, nb, i, k;
    uint32_t *limb;
    uint8_t *o;

    *buf = NULL;
    if(r2_sign(mtxt) == 2 || r2_sign(mtxt) == 0) return 0;
    if(e > R2_MAXEXP || e < -R2_MAXEXP) return 0;
    while(*d == '0') d++;
    nd = strlen(d);
    cap = nd / 9 + 3;
    limb = calloc(cap, sizeof(*limb));
    if(!limb) return 0;
    for(p = d; *p; ) {
        uint32_t chunk = 0, mul = 1;
        int j;
        for(j = 0; j < 9 && *p; j++, p++) {
            chunk = chunk * 10 + (uint32_t)(*p - '0');
            mul *= 10;
        }
        len = r2_big_muladd(limb, len, mul, chunk);
    }
    while(len && limb[len - 1] == 0) len--;
    o = malloc(len * 4 + 1);
    if(!o) { free(limb); return 0; }
    nb = 0;
    for(i = len; i > 0; i--)
        for(k = 4; k > 0; k--) {
            uint8_t b = (uint8_t)((limb[i - 1] >> (8 * (k - 1))) & 0xff);
            if(nb || b) o[nb++] = b;
        }
    free(limb);
    if(!nb) { free(o); return 0; }
    r->neg = neg;
    r->np = o;
    r->nl = nb;
    for(r->lead = 0; !((o[0] << r->lead) & 0x80); r->lead++) ;
    r->msb = (int64_t)e + (int64_t)nb * 8 - r->lead - 1;
    *buf = o;
    return 1;
}

/* A finite non-zero double as bits (buf holds 8 octets). */
static void
r2_from_double(double d, uint8_t *buf, r2_t *r) {
    int x, i;
    double f = frexp(d < 0 ? -d : d, &x);
    uint64_t u = (uint64_t)ldexp(f, 53);
    size_t nb = 0;

    for(i = 7; i >= 0; i--) {
        uint8_t b = (uint8_t)((u >> (8 * i)) & 0xff);
        if(nb || b) buf[nb++] = b;
    }
    r->neg = d < 0;
    r->np = buf;
    r->nl = nb;
    for(r->lead = 0; !((buf[0] << r->lead) & 0x80); r->lead++) ;
    r->msb = (int64_t)(x - 53) + (int64_t)nb * 8 - r->lead - 1;
}

int
asn1p_real2_exponent_ok(long long e) {
    return e <= R2_MAXEXP && e >= -R2_MAXEXP;
}

int
asn1p_real2_cmp(const char *m1, long long e1, const char *m2, long long e2) {
    int s1 = r2_sign(m1), s2 = r2_sign(m2), r = 2;
    r2_t a, b;
    uint8_t *ba = NULL, *bb = NULL;

    if(s1 == 2 || s2 == 2) return 2;
    if(s1 != s2) return s1 < s2 ? -1 : 1;
    if(s1 == 0) return 0;
    if(r2_make(m1, e1, &a, &ba) && r2_make(m2, e2, &b, &bb))
        r = r2_cmp_binary(&a, &b);
    free(ba);
    free(bb);
    return r;
}

int
asn1p_real2_cmp_double(const char *mtxt, long long e, double d) {
    int s = r2_sign(mtxt), r = 2;
    r2_t a, b;
    uint8_t *ba = NULL, bb[8];

    if(s == 2 || d != d) return 2;
    if(d - d != 0.0) return d > 0 ? -1 : 1;	/* below +infinity, above -infinity */
    if(d == 0.0) return s;
    if(s == 0) return d > 0 ? -1 : 1;
    if(r2_make(mtxt, e, &a, &ba)) {
        r2_from_double(d, bb, &b);
        r = r2_cmp_binary(&a, &b);
    }
    free(ba);
    return r;
}

int
asn1p_real2_cmp_dec(const char *mtxt, long long e, const char *dtext) {
    int s = r2_sign(mtxt), sd, dneg = 0, r = 2;
    char *dg = NULL, *ex = NULL;
    size_t nd = 0;
    r2_t a;
    uint8_t *ba = NULL;

    if(s == 2) return 2;
    if(!asn1p_value_real_split(dtext, strlen(dtext), &dneg, &dg, &nd, &ex))
        return 2;
    sd = !nd ? 0 : dneg ? -1 : 1;
    if(s != sd) r = s < sd ? -1 : 1;
    else if(s == 0) r = 0;
    else if(r2_make(mtxt, e, &a, &ba)) {
        int m = r2_cmp_bin_dec_mag(&a, dg, (int)nd, ex);
        r = m == 2 ? 2 : (s > 0 ? m : -m);
        if(r != 2) r = r < 0 ? -1 : r > 0;
    }
    free(ba);
    free(dg);
    free(ex);
    return r;
}

/*
 * The double next to M x 2^E: 0 and it (rounded to nearest) if it is within
 * a double, 1 and DBL_MAX of its sign if it is beyond the largest double (the
 * range where a decimal text reads as infinity), -1 and the smallest
 * non-zero double of its sign if it is not zero but a double reads it as zero;
 * 2 if M is no integer or E is beyond 2^61. Zero is 0 and 0.0.
 */
int
asn1p_real2_to_double(const char *mtxt, long long e, double *out) {
    int s = r2_sign(mtxt);
    r2_t a, c;
    uint8_t *ba = NULL, *bc = NULL;
    int r = 0;
    uint64_t u = 0;
    size_t i;
    double x;

    *out = 0.0;
    if(s == 2) return 2;
    if(s == 0) return 0;
    if(!r2_make(mtxt, e, &a, &ba)) return 2;
    if(a.msb >= 1024) r = 1;
    else if(a.msb == 1023) {
        /* 2^1024 - 2^970 reads as infinity (round half to even) */
        if(r2_make("18014398509481983", 970, &c, &bc)) {
            a.neg = 0;
            if(r2_cmp_binary(&a, &c) >= 0) r = 1;
            a.neg = s < 0;
        }
        free(bc);
    } else if(a.msb < -1075) r = -1;
    else if(a.msb == -1075) {
        /* 2^-1075 reads as zero (half the smallest subnormal) */
        if(r2_make("1", -1075, &c, &bc)) {
            a.neg = 0;
            if(r2_cmp_binary(&a, &c) <= 0) r = -1;
            a.neg = s < 0;
        }
        free(bc);
    }
    if(r > 0) *out = s < 0 ? -DBL_MAX : DBL_MAX;
    else if(r < 0) *out = s < 0 ? -4.9406564584124654e-324 : 4.9406564584124654e-324;
    else {
        for(i = 0; i < 64; i++) u = (u << 1) | (uint64_t)r2_bit(a.np, a.nl, a.lead, i);
        x = ldexp((double)u, (int)(a.msb - 63));
        if(x - x != 0.0) x = DBL_MAX;
        *out = s < 0 ? -x : x;
    }
    free(ba);
    return r;
}

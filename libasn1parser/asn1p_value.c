#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "asn1parser.h"
#include "asn1p_expr.h"
#include <float.h>
#include <math.h>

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

/*
 * The exact decimal text M x 2^E of a base 2 REAL value, "digitsE-n" (M a
 * signed integer written in decimal): for E >= 0 the digits of the integer
 * and E0, for E < 0 the digits of M x 5^-E and E-n, since M x 2^E =
 * M x 5^-E / 10^-E. NULL if |E| > 40000 (the text would have some thousand
 * digits) or out of memory. The caller frees the text.
 */
char *
asn1p_real_base2_text(const char *mtxt, long long e) {
    uint32_t *limb;
    size_t nl = 0, cap, nd, k, i;
    int neg = (*mtxt == '-');
    const char *d = mtxt + neg;
    long long left;
    unsigned base = e < 0 ? 5u : 2u;
    char *out, *o;

    if(e > 40000 || e < -40000) return NULL;
    nd = strlen(d);
    cap = nd / 9 + 2 + (size_t)((e < 0 ? -e : e) * (e < 0 ? 0.7 : 0.31)) / 9 + 8;
    limb = calloc(cap, sizeof(*limb));
    if(!limb) return NULL;
    /* the mantissa, nine digits to a limb, least significant first */
    for(k = nd; k > 0; ) {
        size_t from = k >= 9 ? k - 9 : 0;
        uint32_t v = 0;
        for(i = from; i < k; i++) v = v * 10 + (uint32_t)(d[i] - '0');
        limb[nl++] = v;
        k = from;
    }
    left = e < 0 ? -e : e;
    while(left > 0) {
        /* a factor below 2^24, so that limb x factor + carry fits 64 bits */
        uint64_t f = 1, carry = 0;
        int t;
        for(t = 0; t < 24 && left > 0; ) {
            if(f * base >= ((uint64_t)1 << 24)) break;
            f *= base; left--; t++;
        }
        for(i = 0; i < nl; i++) {
            uint64_t v = (uint64_t)limb[i] * f + carry;
            limb[i] = (uint32_t)(v % 1000000000u);
            carry = v / 1000000000u;
        }
        while(carry) {
            if(nl >= cap) { free(limb); return NULL; }
            limb[nl++] = (uint32_t)(carry % 1000000000u);
            carry /= 1000000000u;
        }
    }
    while(nl > 1 && limb[nl - 1] == 0) nl--;
    out = malloc(nl * 9 + 40);
    if(!out) { free(limb); return NULL; }
    o = out;
    if(neg) *o++ = '-';
    o += sprintf(o, "%u", (unsigned)limb[nl - 1]);
    for(i = nl - 1; i-- > 0; ) o += sprintf(o, "%09u", (unsigned)limb[i]);
    sprintf(o, "E%lld", e < 0 ? e : 0LL);
    free(limb);
    return out;
}

int
asn1p_value_real_beyond(const asn1p_value_t *v) {
    double c;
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


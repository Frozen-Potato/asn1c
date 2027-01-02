#include "asn1fix_pattern.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    const char *p;
    size_t len;
    size_t pos;
    int unknown;
    int err;
} pat_cur_t;

static uint32_t
read_utf8(const uint8_t *s, size_t len, size_t *pos) {
    uint8_t b0 = s[(*pos)++];
    if(b0 < 0x80u) return b0;
    if((b0 & 0xE0u) == 0xC0u && *pos < len) {
        uint8_t b1 = s[(*pos)++];
        return ((uint32_t)(b0 & 0x1Fu) << 6) | (b1 & 0x3Fu);
    }
    if((b0 & 0xF0u) == 0xE0u && *pos + 1 < len) {
        uint8_t b1 = s[(*pos)++];
        uint8_t b2 = s[(*pos)++];
        return ((uint32_t)(b0 & 0x0Fu) << 12) | ((uint32_t)(b1 & 0x3Fu) << 6)
             | (b2 & 0x3Fu);
    }
    if((b0 & 0xF8u) == 0xF0u && *pos + 2 < len) {
        uint8_t b1 = s[(*pos)++];
        uint8_t b2 = s[(*pos)++];
        uint8_t b3 = s[(*pos)++];
        return ((uint32_t)(b0 & 0x07u) << 18) | ((uint32_t)(b1 & 0x3Fu) << 12)
             | ((uint32_t)(b2 & 0x3Fu) << 6) | (b3 & 0x3Fu);
    }
    return b0;
}

static uint32_t
pat_next_cp(pat_cur_t *c) {
    return read_utf8((const uint8_t *)c->p, c->len, &c->pos);
}

/* the newline and white-space characters of X.680 12.1.6 */
static int
is_newline(uint32_t cp) {
    return cp == '\n' || cp == '\r' || cp == 0x0Bu || cp == 0x0Cu;
}

static int
is_space(uint32_t cp) {
    return cp == ' ' || cp == '\t' || cp == 0xA0u || is_newline(cp);
}

static int
is_word(uint32_t cp) {
    return (cp >= '0' && cp <= '9') || (cp >= 'A' && cp <= 'Z')
        || (cp >= 'a' && cp <= 'z');
}

static int
parse_uint(pat_cur_t *c, unsigned *out) {
    unsigned v = 0;
    int any = 0;
    while(c->pos < c->len && c->p[c->pos] >= '0' && c->p[c->pos] <= '9') {
        unsigned d = (unsigned)(c->p[c->pos++] - '0');
        if(v > (UINT_MAX - d) / 10) return -1;
        v = v * 10 + d;
        any = 1;
    }
    if(!any) return -1;
    *out = v;
    return 0;
}

static void
skip_ws(pat_cur_t *c) {
    while(c->pos < c->len && (c->p[c->pos] == ' ' || c->p[c->pos] == '\t'))
        c->pos++;
}

static int
parse_quadruple(pat_cur_t *c, uint32_t *cp_out) {
    unsigned g, pl, r, cell;
    if(c->pos >= c->len || c->p[c->pos] != '{') return -1;
    c->pos++;
    skip_ws(c);
    if(parse_uint(c, &g)) return -1;
    skip_ws(c);
    if(c->pos >= c->len || c->p[c->pos++] != ',') return -1;
    skip_ws(c);
    if(parse_uint(c, &pl)) return -1;
    skip_ws(c);
    if(c->pos >= c->len || c->p[c->pos++] != ',') return -1;
    skip_ws(c);
    if(parse_uint(c, &r)) return -1;
    skip_ws(c);
    if(c->pos >= c->len || c->p[c->pos++] != ',') return -1;
    skip_ws(c);
    if(parse_uint(c, &cell)) return -1;
    skip_ws(c);
    if(c->pos >= c->len || c->p[c->pos++] != '}') return -1;
    if(g >= 128 || pl >= 256 || r >= 256 || cell >= 256) return -1;
    uint32_t cp = (g << 24) | (pl << 16) | (r << 8) | cell;
    if(cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu)) return -1;
    *cp_out = cp;
    return 0;
}

static int
skip_named_char(pat_cur_t *c) {
    if(c->pos >= c->len || c->p[c->pos] != '{') return -1;
    c->pos++;
    if(c->pos >= c->len || c->p[c->pos] == '}') return -1;
    while(c->pos < c->len && c->p[c->pos] != '}') c->pos++;
    if(c->pos >= c->len) return -1;
    c->pos++;
    c->unknown = 1;
    return 0;
}

/* Match a single character class [...] starting just after '['. */
static int
match_charclass(pat_cur_t *c, uint32_t cp, int check_only) {
    int neg = 0, matched = 0, first = 1;
    if(c->pos < c->len && c->p[c->pos] == '^') {
        neg = 1;
        c->pos++;
    }
    while(c->pos < c->len) {
        if(!first && c->p[c->pos] == ']') {
            c->pos++;
            return check_only ? 1 : (neg ? !matched : matched);
        }
        first = 0;
        uint32_t lo = 0;
        int is_shorthand = 0;
        if(c->p[c->pos] == '\\') {
            c->pos++;
            if(c->pos >= c->len) { c->err = 1; return 0; }
            char esc = c->p[c->pos++];
            if(esc == 'N') {
                if(skip_named_char(c)) { c->err = 1; return 0; }
                is_shorthand = 1;
            } else if(esc == 'd') {
                if(cp >= '0' && cp <= '9') matched = 1;
                is_shorthand = 1;
            } else if(esc == 'w') {
                if(is_word(cp)) matched = 1;
                is_shorthand = 1;
            } else if(esc == 's') {
                if(is_space(cp)) matched = 1;
                is_shorthand = 1;
            } else if(esc == 't') {
                lo = '\t';
            } else if(esc == 'r') {
                lo = '\r';
            } else if(esc == 'n') {
                if(is_newline(cp)) matched = 1;
                is_shorthand = 1;
            } else {
                c->pos--;
                lo = pat_next_cp(c);
            }
        } else if(c->p[c->pos] == '{') {
            if(parse_quadruple(c, &lo)) { c->err = 1; return 0; }
        } else {
            lo = pat_next_cp(c);
        }

        if(!is_shorthand) {
            if(c->pos + 1 < c->len && c->p[c->pos] == '-'
               && c->p[c->pos + 1] != ']') {
                uint32_t hi = 0;
                c->pos++; /* skip '-' */
                if(c->p[c->pos] == '\\') {
                    c->pos++;
                    if(c->pos >= c->len) { c->err = 1; return 0; }
                    char esc = c->p[c->pos++];
                    if(esc == 't') hi = '\t';
                    else if(esc == 'r') hi = '\r';
                    else if(esc == 'n') hi = '\n';
                    else { c->pos--; hi = pat_next_cp(c); }
                } else if(c->p[c->pos] == '{') {
                    if(parse_quadruple(c, &hi)) { c->err = 1; return 0; }
                } else {
                    hi = pat_next_cp(c);
                }
                if(lo > hi) { c->err = 1; return 0; }
                if(!check_only && cp >= lo && cp <= hi) matched = 1;
            } else {
                if(!check_only && cp == lo) matched = 1;
            }
        }
    }
    c->err = 1;
    return 0;
}

static int
parse_quantifier(pat_cur_t *c, unsigned *min_out, unsigned *max_out) {
    if(c->pos >= c->len) return 0;
    char ch = c->p[c->pos];
    if(ch == '?') { c->pos++; *min_out = 0; *max_out = 1; return 1; }
    if(ch == '*') { c->pos++; *min_out = 0; *max_out = UINT_MAX; return 1; }
    if(ch == '+') { c->pos++; *min_out = 1; *max_out = UINT_MAX; return 1; }
    if(ch != '#') return 0;
    c->pos++;
    if(c->pos >= c->len) { c->err = 1; return -1; }
    if(c->p[c->pos] >= '0' && c->p[c->pos] <= '9') {
        *min_out = *max_out = (unsigned)(c->p[c->pos++] - '0');
        return 1;
    }
    if(c->p[c->pos] != '(') { c->err = 1; return -1; }
    c->pos++;
    if(c->pos < c->len && c->p[c->pos] == ',') {
        *min_out = 0;
    } else if(parse_uint(c, min_out)) {
        c->err = 1;
        return -1;
    }
    if(c->pos < c->len && c->p[c->pos] == ')') {
        c->pos++;
        *max_out = *min_out;
        return 1;
    }
    if(c->pos >= c->len || c->p[c->pos] != ',') { c->err = 1; return -1; }
    c->pos++;
    if(c->pos < c->len && c->p[c->pos] == ')') {
        c->pos++;
        *max_out = UINT_MAX;
        return 1;
    }
    if(parse_uint(c, max_out) || c->pos >= c->len || c->p[c->pos] != ')'
       || *min_out > *max_out) {
        c->err = 1;
        return -1;
    }
    c->pos++;
    return 1;
}

typedef struct {
    const char *pat;
    size_t plen;
    const uint32_t *cps;
    size_t clen;
    size_t steps;
    int unknown;
    int err;
} match_ctx_t;

static int match_alt(match_ctx_t *ctx, size_t pstart, size_t pend,
                     size_t spos, int depth, size_t *end_pos);

static size_t
find_group_end(const char *p, size_t pos, size_t pend, int *err) {
    int depth = 1;
    while(pos < pend) {
        char ch = p[pos++];
        if(ch == '\\') {
            if(pos >= pend) { *err = 1; return pend; }
            pos++;
        } else if(ch == '[') {
            int first = 1;
            if(pos < pend && p[pos] == '^') pos++;
            while(pos < pend) {
                if(!first && p[pos] == ']') { pos++; break; }
                first = 0;
                if(p[pos] == '\\' && pos + 1 < pend) pos += 2;
                else pos++;
            }
            if(pos == pend && (pend == 0 || p[pos - 1] != ']')) {
                *err = 1;
                return pend;
            }
        } else if(ch == '(') {
            depth++;
        } else if(ch == ')') {
            if(--depth == 0) return pos - 1;
        }
    }
    *err = 1;
    return pend;
}

static int match_seq_rec(match_ctx_t *ctx, size_t ppos, size_t pend,
                         size_t spos, int depth, size_t *end_pos);

static int
match_atom_once(match_ctx_t *ctx, size_t astart, size_t aend, int is_seq,
                size_t spos, int depth, size_t *out_spos) {
    pat_cur_t c = {ctx->pat, aend, astart, 0, 0};
    if(astart >= aend) { *out_spos = spos; return 1; }
    if(is_seq) {
        return match_seq_rec(ctx, astart, aend, spos, depth + 1, out_spos);
    }
    char ch = ctx->pat[astart];

    if(ch == '(') {
        if(astart + 1 >= aend || ctx->pat[aend - 1] != ')') {
            ctx->err = 1;
            return 0;
        }
        return match_alt(ctx, astart + 1, aend - 1, spos, depth + 1, out_spos);
    }
    if(ch == '\\') {
        c.pos++;
        if(c.pos >= aend) { ctx->err = 1; return 0; }
        char esc = ctx->pat[c.pos++];
        if(esc == 'b') {
            int prev_w = spos > 0 && is_word(ctx->cps[spos - 1]);
            int curr_w = spos < ctx->clen && is_word(ctx->cps[spos]);
            if(prev_w != curr_w) { *out_spos = spos; return 1; }
            return 0;
        }
        if(esc == 'N') {
            if(skip_named_char(&c)) ctx->err = 1;
            ctx->unknown = 1;
            return 0;
        }
        if(spos >= ctx->clen) return 0;
        uint32_t cp = ctx->cps[spos];
        int ok = 0;
        if(esc == 'd') ok = (cp >= '0' && cp <= '9');
        else if(esc == 'w') ok = is_word(cp);
        else if(esc == 's') ok = is_space(cp);
        else if(esc == 't') ok = (cp == '\t');
        else if(esc == 'r') ok = (cp == '\r');
        else if(esc == 'n') ok = is_newline(cp);
        else {
            c.pos--;
            ok = (cp == pat_next_cp(&c));
        }
        if(ok) { *out_spos = spos + 1; return 1; }
        return 0;
    }
    if(spos >= ctx->clen) return 0;
    uint32_t cp = ctx->cps[spos];
    if(ch == '.') {
        if(!is_newline(cp)) { *out_spos = spos + 1; return 1; }
        return 0;
    }
    if(ch == '[') {
        c.pos++;
        int ok = match_charclass(&c, cp, 0);
        if(c.unknown) ctx->unknown = 1;
        if(c.err) { ctx->err = 1; return 0; }
        if(ok) { *out_spos = spos + 1; return 1; }
        return 0;
    }
    if(ch == '{') {
        uint32_t qcp = 0;
        if(parse_quadruple(&c, &qcp)) { ctx->err = 1; return 0; }
        if(cp == qcp) { *out_spos = spos + 1; return 1; }
        return 0;
    }
    if(cp == pat_next_cp(&c)) { *out_spos = spos + 1; return 1; }
    return 0;
}

static int
match_rep(match_ctx_t *ctx, size_t astart, size_t aend, int is_seq,
          unsigned min_r, unsigned max_r, unsigned count,
          size_t next_ppos, size_t pend, size_t spos, int depth,
          size_t *end_pos) {
    if(++ctx->steps > 100000 || depth > 64) {
        ctx->unknown = 1;
        return 0;
    }
    if(count < max_r) {
        size_t nspos = spos;
        if(match_atom_once(ctx, astart, aend, is_seq, spos, depth, &nspos)) {
            /* Guard against zero-width infinite loop on \b* etc. */
            if(nspos == spos && count >= min_r) {
                return match_seq_rec(ctx, next_ppos, pend, spos, depth, end_pos);
            }
            if(match_rep(ctx, astart, aend, is_seq, min_r, max_r, count + 1,
                         next_ppos, pend, nspos, depth, end_pos))
                return 1;
        }
        if(ctx->err || ctx->unknown) return 0;
    }
    if(count >= min_r)
        return match_seq_rec(ctx, next_ppos, pend, spos, depth, end_pos);
    return 0;
}

static int
match_seq_rec(match_ctx_t *ctx, size_t ppos, size_t pend,
              size_t spos, int depth, size_t *end_pos) {
    if(++ctx->steps > 100000 || depth > 64) {
        ctx->unknown = 1;
        return 0;
    }
    if(ppos >= pend) {
        if(end_pos) { *end_pos = spos; return 1; }
        return spos == ctx->clen;
    }

    size_t astart = ppos, aend;
    char ch = ctx->pat[ppos];
    if(ch == '*' || ch == '+' || ch == '?' || ch == '#' || ch == ')') {
        ctx->err = 1;
        return 0;
    }
    if(ch == '(') {
        size_t gend = find_group_end(ctx->pat, ppos + 1, pend, &ctx->err);
        if(ctx->err) { ctx->err = 1; return 0; }
        aend = gend + 1;
    } else if(ch == '\\') {
        pat_cur_t c = {ctx->pat, pend, ppos + 1, 0, 0};
        if(c.pos >= pend) { ctx->err = 1; return 0; }
        if(ctx->pat[c.pos] == 'N') {
            c.pos++;
            if(skip_named_char(&c)) { ctx->err = 1; return 0; }
            ctx->unknown = 1;
            return 0;
        }
        pat_next_cp(&c);
        aend = c.pos;
    } else if(ch == '[') {
        pat_cur_t c = {ctx->pat, pend, ppos + 1, 0, 0};
        match_charclass(&c, 0, 1);
        if(c.unknown) ctx->unknown = 1;
        if(c.err) { ctx->err = 1; return 0; }
        aend = c.pos;
    } else if(ch == '{') {
        pat_cur_t c = {ctx->pat, pend, ppos, 0, 0};
        uint32_t qcp;
        if(parse_quadruple(&c, &qcp)) { ctx->err = 1; return 0; }
        aend = c.pos;
    } else {
        pat_cur_t c = {ctx->pat, pend, ppos, 0, 0};
        pat_next_cp(&c);
        aend = c.pos;
    }

    unsigned min_r = 1, max_r = 1;
    int has_q = 0;
    int is_seq = 0;
    size_t next_ppos = aend;
    for(;;) {
        pat_cur_t qc = {ctx->pat, pend, next_ppos, 0, 0};
        unsigned qmin = 1, qmax = 1;
        int hq = parse_quantifier(&qc, &qmin, &qmax);
        if(hq < 0) { ctx->err = 1; return 0; }
        if(!hq) break;
        if(has_q) {
            aend = next_ppos;
            is_seq = 1;
        }
        has_q = 1;
        min_r = qmin;
        max_r = qmax;
        next_ppos = qc.pos;
    }

    if(has_q) {
        return match_rep(ctx, astart, aend, is_seq, min_r, max_r, 0,
                         next_ppos, pend, spos, depth, end_pos);
    }
    size_t nspos = spos;
    if(!match_atom_once(ctx, astart, aend, 0, spos, depth, &nspos))
        return 0;
    if(ctx->err || ctx->unknown) return 0;
    return match_seq_rec(ctx, next_ppos, pend, nspos, depth, end_pos);
}

static int
match_alt(match_ctx_t *ctx, size_t pstart, size_t pend,
          size_t spos, int depth, size_t *end_pos) {
    if(pstart >= pend) {
        if(end_pos) { *end_pos = spos; return 1; }
        return spos == ctx->clen;
    }
    size_t bstart = pstart, i = pstart;
    int pdepth = 0;
    while(i <= pend) {
        int at_end = (i == pend);
        int is_bar = (!at_end && pdepth == 0 && ctx->pat[i] == '|');
        if(at_end || is_bar) {
            if(match_seq_rec(ctx, bstart, i, spos, depth, end_pos))
                return 1;
            if(ctx->err || ctx->unknown) return 0;
            bstart = i + 1;
        } else if(ctx->pat[i] == '\\') {
            i++;
            if(i >= pend) { ctx->err = 1; return 0; }
        } else if(ctx->pat[i] == '[') {
            i++;
            int first = 1;
            if(i < pend && ctx->pat[i] == '^') i++;
            while(i < pend) {
                if(!first && ctx->pat[i] == ']') break;
                first = 0;
                if(ctx->pat[i] == '\\' && i + 1 < pend) i += 2;
                else i++;
            }
            if(i >= pend) { ctx->err = 1; return 0; }
        } else if(ctx->pat[i] == '(') {
            pdepth++;
        } else if(ctx->pat[i] == ')') {
            if(pdepth == 0) { ctx->err = 1; return 0; }
            pdepth--;
        }
        i++;
    }
    return 0;
}

static int
validate_range(const char *pat, size_t start, size_t end, int *unknown) {
    if(start >= end) return 0;
    size_t bstart = start, i = start;
    int pdepth = 0;
    while(i <= end) {
        int at_end = (i == end);
        int is_bar = (!at_end && pdepth == 0 && pat[i] == '|');
        if(at_end || is_bar) {
            size_t p = bstart;
            while(p < i) {
                char ch = pat[p];
                if(ch == '*' || ch == '+' || ch == '?' || ch == '#'
                   || ch == ')')
                    return -1;
                if(ch == '(') {
                    int err = 0;
                    size_t gend = find_group_end(pat, p + 1, i, &err);
                    if(err) return -1;
                    if(validate_range(pat, p + 1, gend, unknown)) return -1;
                    p = gend + 1;
                } else if(ch == '\\') {
                    pat_cur_t c = {pat, i, p + 1, 0, 0};
                    if(c.pos >= i) return -1;
                    if(pat[c.pos] == 'N') {
                        c.pos++;
                        if(skip_named_char(&c)) return -1;
                        *unknown = 1;
                    } else {
                        pat_next_cp(&c);
                    }
                    p = c.pos;
                } else if(ch == '[') {
                    pat_cur_t c = {pat, i, p + 1, 0, 0};
                    match_charclass(&c, 0, 1);
                    if(c.unknown) *unknown = 1;
                    if(c.err) return -1;
                    p = c.pos;
                } else if(ch == '{') {
                    pat_cur_t c = {pat, i, p, 0, 0};
                    uint32_t qcp;
                    if(parse_quadruple(&c, &qcp)) return -1;
                    p = c.pos;
                } else {
                    pat_cur_t c = {pat, i, p, 0, 0};
                    pat_next_cp(&c);
                    p = c.pos;
                }
                for(;;) {
                    pat_cur_t qc = {pat, i, p, 0, 0};
                    unsigned min_r, max_r;
                    int hq = parse_quantifier(&qc, &min_r, &max_r);
                    if(hq < 0) return -1;
                    if(!hq) break;
                    p = qc.pos;
                }
            }
            bstart = i + 1;
        } else if(pat[i] == '\\') {
            i++;
            if(i >= end) return -1;
        } else if(pat[i] == '[') {
            i++;
            int first = 1;
            if(i < end && pat[i] == '^') i++;
            while(i < end) {
                if(!first && pat[i] == ']') break;
                first = 0;
                if(pat[i] == '\\' && i + 1 < end) i += 2;
                else i++;
            }
            if(i >= end) return -1;
        } else if(pat[i] == '(') {
            pdepth++;
        } else if(pat[i] == ')') {
            if(pdepth == 0) return -1;
            pdepth--;
        }
        i++;
    }
    return 0;
}

int
asn1f_pattern_validate(const char *pat, size_t plen) {
    int unknown = 0;
    if(!pat) return -1;
    if(plen == 0) return 0;
    return validate_range(pat, 0, plen, &unknown);
}

int
asn1f_pattern_match(const char *pat, size_t plen,
                    const uint8_t *str, size_t slen, int wide) {
    int unknown = 0;
    if(!pat || (!str && slen)) return -1;
    if(plen == 0) return slen == 0 ? 1 : 0;
    if(validate_range(pat, 0, plen, &unknown)) return -1;
    if(unknown) return -1;

    uint32_t *cps = malloc((slen ? slen : 1) * sizeof(*cps));
    if(!cps) return -1;
    size_t clen = 0, i = 0;
    if(wide) {
        while(i < slen) cps[clen++] = read_utf8(str, slen, &i);
    } else {
        while(i < slen) cps[clen++] = str[i++];
    }

    match_ctx_t ctx = {pat, plen, cps, clen, 0, 0, 0};
    int ok = match_alt(&ctx, 0, plen, 0, 0, NULL);
    free(cps);
    if(ctx.err || ctx.unknown) return -1;
    return ok ? 1 : 0;
}

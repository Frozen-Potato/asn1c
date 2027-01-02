/*
 * ASN.1 regular expressions (X.680 Annex A).
 * The expression becomes an automaton whose states are followed all at the
 * same time (Thompson's construction), so there is no backtracking and the
 * stack does not grow with the string.
 * Redistribution and modifications are permitted subject to BSD license.
 */
#ifndef ASN_PATTERN_HOST    /* asn1c itself has its own allocator */
#include <asn_internal.h>
#endif
#include "asn_pattern.h"

#define PM_STATES 10000    /* repetitions are written out */
#define PM_NESTING 50      /* of parentheses */

enum pm_kind { PM_EPS, PM_CHAR, PM_BOUND, PM_MATCH };

typedef struct {
    int kind;
    int out;     /* next state, or -1 */
    int out2;    /* PM_EPS: a second one, or -1 */
    size_t atom; /* PM_CHAR: where the expression of the character is */
} pm_state_t;

typedef struct {
    const unsigned char *pat;
    size_t size;
    size_t pos;
    pm_state_t *st;
    int count;
    int room;
    int depth;
    int bad;    /* not decided */
} pm_t;

typedef struct {
    int start;
    int end;    /* a PM_EPS state without a successor yet */
} pm_frag_t;

/* The next character of UTF-8 text, or -1 */
static long
pm_utf8(const unsigned char *s, size_t size, size_t *pos) {
    unsigned long c = s[(*pos)++];
    unsigned long min;
    int more;

    if(c < 0x80) return (long)c;
    if((c & 0xe0) == 0xc0) {
        more = 1, min = 0x80, c &= 0x1f;
    } else if((c & 0xf0) == 0xe0) {
        more = 2, min = 0x800, c &= 0x0f;
    } else if((c & 0xf8) == 0xf0) {
        more = 3, min = 0x10000, c &= 0x07;
    } else {
        return -1;
    }
    for(; more; more--) {
        if(*pos >= size || (s[*pos] & 0xc0) != 0x80) return -1;
        c = (c << 6) | (s[(*pos)++] & 0x3f);
    }
    return c < min || c > 0x10ffff ? -1 : (long)c;
}

static long
pm_char(pm_t *p, size_t *pos) {
    long c = *pos < p->size ? pm_utf8(p->pat, p->size, pos) : -1;
    if(c < 0) p->bad = 1;
    return c;
}

/* A number, with blanks around it (A.2.1 NOTE 4 has none: lenient) */
static long
pm_number(pm_t *p, size_t *pos) {
    long v = -1;
    while(*pos < p->size && p->pat[*pos] == ' ') (*pos)++;
    for(; *pos < p->size && p->pat[*pos] >= '0' && p->pat[*pos] <= '9';
        (*pos)++) {
        v = (v < 0 ? 0 : v * 10) + (p->pat[*pos] - '0');
        if(v > PM_STATES) v = PM_STATES;
    }
    while(*pos < p->size && p->pat[*pos] == ' ') (*pos)++;
    return v;
}

static int
pm_skip(pm_t *p, size_t *pos, int c) {
    if(*pos < p->size && p->pat[*pos] == c) {
        (*pos)++;
        return 1;
    }
    return 0;
}

/* The newline characters of X.680 12.1.6 */
static int
pm_newline(long c) {
    return c >= 10 && c <= 13;
}

static int
pm_digit(long c) {
    return c >= '0' && c <= '9';
}

static int
pm_word(long c) {
    return pm_digit(c) || (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
}

/*
 * One character of the expression: itself, {g,p,r,c} (A.2.3) or an escape.
 * Returns the character, or -2 for a set, of which `*in` tells whether it has
 * `c`.
 */
static long
pm_item(pm_t *p, size_t *pos, long c, int *in) {
    long v = 0;
    int i;

    if(pm_skip(p, pos, '{')) {
        for(i = 0; i < 4; i++) {
            long part = pm_number(p, pos);
            if(part < 0 || part > 255 || !pm_skip(p, pos, i < 3 ? ',' : '}'))
                p->bad = 1;
            v = (v << 8) | (part & 255);
            if(v > 0x10ffff) p->bad = 1;
        }
        return v;
    }
    if(!pm_skip(p, pos, '\\')) return pm_char(p, pos);
    v = pm_char(p, pos);
    switch(v) {
    case 'd':    /* A.2.6 */
        *in = pm_digit(c);
        return -2;
    case 'w':
        *in = pm_word(c);
        return -2;
    case 'n':    /* A.2.7 */
        *in = pm_newline(c);
        return -2;
    case 's':    /* white-space of 12.1.6 */
        *in = pm_newline(c) || c == 9 || c == 32 || c == 160;
        return -2;
    case 't':
        return 9;
    case 'r':
        return 13;
    case 'N':    /* A.2.4: the named sets are not here */
    case 'b':    /* only outside of a list, see pm_atom() */
        p->bad = 1;
    }
    return v;
}

/*
 * The expression of one character at `*pos`: does it match `c`? `*pos` is
 * moved behind it.
 */
static int
pm_one(pm_t *p, size_t *pos, long c) {
    int negated, first, found = 0, in = 0;
    long lo, hi;

    if(pm_skip(p, pos, '.'))    /* A.2.5 */
        return !pm_newline(c);
    if(!pm_skip(p, pos, '[')) {
        lo = pm_item(p, pos, c, &in);
        return lo == -2 ? in : lo == c;
    }
    negated = pm_skip(p, pos, '^');    /* A.2.2 */
    for(first = 1; !p->bad; first = 0) {
        if(!first && pm_skip(p, pos, ']')) return found != negated;
        lo = pm_item(p, pos, c, &in);
        if(lo == -2) {
            found |= in;
            continue;
        }
        hi = lo;
        if(*pos + 1 < p->size && p->pat[*pos] == '-'
           && p->pat[*pos + 1] != ']') {
            (*pos)++;
            hi = pm_item(p, pos, c, &in);
            if(hi < lo) p->bad = 1;
        }
        if(c >= lo && c <= hi) found = 1;
    }
    return 0;
}

/* Room for `more` states: 1, or 0 where this is too large */
static int
pm_room(pm_t *p, int more) {
    if(more > PM_STATES - p->count) {
        p->bad = 1;
        return 0;
    }
    if(more > p->room - p->count) {
        int room = p->count + more + p->room;
        pm_state_t *st = (pm_state_t *)REALLOC(p->st, room * sizeof(st[0]));
        if(!st) {
            p->bad = 1;
            return 0;
        }
        p->st = st;
        p->room = room;
    }
    return 1;
}

/* A new state; state 0 exists, and stands in where there is no room */
static int
pm_state(pm_t *p, int kind, int out, int out2) {
    if(!pm_room(p, 1)) return 0;
    p->st[p->count].kind = kind;
    p->st[p->count].out = out;
    p->st[p->count].out2 = out2;
    p->st[p->count].atom = 0;
    return p->count++;
}

static pm_frag_t
pm_empty(pm_t *p) {
    pm_frag_t f;
    f.start = f.end = pm_state(p, PM_EPS, -1, -1);
    return f;
}

static pm_frag_t pm_alternatives(pm_t *p);

static pm_frag_t
pm_atom(pm_t *p) {
    pm_frag_t f;

    if(pm_skip(p, &p->pos, '(')) {
        /* "()" is not permitted (A.2.12) */
        if(++p->depth > PM_NESTING || p->pos >= p->size || p->pat[p->pos] == ')')
            p->bad = 1;
        if(p->bad) return pm_empty(p);
        f = pm_alternatives(p);
        p->depth--;
        if(!pm_skip(p, &p->pos, ')')) p->bad = 1;
        return f;
    }
    f.end = pm_state(p, PM_EPS, -1, -1);
    if(p->pos + 1 < p->size && p->pat[p->pos] == '\\'
       && p->pat[p->pos + 1] == 'b') {
        p->pos += 2;
        f.start = pm_state(p, PM_BOUND, f.end, -1);
        return f;
    }
    f.start = pm_state(p, PM_CHAR, f.end, -1);
    p->st[f.start].atom = p->pos;
    /* A repetition operator has nothing before it (A.2.10) */
    if(p->pat[p->pos] == '*' || p->pat[p->pos] == '+' || p->pat[p->pos] == '?'
       || p->pat[p->pos] == '#')
        p->bad = 1;
    else
        pm_one(p, &p->pos, -1);
    return f;
}

/* A.2.10: the repetition operator which follows, if one does */
static int
pm_repetition(pm_t *p, long *min, long *max) {
    *min = 0;
    *max = -1;    /* no limit */
    if(pm_skip(p, &p->pos, '*')) return 1;
    if(pm_skip(p, &p->pos, '?')) {
        *max = 1;
        return 1;
    }
    if(pm_skip(p, &p->pos, '+')) {
        *min = 1;
        return 1;
    }
    if(!pm_skip(p, &p->pos, '#')) return 0;
    if(!pm_skip(p, &p->pos, '(')) {    /* one digit */
        if(p->pos < p->size && pm_digit(p->pat[p->pos]))
            *min = *max = p->pat[p->pos++] - '0';
        else
            p->bad = 1;
        return 1;
    }
    *min = pm_number(p, &p->pos);
    if(!pm_skip(p, &p->pos, ',')) {
        *max = *min;
        if(*min < 0) p->bad = 1;
    } else {
        *max = pm_number(p, &p->pos);
        if(*min < 0) *min = 0;
        if(*max >= 0 && *max < *min) p->bad = 1;
    }
    if(!pm_skip(p, &p->pos, ')')) p->bad = 1;
    return 1;
}

/* A copy of the states from `first`, which have no way out of their range */
static pm_frag_t
pm_copy(pm_t *p, pm_frag_t f, int first, int states) {
    int delta = p->count - first;
    int i;

    if(!pm_room(p, states)) return f;
    for(i = first; i < first + states; i++) {
        pm_state_t st = p->st[i];
        if(st.out >= 0) st.out += delta;
        if(st.out2 >= 0) st.out2 += delta;
        p->st[p->count++] = st;
    }
    f.start += delta;
    f.end += delta;
    return f;
}

/* An atom with its repetition */
static pm_frag_t
pm_piece(pm_t *p) {
    pm_frag_t whole, atom, f;
    long min, max, i;
    int first = p->count, states;

    atom = pm_atom(p);
    if(p->bad || !pm_repetition(p, &min, &max)) return atom;
    states = p->count - first;    /* the atom itself stays unused */
    whole = pm_empty(p);
    for(i = 0; !p->bad && (i < min || (max < 0 ? i == min : i < max)); i++) {
        int out;
        f = pm_copy(p, atom, first, states);
        if(p->bad) break;
        if(i < min) {
            p->st[whole.end].out = f.start;
            whole.end = f.end;
            continue;
        }
        /* optional, and with no limit once more as often as wanted */
        out = pm_state(p, PM_EPS, -1, -1);
        p->st[whole.end].out = f.start;
        p->st[whole.end].out2 = out;
        p->st[f.end].out = max < 0 ? whole.end : out;
        whole.end = out;
    }
    if(pm_repetition(p, &min, &max)) p->bad = 1;    /* A.2.10 NOTE */
    return whole;
}

/* A.2.11: repetition, then concatenation, then alternation */
static pm_frag_t
pm_alternatives(pm_t *p) {
    pm_frag_t whole, seq, f;

    whole.start = whole.end = -1;
    do {
        seq = pm_empty(p);
        while(!p->bad && p->pos < p->size && p->pat[p->pos] != '|'
              && p->pat[p->pos] != ')') {
            f = pm_piece(p);
            if(p->bad) break;
            p->st[seq.end].out = f.start;
            seq.end = f.end;
        }
        if(whole.start < 0) {
            whole = seq;
        } else if(!p->bad) {
            int end = pm_state(p, PM_EPS, -1, -1);
            int start = pm_state(p, PM_EPS, whole.start, seq.start);
            p->st[whole.end].out = end;
            p->st[seq.end].out = end;
            whole.start = start;
            whole.end = end;
        }
        if(!pm_skip(p, &p->pos, '|')) break;
        if(p->pos >= p->size) p->bad = 1;    /* A.2.10 NOTE: not last */
    } while(!p->bad);
    return whole;
}

/*
 * Add to `list` the character states which follow `s` with no character in
 * between, between the characters `before` and `next` (-1 at an end).
 * Returns 1 if the end of the expression is among them.
 */
static int
pm_follow(pm_t *p, int s, long before, long next, int *list, int *n,
          int *stack, int *mark, int step) {
    int top = 0, matched = 0;

#define PM_PUSH(x)                                      \
    if((x) >= 0 && mark[(x)] != step) {                 \
        mark[(x)] = step;                               \
        stack[top++] = (x);                             \
    }
    PM_PUSH(s);
    while(top) {
        const pm_state_t *st = &p->st[s = stack[--top]];
        switch(st->kind) {
        case PM_EPS:
            PM_PUSH(st->out);
            PM_PUSH(st->out2);
            break;
        case PM_BOUND:    /* A.2.7: a word begins or ends here */
            if(pm_word(before) != pm_word(next)) {
                PM_PUSH(st->out);
            }
            break;
        case PM_CHAR:
            list[(*n)++] = s;
            break;
        default:
            matched = 1;
        }
    }
#undef PM_PUSH
    return matched;
}

/* The next character of the string: 1, or 0 at its end, or -1 */
static int
pm_next(const unsigned char *s, size_t size, size_t *pos, int width,
        long *c) {
    unsigned long v = 0;
    int i;

    if(*pos >= size) {
        *c = -1;
        return 0;
    }
    if(width == 0) {
        *c = pm_utf8(s, size, pos);
        return *c < 0 ? -1 : 1;
    }
    if(size - *pos < (size_t)width) return -1;
    for(i = 0; i < width; i++) v = (v << 8) | s[(*pos)++];
    if(v > 0x7fffffffUL) return -1;
    *c = (long)v;
    return 1;
}

int
asn_pattern_match(const char *pattern, size_t pattern_size, const void *str,
                  size_t str_size, int width) {
    const unsigned char *s = (const unsigned char *)str;
    pm_t p;
    pm_frag_t f;
    int *mem, *now, *then, *stack, *mark, *swap;
    int n = 0, m, i, step = 1, matched, more;
    size_t pos = 0;
    long c, next;

    p.pat = (const unsigned char *)pattern;
    p.size = pattern_size;
    p.pos = 0;
    p.count = 0;
    p.depth = 0;
    p.bad = 0;
    p.room = 16;
    p.st = (pm_state_t *)MALLOC(p.room * sizeof(p.st[0]));
    if(!p.st) return -1;

    f = pm_alternatives(&p);
    if(p.pos < p.size) p.bad = 1;    /* a ")" too many */
    if(!p.bad) {
        i = pm_state(&p, PM_MATCH, -1, -1);
        p.st[f.end].out = i;
    }
    mem = p.bad ? 0 : (int *)MALLOC(4 * (size_t)p.count * sizeof(mem[0]));
    if(!mem) {
        FREEMEM(p.st);
        return -1;
    }
    now = mem;
    then = now + p.count;
    stack = then + p.count;
    mark = stack + p.count;
    for(i = 0; i < p.count; i++) mark[i] = 0;

    more = pm_next(s, str_size, &pos, width, &c);
    matched = pm_follow(&p, f.start, -1, c, now, &n, stack, mark, step);
    while(more > 0) {
        more = pm_next(s, str_size, &pos, width, &next);
        if(more < 0) break;
        step++;
        m = 0;
        matched = 0;
        for(i = 0; i < n; i++) {
            size_t at = p.st[now[i]].atom;
            if(pm_one(&p, &at, c))
                matched |= pm_follow(&p, p.st[now[i]].out, c, next, then, &m,
                                     stack, mark, step);
        }
        swap = now, now = then, then = swap;
        n = m;
        c = next;
    }

    FREEMEM(mem);
    FREEMEM(p.st);
    return more == 0 && matched;
}

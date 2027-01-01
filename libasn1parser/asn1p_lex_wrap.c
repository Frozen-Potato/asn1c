/*
 * The token stream the parser reads: the flex scanner (asn1p_lex_raw) with
 * the dots of an AtNotation merged (X.682 10.7, 10.10).
 *
 * "@..x" is scanned as '@' TOK_TwoDots identifier, "@...x" as '@'
 * TOK_ThreeDots identifier, "@....x" as '@' TOK_ThreeDots '.' identifier:
 * the standard writes them as "@" "." Level ComponentIdList, with each "."
 * a lexical item. A run of n >= 2 dots after '@' is turned into
 * '@' '.' identifier, where the identifier is prefixed with n-1 dots, so the
 * grammar rule  '@' '.' ComponentIdList  produces the string "@" + n dots +
 * "x" (the first dot after '@' is the one of "@.", the others are the
 * levels). White-space and comments between the dots are dropped by the
 * scanner, so "@. . x" is the same.
 *
 * A table constraint "(" "{" ObjectSet "}" ")" whose set is more than one
 * defined set name (set arithmetic, a parameterized set, an inline object,
 * X.682 10.3 SimpleTableConstraint) is handed to the grammar as
 * CONSTRAINED BY { --OBJSET-- ... }: the grammar reads the text of the braces
 * as it does for any user defined constraint, and the fixer finds the marker
 * and makes an object set of it (asn1f_hoist_table_object_sets()).
 */
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asn1parser.h"
#include "asn1p_y.h"

int asn1p_lex(void);
int asn1p_lex_wrap_after_settings(void);
int asn1p_lex_raw(void);
void asn1p_lexer_hack_push_opaque_state(void);
void asn1p_lexer_hack_pop_state(void);
void asn1p_lexer_hack_reset(void);
const char *asn1p_lexer_yytext(void);
const char *asn1p_lexer_rest(void);
void asn1p_lexer_rest_done(void);
void asn1p_lexer_hack_push_encoding_control(void);
void asn1p_lex_wrap_reset(void);
const char *asn1p_lex_wrap_peeked(int *line);
extern int asn1p_lineno;

/*
 * The line of each name read from the scanner, by the address of its text:
 * the parser reads a token ahead (and this file reads more), and the line of
 * an assignment, a member or a field is the line of its name.  A hash table,
 * since any number of names may come between a name and the end of what it
 * names.  A name is looked up while its text is allocated, so no other name
 * can have its address; should the table not grow, the lookup finds nothing.
 */
struct name_line { const char *ptr; int line; };
static struct name_line *name_lines;
static size_t name_lines_size, name_lines_count;	/* size: a power of 2 */

/* The slot of ptr, or the free one where it belongs. */
static struct name_line *
name_slot(struct name_line *table, size_t size, const char *ptr) {
	size_t at = ((size_t)ptr >> 3 ^ (size_t)ptr >> 13) & (size - 1);
	while(table[at].ptr && table[at].ptr != ptr)
		at = (at + 1) & (size - 1);
	return &table[at];
}

static void
note_name_line(const char *ptr, int line) {
	struct name_line *slot;

	if(name_lines_count >= name_lines_size / 2) {
		size_t i, size = name_lines_size ? name_lines_size * 2 : 1024;
		struct name_line *table = calloc(size, sizeof *table);
		if(!table) {
			/* Forget, rather than keep lines that can be stale. */
			free(name_lines);
			name_lines = NULL;
			name_lines_size = name_lines_count = 0;
			return;
		}
		for(i = 0; i < name_lines_size; i++)
			if(name_lines[i].ptr)
				*name_slot(table, size, name_lines[i].ptr)
					= name_lines[i];
		free(name_lines);
		name_lines = table;
		name_lines_size = size;
	}

	slot = name_slot(name_lines, name_lines_size, ptr);
	if(!slot->ptr) name_lines_count++;
	slot->ptr = ptr;
	slot->line = line;
}

int asn1p_name_line(const char *ptr);
int
asn1p_name_line(const char *ptr) {
	if(!ptr || !name_lines) return 0;
	return name_slot(name_lines, name_lines_size, ptr)->line;
}

/*
 * The line of the lexer, kept while a token which was read ahead is given out
 * with its own line (pset_assignment()).
 */
static int lexer_line;

static int
lex_raw_noted(void) {
	int t;
	if(lexer_line) {
		asn1p_lineno = lexer_line;
		lexer_line = 0;
	}
	t = (asn1p_lex_raw)();
	if((t == TOK_typereference || t == TOK_capitalreference
	    || t == TOK_identifier || t == TOK_typefieldreference
	    || t == TOK_valuefieldreference)
	   && asn1p_lval.tv_str)
		note_name_line(asn1p_lval.tv_str, asn1p_lineno);
	/* The line of COMPONENTS OF and of the element of SEQUENCE OF. */
	if(t == TOK_OF)
		asn1p_lval.a_int = asn1p_lineno;
	return t;
}
#define	asn1p_lex_raw	lex_raw_noted

#define	WRAP_QUEUE	64
/*
 * The queue holds more: the tokens of a parameter list with an identifier
 * list in a governor are read ahead too (pset_assignment()).
 */
#define	QUEUE_SIZE	1024

static struct {
	int token;
	YYSTYPE lval;
	char *rtext;	/* the text of a realnumber token, see asn1p_value_note_real_text */
	int line;	/* its line, when the lexer is past it; else 0 */
	int fresh;	/* read ahead, not looked at: not "from the queue" */
} queue[QUEUE_SIZE];
static int q_head, q_count;
static int prev_tok, prev_prev;	/* the tokens returned before this one */
static int from_queue;		/* the current token came from the queue */
static int pset_unread;		/* ... and may still begin an assignment */
static int objset_open;		/* inside a rewritten "(CONSTRAINED BY {...}" */
static int pop_opaque;		/* pop opaque state after empty "{}" value */
static int pset_depth;		/* braces open in a rewritten parameterized set */
static int pset_first;		/* the next opaque token is the synthesized one */
enum { ENC_TAG = 0, ENC_XER, ENC_JER, ENC_OTHER };
static int mod_enc_ref;		/* default encoding reference of current module */
static int in_mod_hdr;		/* between DEFINITIONS and BEGIN */
static int hdr_enc_kind;	/* candidate encoding reference before INSTRUCTIONS */
static int ws_depth;		/* brace depth inside WITH SYNTAX { ... } */
static int ec_pending;		/* push encoding_control before next raw lex */

/* Where in an IMPORTS clause the last token was (X.680 13.1) */
static enum { IMP_OUT, IMP_SYMBOLS, IMP_FROM, IMP_MODULE } imports_at;

/* The identifier returned after reading behind it, for yyerror(). */
static char peeked_name[128];
static int peeked_line;

void
asn1p_lex_wrap_reset(void) {
	asn1p_lexer_hack_reset();
	q_head = q_count = 0;
	prev_tok = prev_prev = objset_open = pop_opaque = 0;
	pset_depth = pset_first = pset_unread = 0;
	mod_enc_ref = ENC_TAG;
	lexer_line = 0;
	peeked_name[0] = '\0';
	imports_at = IMP_OUT;
	in_mod_hdr = hdr_enc_kind = ws_depth = ec_pending = 0;
	free(name_lines);
	name_lines = NULL;
	name_lines_size = name_lines_count = 0;
}

/* Is the token being read the one after SETTINGS (its string is a "simplestring")? */
int
asn1p_lex_wrap_after_settings(void) {
	return prev_tok == TOK_SETTINGS;
}

static void
q_push(int token, const YYSTYPE *lval) {
	int at;
	if(q_count >= QUEUE_SIZE) return;	/* cannot happen */
	at = (q_head + q_count++) % QUEUE_SIZE;
	queue[at].token = token;
	queue[at].lval = *lval;
	queue[at].rtext = NULL;
	queue[at].line = 0;
	queue[at].fresh = 0;
}

/* q_push() of a token that was read ahead: a realnumber keeps its text. */
static void
q_push_rt(int token, const YYSTYPE *lval, char *rtext) {
	q_push(token, lval);
	if(q_count > 0)
		queue[(q_head + q_count - 1) % QUEUE_SIZE].rtext = rtext;
	else
		free(rtext);
}

static int
is_dot(int t) {
	return t == '.' || t == TOK_TwoDots || t == TOK_ThreeDots;
}

static int lex_merged(void);


static int
is_refname(int t) {
	return t == TOK_typereference || t == TOK_capitalreference;
}

static void
append(char **buf, size_t *len, const char *s) {
	size_t l = strlen(s);
	char *p = realloc(*buf, *len + l + 1);
	if(!p) return;
	memcpy(p + *len, s, l + 1);
	*buf = p;
	*len += l;
}

/* The text of a token read while looking at what follows "(" "{". */
static const char *
token_text(int t, const YYSTYPE *lv) {
	switch(t) {
	case TOK_typereference:
	case TOK_capitalreference:
		return lv->tv_str;
	case '^': return "^";
	case '|': return "|";
	case ',': return ",";
	case '(': return "(";
	case '{': return "{";
	case '.': return ".";
	case TOK_UNION: return "UNION";
	case TOK_INTERSECTION: return "INTERSECTION";
	case TOK_EXCEPT: return "EXCEPT";
	case TOK_ALL: return "ALL";
	case TOK_ThreeDots: return "...";
	default: return NULL;
	}
}

static void
append_tok_opaque(char **buf, size_t *len, int t, YYSTYPE *lv,
                  const char *raw_txt) {
	switch(t) {
	case TOK_identifier:
	case TOK_typereference:
	case TOK_capitalreference:
	case TOK_bstring:
	case TOK_hstring:
		if(lv->tv_str) {
			append(buf, len, lv->tv_str);
			free(lv->tv_str);
			lv->tv_str = NULL;
		}
		break;
	case TOK_cstring: {
		const char *p = lv->tv_opaque.buf;
		int i;
		append(buf, len, "\"");
		for(i = 0; p && i < lv->tv_opaque.len; i++) {
			char c[2] = { p[i], '\0' };
			append(buf, len, c);
			if(p[i] == '"') append(buf, len, "\"");
		}
		append(buf, len, "\"");
		free(lv->tv_opaque.buf);
		lv->tv_opaque.buf = NULL;
		break;
	}
	default:
		if(raw_txt) append(buf, len, raw_txt);
		break;
	}
}

static int
push_braced_value_opaque(int t1, YYSTYPE *lv1, const char *raw1,
                         int t2, YYSTYPE *lv2, const char *raw2,
                         int t3, YYSTYPE *lv3, const char *raw3) {
	char *text = NULL;
	size_t len = 0;
	YYSTYPE lv;

	if(t1 == '}' && !t2) {
		append(&text, &len, "}");
		pop_opaque = 1;
	} else {
		append_tok_opaque(&text, &len, t1, lv1, raw1);
		if(t2) {
			if(t2 != '.') append(&text, &len, " ");
			append_tok_opaque(&text, &len, t2, lv2, raw2);
			if(t3) {
				if(t2 != '.') append(&text, &len, " ");
				append_tok_opaque(&text, &len, t3, lv3, raw3);
			}
		}
		if((t3 ? t3 : (t2 ? t2 : t1)) == '}')
			pop_opaque = 1;
	}
	memset(&lv, 0, sizeof(lv));
	lv.tv_opaque.buf = text;
	lv.tv_opaque.len = (int)len;
	q_push(TOK_opaque, &lv);
	return '{';
}

/*
 * The strings and comments of a text which is read in pieces (X.680 12.6,
 * 12.14): a brace inside one of them is not a brace (as _lex_opaque_scan()
 * of the scanner).  Returns the change in the number of open braces.
 */
struct brace_scan { int str, line, comment; };

static int
braces_of(struct brace_scan *bs, const char *s) {
	int depth = 0;
	for(; *s; s++) {
		char c = s[0], n = s[1];
		if(bs->str) {
			if(c == '"') bs->str = 0;
		} else if(bs->comment) {
			if(c == '/' && n == '*') {
				bs->comment++;
				s++;
			} else if(c == '*' && n == '/') {
				bs->comment--;
				s++;
			}
		} else if(c == '-' && n == '-') {
			bs->line = !bs->line;
			s++;
		} else if(bs->line) {
			if(c == '\n' || c == '\r' || c == '\v' || c == '\f')
				bs->line = 0;
		} else if(c == '"') {
			bs->str = 1;
		} else if(c == '/' && n == '*') {
			bs->comment = 1;
			s++;
		} else if(c == '{') {
			depth++;
		} else if(c == '}') {
			depth--;
		}
	}
	return depth;
}

static struct brace_scan pset_bs;	/* of a rewritten parameterized set */

/*
 * "(" "{" "{" was read, `text` is the hand-over of the set up to the second
 * brace.  Read to the brace that closes the first one and look behind it: a
 * table constraint is an ObjectSet alone (X.682 10.3), so before a union,
 * intersection, EXCEPT or "," the braces are a value of the parent type
 * which starts with two of them, as "{ {1} } | { {2} }" (X.680 26.3, 50.1,
 * 51.2).  `line0` is the line of the second brace.
 */
static int
two_braces(char *text, size_t len, int line0) {
	struct brace_scan bs = { 0, 0, 0 };
	size_t start = len;
	int depth = 2;	/* the two braces which were read */
	YYSTYPE lv, next_lv, none;
	int next, line_end, line_next, value;

	asn1p_lexer_hack_push_opaque_state();	/* of the first brace */
	while(depth > 0) {
		if(asn1p_lex_raw() != TOK_opaque) {
			free(text);
			return -1;
		}
		append(&text, &len, asn1p_lval.tv_opaque.buf);
		depth += braces_of(&bs, asn1p_lval.tv_opaque.buf);
		free(asn1p_lval.tv_opaque.buf);
	}
	line_end = asn1p_lineno;
	next = asn1p_lex_raw();
	next_lv = asn1p_lval;
	line_next = asn1p_lineno;
	value = next == '|' || next == '^' || next == ',' || next == TOK_UNION
		|| next == TOK_INTERSECTION || next == TOK_EXCEPT;

	memset(&none, 0, sizeof(none));
	memset(&lv, 0, sizeof(lv));
	if(value) {
		/* what follows "{" of a value: the second brace and the rest */
		size_t n = 1 + (len - start);
		lv.tv_opaque.buf = malloc(n + 1);
		if(!lv.tv_opaque.buf) { free(text); return -1; }
		snprintf(lv.tv_opaque.buf, n + 1, "{%s", text + start);
		lv.tv_opaque.len = (int)n;
		free(text);
	} else {
		lv.tv_opaque.buf = text;
		lv.tv_opaque.len = (int)len;
		q_push(TOK_BY, &none);
		queue[(q_head + q_count - 1) % QUEUE_SIZE].line = line0;
		q_push('{', &none);
		queue[(q_head + q_count - 1) % QUEUE_SIZE].line = line0;
		objset_open = 1;
	}
	q_push(TOK_opaque, &lv);
	queue[(q_head + q_count - 1) % QUEUE_SIZE].line = line_end;
	q_push(next, &next_lv);
	queue[(q_head + q_count - 1) % QUEUE_SIZE].line = line_next;
	pop_opaque = 1;	/* the state which the grammar pushes after "{" */
	if(!lexer_line) lexer_line = asn1p_lineno;
	asn1p_lineno = line0;
	return value ? '{' : TOK_CONSTRAINED;
}

/*
 * "(" "{" was read, "{" is the current token. Look at the next one or two
 * tokens: "{" Name "}" is a defined object set (the grammar's own table
 * constraint), anything else that can start an object set expression is
 * turned into CONSTRAINED BY { --OBJSET-- ... }.
 */
static int
table_object_set(void) {
	YYSTYPE lv1, lv2, lv3;
	int t1, t2 = 0, t3 = 0;
	char *raw1 = NULL, *raw2 = NULL, *raw3 = NULL;
	char *text = NULL;
	size_t len = 0;
	const char *s1, *s2 = "", *s3 = "";
	char *tupletext = NULL;
	int t2_closed = 0;
	int t4 = 0, t4_brace = 0, t4_op = 0;
	YYSTYPE lv4;
	char *text4 = NULL;
	YYSTYPE none;

	memset(&none, 0, sizeof(none));
	memset(&lv2, 0, sizeof(lv2));
	memset(&lv3, 0, sizeof(lv3));
	memset(&lv4, 0, sizeof(lv4));
	t1 = asn1p_lex_raw();
	lv1 = asn1p_lval;
	raw1 = strdup(asn1p_lexer_yytext());
	if(is_refname(t1)) {
		t2 = asn1p_lex_raw();
		lv2 = asn1p_lval;
		raw2 = strdup(asn1p_lexer_yytext());
		if(t2 == '}') {
			q_push(t1, &lv1);
			q_push(t2, &lv2);
			free(raw1);
			free(raw2);
			return '{';
		}
		if(t2 == '.') {
			t3 = asn1p_lex_raw();
			lv3 = asn1p_lval;
			raw3 = strdup(asn1p_lexer_yytext());
			if(t3 == TOK_identifier) {
				int r = push_braced_value_opaque(
					t1, &lv1, raw1, t2, &lv2, raw2,
					t3, &lv3, raw3);
				free(raw1);
				free(raw2);
				free(raw3);
				return r;
			}
			s3 = token_text(t3, &lv3);
			if(!s3) {
				int r = push_braced_value_opaque(
					t1, &lv1, raw1, t2, &lv2, raw2,
					t3, &lv3, raw3);
				free(raw1);
				free(raw2);
				free(raw3);
				return r;
			}
			if(is_refname(t3)) {
				/*
				 * "M.A{3}", "M.A{3, 4}": the actual parameters of
				 * the set follow the external reference (X.683 9.2).
				 */
				t4 = asn1p_lex_raw();
				lv4 = asn1p_lval;
				if(t4 == '}') {
					/* "{ M.Set }": a defined set of another module */
					q_push(t1, &lv1);
					q_push(t2, &lv2);
					q_push(t3, &lv3);
					q_push(t4, &lv4);
					free(raw1);
					free(raw2);
					free(raw3);
					return '{';
				}
				if(t4 == '{') {
					t4_brace = 1;
				} else if(t4 == TOK_tuple || t4 == TOK_quadruple) {
					text4 = strdup(asn1p_lexer_yytext());
				} else if(token_text(t4, &lv4)) {
					/* "{ M.A | B }": an operator of the set follows */
					text4 = strdup(token_text(t4, &lv4));
					t4_op = 1;
				}
			}
		}
		if((t2 == TOK_tuple || t2 == TOK_quadruple) && raw2) {
			/*
			 * "A{3, 4}": the scanner read the braces and the numbers
			 * as one tuple or quadruple (X.680 B.1.1). They are the
			 * actual parameters of the set: keep the text, no brace
			 * is left open.
			 */
			tupletext = strdup(raw2);
			s2 = tupletext;
			t2_closed = 1;
		} else {
			s2 = token_text(t2, &lv2);
		}
	} else if(t1 == TOK_ThreeDots) {
		/*
		 * "{ ..., Additional }": the extension marker first, then the
		 * additional elements (X.681 12.3 ObjectSetSpec).
		 */
		t2 = asn1p_lex_raw();
		lv2 = asn1p_lval;
		raw2 = strdup(asn1p_lexer_yytext());
		if(t2 != ',') {
			int r = push_braced_value_opaque(
				t1, &lv1, raw1, t2, &lv2, raw2, 0, NULL, NULL);
			free(raw1);
			free(raw2);
			return r;
		}
		s2 = token_text(t2, &lv2);
	} else if(t1 != '(' && t1 != '{' && t1 != TOK_ALL) {
		if(t1 == TOK_identifier) {
			q_push(t1, &lv1);
			free(raw1);
			return '{';
		}
		int r = push_braced_value_opaque(
			t1, &lv1, raw1, 0, NULL, NULL, 0, NULL, NULL);
		free(raw1);
		return r;
	}
	s1 = token_text(t1, &lv1);
	if(!s1 || !s2) {
		int r = push_braced_value_opaque(
			t1, &lv1, raw1, t2, &lv2, raw2, t3, &lv3, raw3);
		free(raw1);
		free(raw2);
		free(raw3);
		return r;
	}
	free(raw1);
	free(raw2);
	free(raw3);
	append(&text, &len, " --OBJSET-- ");
	append(&text, &len, s1);
	append(&text, &len, " ");
	append(&text, &len, s2);
	if(t3) {
		append(&text, &len, " ");
		append(&text, &len, s3);
	}
	if(t4_brace) {
		append(&text, &len, " {");
		asn1p_lexer_hack_push_opaque_state();
	} else if(text4) {
		append(&text, &len, " ");
		append(&text, &len, text4);
	}
	free(text4);
	append(&text, &len, " ");
	if(t1 == '{') asn1p_lexer_hack_push_opaque_state();
	if(t2 == '{' && !t2_closed) asn1p_lexer_hack_push_opaque_state();
	if(t3 == '{') asn1p_lexer_hack_push_opaque_state();
	if(t1 == '{' && text) return two_braces(text, len, asn1p_lineno);
	if(is_refname(t1)) free(lv1.tv_str);
	if(t2 && is_refname(t2)) free(lv2.tv_str);
	if(t3 && is_refname(t3)) free(lv3.tv_str);
	free(tupletext);
	if(!text) return '{';
	{
		YYSTYPE lv;
		memset(&lv, 0, sizeof(lv));
		lv.tv_opaque.buf = text;
		lv.tv_opaque.len = (int)len;
		q_push(TOK_BY, &none);
		q_push('{', &none);
		q_push(TOK_opaque, &lv);
		if(t4 && !t4_brace && !t4_op
		   && !(t4 == TOK_tuple || t4 == TOK_quadruple))
			q_push(t4, &lv4);
	}
	objset_open = 1;
	return TOK_CONSTRAINED;
}


/*
 * A parameterized information object set assignment (X.683 8.1, 9.2):
 *   Name { Class : Param, ... } Class ::= { ObjectSetSpec }
 * The grammar has no rule for it. It is handed over as the parameterized
 * type assignment
 *   Name { Class : Param, ... } ::= Class ( CONSTRAINED BY { --PSET-- ... } )
 * and the fixer takes the text as the set (asn1f_hoist_table_object_sets()
 * expands it where "Name { Actual }" is used in a table constraint).
 * t0 is the first token (a type reference) of a possible assignment; its
 * value is in lv0.
 */
int asn1p_lexer_body_is_objects(void);	/* asn1p_l.l */

static int
pset_assignment(int t0, const YYSTYPE *lv0) {
	int tk[QUEUE_SIZE - 16], n = 0, i, ok = 0, colon = 0;
	YYSTYPE lvs[QUEUE_SIZE - 16];
	char *rts[QUEUE_SIZE - 16];
	int lns[QUEUE_SIZE - 16];
	const int line0 = asn1p_lineno;
	int peeked = 0;	/* read further than a list of governed parameters */
	const int max = QUEUE_SIZE - 18;
	int depth = 0, braced = 0, closed = 0;	/* braces in a governor */
	int t;
	char *text = NULL;
	size_t len = 0;
	const char *s1;
	int cls, ppeq, brace;

#define NEXT() do { if(n >= max) goto fail; t = asn1p_lex_raw(); \
	tk[n] = t; lvs[n] = asn1p_lval; \
	rts[n] = (t == TOK_realnumber) ? asn1p_value_take_real_text() : NULL; \
	lns[n] = asn1p_lineno; \
	n++; } while(0)
	NEXT();
	if(t != '{') goto fail;
	/*
	 * The governor of a parameter is a class, or a type for a value or a
	 * value set (X.683 8.3): any tokens up to the closing brace.  A type may have braces of its own
	 * ("INTEGER { a(1) }"). The fixer turns a set of a type back
	 * into a value set (asn1f_resolve_parameterized_sets).
	 */
	/*
	 * A brace is taken only for the identifier list of INTEGER, ENUMERATED
	 * or BIT STRING and for the body of SEQUENCE, SET or CHOICE, and a ":"
	 * or a constraint follows the outermost one: what is read ahead here is
	 * not looked at again, so the actual parameters of a reference are left
	 * as early as before, also at a constraint or a value inside a body.
	 */
	for(;;) {
		NEXT();
		if(closed && t != ':' && t != '(')
			goto fail;
		closed = 0;
		if(t == '}') {
			if(!depth) break;
			closed = !--depth;
		} else if(t == '{') {
			if(n < 2 || (tk[n - 2] != TOK_INTEGER
					&& tk[n - 2] != TOK_ENUMERATED
					&& tk[n - 2] != TOK_STRING
					&& tk[n - 2] != TOK_SEQUENCE
					&& tk[n - 2] != TOK_SET
					&& tk[n - 2] != TOK_CHOICE))
				goto fail;
			depth++;
			braced = 1;
			if(tk[n - 2] == TOK_SEQUENCE || tk[n - 2] == TOK_SET
			   || tk[n - 2] == TOK_CHOICE)
				peeked = 1;
		} else if(t == ':' && !depth) {
			colon = 1;
		}
		if(t == TOK_PPEQ || t == ';' || t <= 0)
			goto fail;
	}
	/* without a ":" the list is one of names alone */
	if(!colon)
		for(i = 1; i < n - 1; i++)
			if(!is_refname(tk[i]) && tk[i] != ',') goto fail;
	NEXT(); cls = n - 1;
	if(!colon) peeked = 1;
	if(!is_refname(t)) goto fail;
	/*
	 * Parameters without a governor are types and classes (X.683 8.3 a).
	 * A class name then makes an object set; a value set of a type of
	 * such a name, or of a dummy reference ("V{T} T"), stays with the
	 * grammar.
	 */
	if(!colon) {
		peeked = 1;
		if(t != TOK_capitalreference) goto fail;
		for(i = 0; i < cls; i++)
			if(tk[i] == TOK_capitalreference
			   && !strcmp(lvs[i].tv_str, lvs[cls].tv_str)
			   /*
			    * "PS{C, T} C": the governor is a parameter. An
			    * object set where the body starts like an object
			    * (X.683 8.3 a), else the value set "V{T} T".
			    */
			   && !asn1p_lexer_body_is_objects())
				goto fail;
	}
	/*
	 * With such a governor only a class name (X.681 7.1: no lower-case
	 * letter) is taken for an object set: the grammar reads a value set.
	 */
	if(braced && t != TOK_capitalreference) goto fail;
	NEXT(); ppeq = n - 1;
	if(t != TOK_PPEQ) goto fail;
	NEXT(); brace = n - 1;
	if(t != '{') goto fail;
	(void)cls; (void)ppeq; (void)brace;
	/* the first token of the set specification */
	{
		YYSTYPE b;
		int tb = asn1p_lex_raw();
		b = asn1p_lval;
		/*
		 * "{ pn{n} | ... }", "{ o1 | X }": objects are named in
		 * lower case.  Only with a class name as governor; a value
		 * set of a type of such a name is turned back by the fixer.
		 */
		s1 = (tb == TOK_identifier && tk[cls] == TOK_capitalreference)
			? b.tv_str : token_text(tb, &b);
		if(!s1 || (tb != '(' && tb != '{' && tb != TOK_ThreeDots
		   && tb != TOK_identifier && !is_refname(tb))) {
			if(n < max) {
				tk[n] = tb; lvs[n] = b; rts[n] = NULL;
				lns[n] = asn1p_lineno;
				n++;
			}
			goto fail;
		}
		append(&text, &len, " --PSET-- ");
		append(&text, &len, s1);
		append(&text, &len, " ");
		pset_depth = 1;
		if(tb == '{') {
			asn1p_lexer_hack_push_opaque_state();
			pset_depth++;
		}
		if(is_refname(tb) || tb == TOK_identifier) free(b.tv_str);
	}
	if(!text) goto fail;
	ok = 1;
fail:
	if(!ok) {
		for(i = 0; i < n; i++) {
			q_push_rt(tk[i], &lvs[i], rts[i]);
			if(peeked && q_count)
				queue[(q_head + q_count - 1) % QUEUE_SIZE].line
					= lns[i];
		}
		if(peeked) {
			/* the lines in messages stay those of the tokens */
			lexer_line = asn1p_lineno;
			asn1p_lineno = line0;
		}
		/* "SEQUENCE OF T PS{...}": only PS was read behind T */
		pset_unread = n == 1 && is_refname(tk[0]);
		asn1p_lval = *lv0;
		return t0;
	}
	/* Name { params } ::= Class ( CONSTRAINED BY { text */
	for(i = 0; i < cls; i++) q_push_rt(tk[i], &lvs[i], rts[i]);
	q_push(TOK_PPEQ, &lvs[ppeq]);
	q_push(tk[cls], &lvs[cls]);
	{
		YYSTYPE none, lv;
		memset(&none, 0, sizeof(none));
		memset(&lv, 0, sizeof(lv));
		q_push('(', &none);
		q_push(TOK_CONSTRAINED, &none);
		q_push(TOK_BY, &none);
		q_push('{', &none);
		lv.tv_opaque.buf = text;
		lv.tv_opaque.len = (int)len;
		q_push(TOK_opaque, &lv);
	}
	pset_first = 1;
	asn1p_lval = *lv0;
	return t0;
#undef NEXT
}

#define SKIP_PREFIX (-2)

static void
free_prefix_tok(int t, YYSTYPE *lv) {
	switch(t) {
	case TOK_typereference:
	case TOK_capitalreference:
	case TOK_identifier:
	case TOK_bstring:
	case TOK_hstring:
	case TOK_typefieldreference:
	case TOK_valuefieldreference:
		free(lv->tv_str);
		break;
	case TOK_cstring:
	case TOK_opaque:
		free(lv->tv_opaque.buf);
		break;
	default:
		break;
	}
}

static void
format_prefix_desc(char *buf, size_t bsz, const int *toks,
                   const YYSTYPE *lvs, int count) {
	size_t pos = 0;
	int i;
	buf[0] = '\0';
	for(i = 0; i < count && pos + 2 < bsz; i++) {
		char tmp[32];
		const char *s = NULL;
		int need_space = (i > 0 && toks[i] != ':' && toks[i - 1] != ':');
		switch(toks[i]) {
		case TOK_typereference:
		case TOK_capitalreference:
		case TOK_identifier:
		case TOK_bstring:
		case TOK_hstring:
			s = lvs[i].tv_str;
			break;
		case TOK_number:
		case TOK_number_negative:
			snprintf(tmp, sizeof(tmp), "%lld",
			         (long long)lvs[i].a_int);
			s = tmp;
			break;
		case TOK_cstring:
			s = "\"...\"";
			break;
		case TOK_UNIVERSAL: s = "UNIVERSAL"; break;
		case TOK_APPLICATION: s = "APPLICATION"; break;
		case TOK_PRIVATE: s = "PRIVATE"; break;
		case TOK_NULL: s = "NULL"; break;
		case ':': s = ":"; break;
		case '.': s = "."; break;
		case ',': s = ","; break;
		default:
			if(toks[i] > 0 && toks[i] < 128) {
				tmp[0] = (char)toks[i];
				tmp[1] = '\0';
				s = tmp;
			} else {
				s = "?";
			}
			break;
		}
		if(!s) continue;
		if(need_space && pos + 1 < bsz) buf[pos++] = ' ';
		while(*s && pos + 1 < bsz) buf[pos++] = *s++;
	}
	buf[pos] = '\0';
}

static int
jer_base64_instruction(const int *tokens, const YYSTYPE *values, int count) {
    int negated = count == 2 && tokens[0] == TOK_capitalreference
                   && !strcmp(values[0].tv_str, "NOT");
    if(count != 1 + negated || tokens[negated] != TOK_capitalreference
       || strcmp(values[negated].tv_str, "BASE64"))
        return A1J_BASE64_UNSET;
    return negated ? A1J_BASE64_CANCEL : A1J_BASE64_ENABLE;
}

static int
jer_word(int token, const YYSTYPE *value, const char *word) {
    return token == TOK_capitalreference && !strcmp(value->tv_str, word);
}

static int
jer_append_bytes(char **buf, size_t *len, size_t *cap, const char *s, size_t n) {
    if(*len + n + 1 > *cap) {
        size_t ncap = *cap ? *cap * 2 : 32;
        char *nb;
        while(ncap < *len + n + 1) ncap *= 2;
        nb = realloc(*buf, ncap);
        if(!nb) return -1;
        *buf = nb;
        *cap = ncap;
    }
    memcpy(*buf + *len, s, n);
    *len += n;
    (*buf)[*len] = '\0';
    return 0;
}

static int
jer_append_utf8(char **buf, size_t *len, size_t *cap, uint32_t cp) {
    char tmp[4];
    size_t n = 0;
    if(cp <= 0x7Fu) {
        tmp[n++] = (char)cp;
    } else if(cp <= 0x7FFu) {
        tmp[n++] = (char)(0xC0u | (cp >> 6));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    } else if(cp <= 0xFFFFu) {
        tmp[n++] = (char)(0xE0u | (cp >> 12));
        tmp[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    } else {
        tmp[n++] = (char)(0xF0u | (cp >> 18));
        tmp[n++] = (char)(0x80u | ((cp >> 12) & 0x3Fu));
        tmp[n++] = (char)(0x80u | ((cp >> 6) & 0x3Fu));
        tmp[n++] = (char)(0x80u | (cp & 0x3Fu));
    }
    return jer_append_bytes(buf, len, cap, tmp, n);
}

/* Parse Quadruple { g, p, r, c } or Tuple { col, row } per X.680 41.8-41.14. */
static int
jer_parse_quad_or_tuple(const int *tokens, const YYSTYPE *values, int count,
                        int *pos, uint32_t *cp_out) {
    int p = *pos;
    if(p + 4 >= count || tokens[p] != '{' || tokens[p + 1] != TOK_number
       || tokens[p + 2] != ',' || tokens[p + 3] != TOK_number)
        return 0;
    if(tokens[p + 4] == '}') {
        asn1c_integer_t col = values[p + 1].a_int;
        asn1c_integer_t row = values[p + 3].a_int;
        if(col < 0 || col > 7 || row < 0 || row > 15) return 0;
        uint32_t cp = (uint32_t)((col << 4) | row);
        if(cp == 0) return 0;
        *cp_out = cp;
        *pos = p + 5;
        return 1;
    }
    if(p + 8 < count && tokens[p + 4] == ',' && tokens[p + 5] == TOK_number
       && tokens[p + 6] == ',' && tokens[p + 7] == TOK_number
       && tokens[p + 8] == '}') {
        asn1c_integer_t g = values[p + 1].a_int;
        asn1c_integer_t pl = values[p + 3].a_int;
        asn1c_integer_t r = values[p + 5].a_int;
        asn1c_integer_t c = values[p + 7].a_int;
        if(g < 0 || g >= 128 || pl < 0 || pl >= 256 || r < 0 || r >= 256
           || c < 0 || c >= 256)
            return 0;
        uint32_t cp = ((uint32_t)g << 24) | ((uint32_t)pl << 16)
                    | ((uint32_t)r << 8) | (uint32_t)c;
        if(cp == 0 || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
            return 0;
        *cp_out = cp;
        *pos = p + 9;
        return 1;
    }
    return 0;
}

static int
jer_add_part(struct asn1p_jer_strpart ***tail, char *lit, asn1p_ref_t *ref) {
    struct asn1p_jer_strpart *part = calloc(1, sizeof(*part));
    if(!part) {
        free(lit);
        asn1p_ref_free(ref);
        return -1;
    }
    part->literal = lit;
    part->ref = ref;
    **tail = part;
    *tail = &part->next;
    return 0;
}

static int
jer_parse_char_string_value(const int *tokens, const YYSTYPE *values,
                            int count, int *pos,
                            struct asn1p_jer_change *change) {
    char *buf = NULL;
    size_t len = 0, cap = 0;
    struct asn1p_jer_strpart **ptail = &change->parts;

    if(*pos >= count) return 0;
    if(tokens[*pos] == TOK_cstring) {
        change->literal = strdup(values[(*pos)++].tv_opaque.buf);
        return change->literal ? 1 : -1;
    }
    if(tokens[*pos] == TOK_tuple || tokens[*pos] == TOK_quadruple) {
        uint32_t cp = (uint32_t)values[(*pos)++].a_int;
        if(cp == 0 || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
            return 0;
        if(jer_append_utf8(&buf, &len, &cap, cp)) {
            free(buf);
            return -1;
        }
        change->literal = buf;
        return 1;
    }
    if(tokens[*pos] != '{') return 0;

    if(*pos + 1 < count && tokens[*pos + 1] == TOK_number) {
        uint32_t cp = 0;
        if(!jer_parse_quad_or_tuple(tokens, values, count, pos, &cp))
            return 0;
        if(jer_append_utf8(&buf, &len, &cap, cp)) {
            free(buf);
            return -1;
        }
        change->literal = buf;
        return 1;
    }

    (*pos)++; /* consume '{' */
    if(*pos >= count || tokens[*pos] == '}') return 0;
    for(;;) {
        if(*pos >= count) goto unsupported;
        if(tokens[*pos] == TOK_cstring) {
            const char *s = values[(*pos)++].tv_opaque.buf;
            if(jer_append_bytes(&buf, &len, &cap, s, strlen(s))) goto no_mem;
        } else if(tokens[*pos] == TOK_tuple || tokens[*pos] == TOK_quadruple) {
            uint32_t cp = (uint32_t)values[(*pos)++].a_int;
            if(cp == 0 || cp > 0x10FFFFu || (cp >= 0xD800u && cp <= 0xDFFFu))
                goto unsupported;
            if(jer_append_utf8(&buf, &len, &cap, cp)) goto no_mem;
        } else if(tokens[*pos] == '{') {
            uint32_t cp = 0;
            if(!jer_parse_quad_or_tuple(tokens, values, count, pos, &cp))
                goto unsupported;
            if(jer_append_utf8(&buf, &len, &cap, cp)) goto no_mem;
        } else if(tokens[*pos] == TOK_identifier
                  || (tokens[*pos] == TOK_capitalreference && *pos + 2 < count
                      && tokens[*pos + 1] == '.'
                      && tokens[*pos + 2] == TOK_identifier)) {
            asn1p_ref_t *ref = asn1p_ref_new(asn1p_lineno, NULL);
            if(!ref) goto no_mem;
            if(tokens[*pos] == TOK_capitalreference) {
                if(asn1p_ref_add_component(ref, values[*pos].tv_str, RLT_CAPITALS)
                   || asn1p_ref_add_component(ref, values[*pos + 2].tv_str, RLT_lowercase)) {
                    asn1p_ref_free(ref);
                    goto no_mem;
                }
                *pos += 3;
            } else {
                if(asn1p_ref_add_component(ref, values[*pos].tv_str, RLT_lowercase)) {
                    asn1p_ref_free(ref);
                    goto no_mem;
                }
                (*pos)++;
            }
            if(len > 0) {
                if(jer_add_part(&ptail, buf, NULL)) {
                    asn1p_ref_free(ref);
                    goto no_mem_nofree;
                }
                buf = NULL;
                len = cap = 0;
            }
            if(jer_add_part(&ptail, NULL, ref)) goto no_mem;
        } else {
            goto unsupported;
        }
        if(*pos >= count) goto unsupported;
        if(tokens[*pos] == '}') {
            (*pos)++;
            break;
        }
        if(tokens[*pos] != ',') goto unsupported;
        (*pos)++;
    }

    if(change->parts) {
        if(len > 0 && jer_add_part(&ptail, buf, NULL)) goto no_mem_nofree;
        if(len == 0) free(buf);
    } else {
        change->literal = buf ? buf : strdup("");
        if(!change->literal) return -1;
    }
    return 1;

unsupported:
    free(buf);
    return 0;
no_mem:
    free(buf);
no_mem_nofree:
    return -1;
}

static int
jer_parse_instruction(const int *tokens, const YYSTYPE *values, int count,
                      struct asn1p_jer_instruction **result) {
    int negate = count > 1 && jer_word(tokens[0], &values[0], "NOT");
    int kind, pos = 1;
    struct asn1p_jer_instruction *ins;
    struct asn1p_jer_change **tail;

    if(count <= negate) return 0;
    for(kind = 0; kind < A1J_KIND_COUNT; kind++) {
        /* OBJECT is also the reserved word of OBJECT IDENTIFIER. */
        if(kind == A1J_OBJECT ? tokens[negate] == TOK_OBJECT
           : jer_word(tokens[negate], &values[negate],
                      asn1p_jer_instruction_names[kind])) break;
    }
    if(kind == A1J_KIND_COUNT || (negate && count != 2)) return 0;
    /* UNWRAPPED, ARRAY and OBJECT are keywords alone (X.697 14.1.1,
     * 17.1.1, 19.1.1). */
    if(kind >= A1J_UNWRAPPED && count != 1 + negate) return 0;

    ins = calloc(1, sizeof(*ins));
    if(!ins) return -1;
    ins->refs = 1;
    ins->kind = kind;
    ins->negate = negate;
    tail = &ins->changes;

    while(!negate && kind < A1J_UNWRAPPED) {
        struct asn1p_jer_change *change = calloc(1, sizeof(*change));
        int sv;
        if(!change) goto no_memory;
        *tail = change;
        tail = &change->next;
        if(kind == A1J_TEXT) {
            if(pos >= count) goto unsupported;
            if(tokens[pos] == TOK_identifier) {
                change->identifier = strdup(values[pos].tv_str);
                if(!change->identifier) goto no_memory;
            } else if(tokens[pos] != TOK_ALL) {
                goto unsupported;
            }
            pos++;
        }
        if(count - pos < 2 || !jer_word(tokens[pos], &values[pos], "AS"))
            goto unsupported;
        pos++;
        sv = jer_parse_char_string_value(tokens, values, count, &pos, change);
        if(sv < 0) goto no_memory;
        if(sv == 0) {
            int casing;
            for(casing = 1; asn1p_jer_case_names[casing]; casing++)
                if(jer_word(tokens[pos], &values[pos],
                            asn1p_jer_case_names[casing])) break;
            if(!asn1p_jer_case_names[casing]) goto unsupported;
            change->casing = casing;
            pos++;
        }
        if(pos == count) break;
        if(kind != A1J_TEXT || tokens[pos++] != ',') goto unsupported;
    }

    *result = ins;
    return 1;

unsupported:
    asn1p_jer_release(ins);
    return 0;
no_memory:
    asn1p_jer_release(ins);
    return -1;
}

/*
 * Read an instruction whose opening bracket has already been consumed.
 * For a type prefix, the caller may already have looked ahead at some tokens.
 */
static int
jer_read_instruction(const int *prefix_tokens, const YYSTYPE *prefix_values,
                     int count, int (*lex)(void), int *base64,
                     struct asn1p_jer_instruction **ins, int *end_token) {
    int capacity = WRAP_QUEUE;
    int *tokens = malloc((size_t)capacity * sizeof(*tokens));
    YYSTYPE *values = malloc((size_t)capacity * sizeof(*values));
    int result = -1, i;

    if(!tokens || !values) {
        for(i = 0; i < count; i++) {
            YYSTYPE value = prefix_values[i];
            free_prefix_tok(prefix_tokens[i], &value);
        }
        free(tokens);
        free(values);
        return -1;
    }
    for(i = 0; i < count; i++) {
        tokens[i] = prefix_tokens[i];
        values[i] = prefix_values[i];
    }
    while((*end_token = lex()) > 0 && *end_token != ']') {
        if(count == capacity) {
            int *next_tokens;
            YYSTYPE *next_values;
            if(capacity > INT_MAX / 2) goto overflow;
            capacity *= 2;
            if((size_t)capacity > SIZE_MAX / sizeof(*values)) goto overflow;
            next_tokens = realloc(tokens, (size_t)capacity * sizeof(*tokens));
            if(!next_tokens) goto overflow;
            tokens = next_tokens;
            next_values = realloc(values, (size_t)capacity * sizeof(*values));
            if(!next_values) goto overflow;
            values = next_values;
        }
        tokens[count] = *end_token;
        values[count++] = asn1p_lval;
    }
    if(*end_token == ']') {
        *base64 = jer_base64_instruction(tokens, values, count);
        result = *base64 ? 1 : jer_parse_instruction(tokens, values, count, ins);
    }
    goto done;
overflow:
    free_prefix_tok(*end_token, &asn1p_lval);
    *end_token = -1;
done:
    for(i = 0; i < count; i++) free_prefix_tok(tokens[i], &values[i]);
    free(tokens);
    free(values);
    return result;
}

static struct asn1p_jer_target *
jer_control_target(int *token) {
    enum asn1p_jer_target_kind kind;
    char *module = NULL;
    struct asn1p_jer_target *target;
    switch(*token) {
    case TOK_ALL:
        *token = asn1p_lex_raw();
        kind = A1J_TARGET_ALL;
        if(*token == TOK_IMPORTS) {
            *token = asn1p_lex_raw();
            if(*token != TOK_FROM) return NULL;
            *token = asn1p_lex_raw();
            if(!is_refname(*token)) return NULL;
            kind = A1J_TARGET_IMPORTS;
            module = asn1p_lval.tv_str;
            *token = asn1p_lex_raw();
        }
        break;
    case TOK_CHOICE:
        kind = A1J_TARGET_CHOICE;
        *token = asn1p_lex_raw();
        break;
    case TOK_ENUMERATED:
        kind = A1J_TARGET_ENUMERATED;
        *token = asn1p_lex_raw();
        break;
    case TOK_OCTET:
    case TOK_SET: {
        int octet = *token == TOK_OCTET;
        *token = asn1p_lex_raw();
        if(*token != (octet ? TOK_STRING : TOK_OF)) return NULL;
        kind = octet ? A1J_TARGET_OCTET_STRING : A1J_TARGET_SET_OF;
        *token = asn1p_lex_raw();
        break;
    }
    case TOK_SEQUENCE:
        kind = A1J_TARGET_SEQUENCE;
        *token = asn1p_lex_raw();
        break;
    default:
        return NULL;
    }
    target = calloc(1, sizeof(*target));
    if(!target) {
        free(module);
        return NULL;
    }
    target->kind = kind;
    target->from_module = module;
    return target;
}

static int
lex_jer_control(void) {
    struct asn1p_jer_target *targets = NULL, **tail = &targets;
    int token = asn1p_lex_raw();
    int ignored = 0;
    int line = asn1p_lineno;
    struct asn1p_jer_instruction *ins = NULL;

    while(token > 0 && token != TOK_END && token != TOK_ENCODING_CONTROL) {
        int instruction = 0;
        if(token != '[') goto malformed;
        if(jer_read_instruction(NULL, NULL, 0, asn1p_lex_raw,
                                &instruction, &ins, &token) < 0) goto malformed;
        token = asn1p_lex_raw();
        if(!instruction && !ins) ignored = 1;

        for(;;) {
            struct asn1p_jer_target *target = jer_control_target(&token);
            if(!target) goto malformed;
            target->base64 = instruction;
            target->instruction = asn1p_jer_retain(ins);
            if(instruction || ins) {
                *tail = target;
                tail = &target->next;
            } else {
                asn1p_jer_targets_free(target);
            }
            if(token != ',') break;
            token = asn1p_lex_raw();
        }
        asn1p_jer_release(ins);
        ins = NULL;
    }

    if(ignored)
        fprintf(stderr, "WARNING: ENCODING-CONTROL JER specification at "
                "%s:%d contains ignored encoding instructions\n",
                asn1p_parse_debug_filename, line);
    q_push(token, &asn1p_lval);
    asn1p_lval.jer_targets = targets;
    return TOK_jer_control;

malformed:
    asn1p_jer_release(ins);
    free_prefix_tok(token, &asn1p_lval);
    asn1p_jer_targets_free(targets);
    fprintf(stderr, "Invalid ENCODING-CONTROL JER assignment at %s:%d "
            "(X.697 11.1 and 12.1.4)\n", asn1p_parse_debug_filename, line);
    return -1;
}

static int
handle_bracket_prefix(void) {
	int ptok[WRAP_QUEUE - 1];
	YYSTYPE plv[WRAP_QUEUE - 1];
	int n = 0, i;
	int line = asn1p_lineno;
	const char *fn = asn1p_parse_debug_filename
		? asn1p_parse_debug_filename : "<unknown>";

	while(n < WRAP_QUEUE - 2) {
		int tk = lex_merged();
		plv[n] = asn1p_lval;
		ptok[n++] = tk;
		if(tk == ']' || tk <= 0) break;
	}
	if(n == 0 || ptok[n - 1] != ']') {
        int skip = n >= 2 && ptok[1] == ':'
                 && jer_word(ptok[0], &plv[0], "JER") ? 2 : 0;
        if(n == WRAP_QUEUE - 2 && (skip || mod_enc_ref == ENC_JER)
           && (jer_word(ptok[skip], &plv[skip], "TEXT")
               || jer_word(ptok[skip], &plv[skip], "NAME"))) {
            struct asn1p_jer_instruction *ins = NULL;
            int base64, end_token;
            for(i = 0; i < skip; i++) free_prefix_tok(ptok[i], &plv[i]);
            int parsed = jer_read_instruction(ptok + skip, plv + skip, n - skip,
                                              lex_merged, &base64, &ins, &end_token);
            if(parsed < 0) return -1;
            if(!parsed) {
                fprintf(stderr, "WARNING: [JER:TEXT] encoding instruction at %s:%d "
                        "ignored; encodings do not follow it\n", fn, line);
                return SKIP_PREFIX;
            }
            asn1p_lval.jer_instruction = ins;
            return TOK_jer_instruction;
        }
		for(i = 0; i < n; i++) q_push(ptok[i], &plv[i]);
		return '[';
	}

    {
        int explicit_ref = n >= 3 && ptok[0] == TOK_capitalreference
                       && ptok[1] == ':';
        int is_jer = explicit_ref ? !strcmp(plv[0].tv_str, "JER")
                                  : mod_enc_ref == ENC_JER;
        int skip = explicit_ref ? 2 : 0;
        int instruction = is_jer ? jer_base64_instruction(
            ptok + skip, plv + skip, n - 1 - skip) : A1J_BASE64_UNSET;
        if(instruction) {
            for(i = 0; i < n; i++) free_prefix_tok(ptok[i], &plv[i]);
            asn1p_lval.a_int = instruction;
            return TOK_jer_base64;
        }
        if(is_jer) {
            struct asn1p_jer_instruction *ins = NULL;
            int parsed = jer_parse_instruction(ptok + skip, plv + skip,
                                               n - 1 - skip, &ins);
            if(parsed) {
                for(i = 0; i < n; i++) free_prefix_tok(ptok[i], &plv[i]);
                if(parsed < 0) return -1;
                asn1p_lval.jer_instruction = ins;
                return TOK_jer_instruction;
            }
        }
    }

	if(n >= 3 && ptok[0] == TOK_capitalreference && ptok[1] == ':') {
		if(strcmp(plv[0].tv_str, "TAG") == 0) {
			free(plv[0].tv_str);
			for(i = 2; i < n; i++) q_push(ptok[i], &plv[i]);
			return '[';
		} else {
			char desc[96];
			format_prefix_desc(desc, sizeof(desc), ptok, plv, n - 1);
			fprintf(stderr,
			        "WARNING: [%s] encoding instruction at %s:%d "
			        "ignored; encodings do not follow it\n",
			        desc, fn, line);
			for(i = 0; i < n; i++) free_prefix_tok(ptok[i], &plv[i]);
			return SKIP_PREFIX;
		}
	}

	if(mod_enc_ref == ENC_TAG) {
		for(i = 0; i < n; i++) q_push(ptok[i], &plv[i]);
		return '[';
	}

	if(n >= 2 && (ptok[0] == TOK_number || ptok[0] == TOK_UNIVERSAL
	              || ptok[0] == TOK_APPLICATION || ptok[0] == TOK_PRIVATE)) {
		char desc[96];
		format_prefix_desc(desc, sizeof(desc), ptok, plv, n - 1);
		fprintf(stderr,
		        "ASN.1 grammar error at %s:%d: bare tag [%s] is not "
		        "allowed with non-TAG INSTRUCTIONS; write [TAG:%s] "
		        "(X.680 31.2.2)\n",
		        fn, line, desc, desc);
		for(i = 0; i < n; i++) free_prefix_tok(ptok[i], &plv[i]);
		return -1;
	}

	{
		char desc[96];
		format_prefix_desc(desc, sizeof(desc), ptok, plv, n - 1);
		fprintf(stderr,
		        "WARNING: [%s] encoding instruction at %s:%d "
		        "ignored; encodings do not follow it\n",
		        desc, fn, line);
		for(i = 0; i < n; i++) free_prefix_tok(ptok[i], &plv[i]);
		return SKIP_PREFIX;
	}
}

/* Put a token back, before those which are queued. */
static void
q_unshift(int token, const YYSTYPE *lval, char *rtext, int line, int fresh) {
	if(q_count >= QUEUE_SIZE) {	/* cannot happen */
		free(rtext);
		return;
	}
	q_head = (q_head + QUEUE_SIZE - 1) % QUEUE_SIZE;
	q_count++;
	queue[q_head].token = token;
	queue[q_head].lval = *lval;
	queue[q_head].rtext = rtext;
	queue[q_head].line = line;
	queue[q_head].fresh = fresh;
}

const char *
asn1p_lex_wrap_peeked(int *line) {
	if(!peeked_name[0]) return NULL;
	*line = peeked_line;
	return peeked_name;
}

/* The next character of s which is no white-space and in no comment */
static const char *
skip_blank(const char *s) {
	struct brace_scan bs = { 0, 0, 0 };
	for(; *s; s++) {
		if(bs.comment) {
			if(*s == '*' && s[1] == '/') bs.comment--, s++;
			else if(*s == '/' && s[1] == '*') bs.comment++, s++;
		} else if(*s == '-' && s[1] == '-') {
			bs.line = !bs.line;
			s++;
		} else if(bs.line) {
			if(strchr("\n\r\v\f", *s)) bs.line = 0;
		} else if(*s == '/' && s[1] == '*') {
			bs.comment = 1;
			s++;
		} else if(!strchr(" \t\r\v\f\n", *s)) {
			break;
		}
	}
	return s;
}

/*
 * Whether "{...}.&a.&B", the actual parameters and the field names of a
 * TypeFromObject of a ParameterizedObject (X.681 15.1, X.683 9.2), follow:
 * `depth` is 1 after the "{", 0 after actual parameters read as one token.
 * The last field name starts with a capital then; "p{...}.&v" is a value.
 */
static int
type_field_follows(int depth) {
	const char *s = asn1p_lexer_rest();
	struct brace_scan bs = { 0, 0, 0 };
	int upper = 0;

	for(; depth > 0 && *s; s++) {
		/* two characters, so that "--" and "/" "*" are seen */
		char two[3] = { s[0], s[1], 0 };
		if((two[0] == '-' && two[1] == '-' && !bs.str && !bs.comment)
		   || (two[0] == '/' && two[1] == '*' && !bs.str && !bs.line)
		   || (two[0] == '*' && two[1] == '/' && bs.comment)) {
			depth += braces_of(&bs, two);
			s++;
		} else {
			two[1] = 0;
			depth += braces_of(&bs, two);
		}
	}
	while(!depth && *(s = skip_blank(s)) == '.') {
		s = skip_blank(s + 1);
		if(*s != '&') {
			upper = 0;
			break;
		}
		upper = s[1] >= 'A' && s[1] <= 'Z';
		for(s++; *s == '-' ? s[1] != '-'
			: ((*s | 32) >= 'a' && (*s | 32) <= 'z')
				|| (*s >= '0' && *s <= '9'); s++)
			;
	}
	asn1p_lexer_rest_done();
	return upper;
}

/* Whether ".&" follows: the token is then no start of a braced value */
static int
field_follows(void) {
	const char *s = skip_blank(asn1p_lexer_rest());
	int r = *s == '.' && *skip_blank(s + 1) == '&';
	asn1p_lexer_rest_done();
	return r;
}

#define	FIELD_CHAIN	32
/*
 * "obj.&object.&Type", TypeFromObject (X.681 15.1), and "obj.&value",
 * ValueFromObject, are handed to the grammar each as one token: an identifier alone may stand before a Type, so the grammar
 * could not tell the two apart with one token of lookahead.  The current
 * token is an identifier; it is returned as it is, and what was read ahead
 * with it put back, unless ". &field" pairs follow.
 */
static int
object_field_token(void) {
	struct {
		int token, line, fresh;
		YYSTYPE lval;
		char *rtext;
	} ahead[FIELD_CHAIN];
	const YYSTYPE id = asn1p_lval;
	const int id_from_queue = from_queue;
	const int id_line = asn1p_lineno;
	int n = 0, used = 0, i;
	int parobject = 0;	/* "p{...}.&Type" */

	while(n + 2 <= FIELD_CHAIN) {
		for(i = 0; i < 2; i++, n++) {
			ahead[n].token = lex_merged();
			ahead[n].lval = asn1p_lval;
			ahead[n].rtext = ahead[n].token == TOK_realnumber
				? asn1p_value_take_real_text() : NULL;
			ahead[n].line = asn1p_lineno;
			ahead[n].fresh = !from_queue;
			if(i == 0 && ahead[n].token != '.') {
				if(n == 0 && ahead[0].fresh
				   && (ahead[0].token == '{'
				       || ahead[0].token == TOK_tuple
				       || ahead[0].token == TOK_quadruple))
					parobject = type_field_follows(
						ahead[0].token == '{');
				n++;
				goto done;
			}
		}
		if(ahead[n - 1].token == TOK_typefieldreference
		   || ahead[n - 1].token == TOK_valuefieldreference)
			used = n;
		else
			break;
	}
done:
	from_queue = id_from_queue;
	asn1p_lval = id;
	if(asn1p_lineno != id_line) {
		if(!lexer_line) lexer_line = asn1p_lineno;
		asn1p_lineno = id_line;
	}
	for(i = n; i-- > used;)
		q_unshift(ahead[i].token, &ahead[i].lval, ahead[i].rtext,
			ahead[i].line, ahead[i].fresh);
	if(!used) {
		snprintf(peeked_name, sizeof(peeked_name), "%s", id.tv_str);
		peeked_line = id_line;
		return parobject ? TOK_parobject : TOK_identifier;
	}

	{
		char *text = NULL;
		size_t len = 0;
		int type = ahead[used - 1].token == TOK_typefieldreference;
		/* after an object set field no value is taken but a value
		 * set, which is written as a type (X.681 15.5, Table 1) */
		for(i = 0; i < used - 2; i += 2)
			if(ahead[i + 1].token == TOK_typefieldreference)
				type = 1;
		append(&text, &len, id.tv_str);
		for(i = 0; i < used; i += 2) {
			append(&text, &len, ".");
			append(&text, &len, ahead[i + 1].lval.tv_str);
			free(ahead[i + 1].lval.tv_str);
		}
		free(id.tv_str);
		asn1p_lval.tv_str = text;
		return type ? TOK_typefromobject : TOK_valuefromobject;
	}
}

/*
 * The token t follows "FROM ModuleName" in IMPORTS. It is the DefinedValue of
 * an AssignedIdentifier (X.680 13.1), "id", "Module.id" or a parameterized
 * value "id{...}", unless it is the first symbol of the next clause: a symbol
 * is followed by ",", "FROM" or the "{}" of a parameterized reference, and has
 * no ".".
 */
static int
assigned_value(int t) {
	YYSTYPE first = asn1p_lval;
	const int first_from_queue = from_queue;
	const int first_line = asn1p_lineno;
	struct {
		int token, line, fresh;
		YYSTYPE lval;
		char *rtext;
	} ahead[2];
	const int external = t == TOK_typereference || t == TOK_capitalreference;
	int n, i, value;

	if(t != TOK_identifier && !external) return t;

	for(n = 0; n < 2; n++) {
		ahead[n].token = lex_merged();
		ahead[n].lval = asn1p_lval;
		ahead[n].rtext = ahead[n].token == TOK_realnumber
			? asn1p_value_take_real_text() : NULL;
		ahead[n].line = asn1p_lineno;
		ahead[n].fresh = !from_queue;
		if(n == 0 && ahead[0].token != (external ? '.' : '{')) {
			n++;
			break;
		}
	}
	value = external
		? n == 2 && ahead[1].token == TOK_identifier
		: ahead[0].token != ',' && ahead[0].token != TOK_FROM
		  && (ahead[0].token != '{' || ahead[1].token != '}');

	from_queue = first_from_queue;
	asn1p_lval = first;
	if(asn1p_lineno != first_line) {
		if(!lexer_line) lexer_line = asn1p_lineno;
		asn1p_lineno = first_line;
	}
	if(value && external) {
		char *text = NULL;
		size_t len = 0;
		append(&text, &len, first.tv_str);
		append(&text, &len, ".");
		append(&text, &len, ahead[1].lval.tv_str);
		free(first.tv_str);
		free(ahead[1].lval.tv_str);
		asn1p_lval.tv_str = text;
		return TOK_modulevaluereference;
	}
	for(i = n; i-- > 0;)
		q_unshift(ahead[i].token, &ahead[i].lval, ahead[i].rtext,
			ahead[i].line, ahead[i].fresh);
	return value ? TOK_modulevaluereference : t;
}

int
asn1p_lex(void) {
	int t;
again:
	peeked_name[0] = '\0';
	t = lex_merged();

	/*
	 * Not right after "{", unless it follows a name (actual parameters):
	 * the grammar may look at this token before it switches the scanner
	 * to the opaque state, so nothing may be read behind it.
	 */
	if(t == TOK_identifier && ws_depth == 0
	   && (prev_tok != '{' || is_refname(prev_prev)
	       || (!from_queue && field_follows())))
		t = object_field_token();

	if(!from_queue && t == '[' && ws_depth == 0) {
		int r = handle_bracket_prefix();
		if(r == SKIP_PREFIX) goto again;
		if(r < 0) return -1;
		t = r;
	}

	if(t == TOK_DEFINITIONS) {
		mod_enc_ref = ENC_TAG;
		in_mod_hdr = 1;
	} else if(t == TOK_BEGIN || t == TOK_END) {
		if(t == TOK_END) mod_enc_ref = ENC_TAG;
		in_mod_hdr = 0;
	} else if(in_mod_hdr && t == TOK_capitalreference && asn1p_lval.tv_str) {
		if(strcmp(asn1p_lval.tv_str, "TAG") == 0)
			hdr_enc_kind = ENC_TAG;
		else if(strcmp(asn1p_lval.tv_str, "XER") == 0)
			hdr_enc_kind = ENC_XER;
		else if(strcmp(asn1p_lval.tv_str, "JER") == 0)
			hdr_enc_kind = ENC_JER;
		else
			hdr_enc_kind = ENC_OTHER;
	} else if(in_mod_hdr && t == TOK_INSTRUCTIONS
	          && prev_tok == TOK_capitalreference) {
		mod_enc_ref = hdr_enc_kind;
	}

	if(ws_depth > 0) {
		if(t == '{') ws_depth++;
		else if(t == '}') ws_depth--;
	} else if(!from_queue && t == '{' && prev_tok == TOK_SYNTAX
	          && prev_prev == TOK_WITH) {
		ws_depth = 1;
	}

	if(!from_queue && prev_tok == TOK_ENCODING_CONTROL
	   && t == TOK_capitalreference) {
		ec_pending = !strcmp(asn1p_lval.tv_str, "JER") ? 2 : 1;
	}

	/*
	 * The "(" of a constraint, not the "(" of a parenthesized element set,
	 * which is inside the constraint, after an operator, another "(" or
	 * the "{" of an object set: only the first has the table constraint
	 * alternative.
	 */
	if(!from_queue && t == '{' && prev_tok == '(' && prev_prev == TOK_FROM) {
		/* FROM takes a subtype constraint. Queue the first part as opaque
		 * before the parser's lookahead can treat it as a table constraint. */
		int first = asn1p_lex_raw();
		YYSTYPE value = asn1p_lval;
		if(first <= 0) return -1;
		if(first == TOK_cstring || first == TOK_tuple
		   || first == TOK_quadruple || first == '{') {
			if(first == '{') asn1p_lexer_hack_push_opaque_state();
			t = push_braced_value_opaque(first, &value, asn1p_lexer_yytext(),
			                             0, NULL, NULL, 0, NULL, NULL);
		} else if(first == TOK_typereference
		          || first == TOK_capitalreference) {
			/* "{ Module.value, ... }": a list whose first item is an
			 * external value reference (X.680 41.8), not a table
			 * constraint. */
			char *raw1 = strdup(asn1p_lexer_yytext());
			YYSTYPE dot;
			int second = asn1p_lex_raw();
			dot = asn1p_lval;
			if(second <= 0) { free(raw1); return -1; }
			if(second == '.') {
				YYSTYPE name;
				int third = asn1p_lex_raw();
				name = asn1p_lval;
				if(third <= 0) { free(raw1); return -1; }
				if(third == TOK_identifier) {
					t = push_braced_value_opaque(first, &value,
					    raw1, second, &dot, ".",
					    third, &name, asn1p_lexer_yytext());
				} else {
					q_push(first, &value);
					q_push(second, &dot);
					q_push(third, &name);
				}
			} else {
				q_push(first, &value);
				q_push(second, &dot);
			}
			free(raw1);
		} else {
			q_push(first, &value);
		}
	} else if(!from_queue && t == '{' && prev_tok == '(' && prev_prev != '(' && prev_prev != '|'
	   && prev_prev != '^' && prev_prev != ',' && prev_prev != '{'
	   && prev_prev != TOK_UNION
	   && prev_prev != TOK_INTERSECTION && prev_prev != TOK_EXCEPT
	   && prev_prev != TOK_ALL
	   && prev_prev != TOK_SIZE) {
		t = table_object_set();
	} else if(t == ')') {
		objset_open = 0;
	} else if((!from_queue || pset_unread) && is_refname(t)
		  && prev_tok != TOK_PPEQ
		  && prev_tok != TOK_ENCODING_CONTROL && !pset_depth) {
		YYSTYPE lv0 = asn1p_lval;
		pset_unread = 0;
		t = pset_assignment(t, &lv0);
	} else if(t == TOK_opaque && pset_depth) {
		if(pset_first) {
			pset_first = 0;
			memset(&pset_bs, 0, sizeof(pset_bs));
		} else {
			/* a brace in a string or a comment is none (12.6,
			 * 12.14) */
			int d = braces_of(&pset_bs, asn1p_lval.tv_opaque.buf);
			pset_depth += d;
			if(d && pset_depth == 0) {
				YYSTYPE none;
				memset(&none, 0, sizeof(none));
				q_push(')', &none);
			}
		}
	}
	if(imports_at == IMP_MODULE && ws_depth == 0)
		t = assigned_value(t);
	if(t == TOK_IMPORTS) {
		imports_at = IMP_SYMBOLS;
	} else if(t == ';' || t == TOK_BEGIN || t == TOK_END) {
		imports_at = IMP_OUT;
	} else if(imports_at == IMP_SYMBOLS && t == TOK_FROM) {
		imports_at = IMP_FROM;
	} else if(imports_at == IMP_FROM) {
		imports_at = IMP_MODULE;
	} else if(imports_at == IMP_MODULE) {
		imports_at = IMP_SYMBOLS;
	}

	prev_prev = prev_tok;
	prev_tok = t;
	return t;
}

static int
lex_merged(void) {
	int t, n, i;
	YYSTYPE lv;

	from_queue = 0;
	if(q_count) {
		from_queue = !queue[q_head].fresh;
		t = queue[q_head].token;
		asn1p_lval = queue[q_head].lval;
		if(queue[q_head].line) {
			if(!lexer_line) lexer_line = asn1p_lineno;
			asn1p_lineno = queue[q_head].line;
		}
		if(queue[q_head].rtext) {
			asn1p_value_note_real_text(queue[q_head].rtext);
			free(queue[q_head].rtext);
			queue[q_head].rtext = NULL;
		}
		q_head = (q_head + 1) % QUEUE_SIZE;
		q_count--;
		return t;
	}

	if(pop_opaque) {
		pop_opaque = 0;
		asn1p_lexer_hack_pop_state();
	}

	if(ec_pending == 2) {
        ec_pending = 0;
        return lex_jer_control();
    }
    if(ec_pending) {
		ec_pending = 0;
		asn1p_lexer_hack_push_encoding_control();
	}
	t = asn1p_lex_raw();
	if(t != '@') return t;

	/* '@': look at what follows */
	{
		YYSTYPE at_lval = asn1p_lval;
		int dots[WRAP_QUEUE], nd = 0;

		n = 0;
		for(;;) {
			if(pop_opaque) {
		pop_opaque = 0;
		asn1p_lexer_hack_pop_state();
	}

	if(ec_pending) {
		ec_pending = 0;
		asn1p_lexer_hack_push_encoding_control();
	}
	t = asn1p_lex_raw();
			if(!is_dot(t) || nd >= WRAP_QUEUE - 2) break;
			dots[nd++] = t;
			n += (t == TOK_ThreeDots) ? 3 : (t == TOK_TwoDots) ? 2 : 1;
		}
		lv = asn1p_lval;
		if(nd == 0) {
			q_push(t, &lv);
		} else if(n >= 2 && t == TOK_identifier && lv.tv_str) {
			size_t l = strlen(lv.tv_str);
			char *s = malloc(l + (size_t)n);
			if(s) {
				memset(s, '.', (size_t)n - 1);
				memcpy(s + n - 1, lv.tv_str, l + 1);
				free(lv.tv_str);
				lv.tv_str = s;
			}
			{
				YYSTYPE dv = at_lval;
				q_push('.', &dv);
			}
			q_push(t, &lv);
		} else {
			/* Not an AtNotation we merge: the dots as they were */
			for(i = 0; i < nd; i++) {
				YYSTYPE dv = at_lval;
				q_push(dots[i], &dv);
			}
			q_push(t, &lv);
		}
		asn1p_lval = at_lval;
	}
	return '@';
}

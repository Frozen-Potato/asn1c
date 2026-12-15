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
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asn1parser.h"
#include "asn1p_y.h"

int asn1p_lex(void);
int asn1p_lex_raw(void);
void asn1p_lexer_hack_push_opaque_state(void);
void asn1p_lexer_hack_pop_state(void);
const char *asn1p_lexer_yytext(void);
void asn1p_lexer_hack_push_encoding_control(void);
void asn1p_lex_wrap_reset(void);
extern int asn1p_lineno;

#define	WRAP_QUEUE	64

static struct {
	int token;
	YYSTYPE lval;
} queue[WRAP_QUEUE];
static int q_head, q_count;
static int prev_tok, prev_prev;	/* the tokens returned before this one */
static int from_queue;		/* the current token came from the queue */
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

void
asn1p_lex_wrap_reset(void) {
	q_head = q_count = 0;
	prev_tok = prev_prev = objset_open = pop_opaque = 0;
	pset_depth = pset_first = 0;
	mod_enc_ref = ENC_TAG;
	in_mod_hdr = hdr_enc_kind = ws_depth = ec_pending = 0;
}

static void
q_push(int token, const YYSTYPE *lval) {
	int at;
	if(q_count >= WRAP_QUEUE) return;	/* cannot happen */
	at = (q_head + q_count++) % WRAP_QUEUE;
	queue[at].token = token;
	queue[at].lval = *lval;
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
	YYSTYPE none;

	memset(&none, 0, sizeof(none));
	memset(&lv2, 0, sizeof(lv2));
	memset(&lv3, 0, sizeof(lv3));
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
		}
		s2 = token_text(t2, &lv2);
	} else if(t1 != '(' && t1 != '{') {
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
	append(&text, &len, " ");
	if(t1 == '{') asn1p_lexer_hack_push_opaque_state();
	if(t2 == '{') asn1p_lexer_hack_push_opaque_state();
	if(t3 == '{') asn1p_lexer_hack_push_opaque_state();
	if(is_refname(t1)) free(lv1.tv_str);
	if(t2 && is_refname(t2)) free(lv2.tv_str);
	if(t3 && is_refname(t3)) free(lv3.tv_str);
	if(!text) return '{';
	{
		YYSTYPE lv;
		memset(&lv, 0, sizeof(lv));
		lv.tv_opaque.buf = text;
		lv.tv_opaque.len = (int)len;
		q_push(TOK_BY, &none);
		q_push('{', &none);
		q_push(TOK_opaque, &lv);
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
static int
pset_assignment(int t0, const YYSTYPE *lv0) {
	int tk[40], n = 0, i, ok = 0, colon = 0;
	YYSTYPE lvs[40];
	int t;
	char *text = NULL;
	size_t len = 0;
	const char *s1;
	int cls, ppeq, brace;

#define NEXT() do { if(n >= 38) goto fail; t = asn1p_lex_raw(); \
	tk[n] = t; lvs[n] = asn1p_lval; n++; } while(0)
	NEXT();
	if(t != '{') goto fail;
	NEXT();
	if(!is_refname(t)) goto fail;
	NEXT();
	if(t != ':') goto fail;
	colon = 1;
	for(;;) {
		NEXT();
		if(t == '}') break;
		if(t != ',' && t != ':' && !is_refname(t)
		   && t != TOK_identifier)
			goto fail;
	}
	NEXT(); cls = n - 1;
	if(!is_refname(t)) goto fail;
	NEXT(); ppeq = n - 1;
	if(t != TOK_PPEQ) goto fail;
	NEXT(); brace = n - 1;
	if(t != '{') goto fail;
	(void)colon; (void)cls; (void)ppeq; (void)brace;
	/* the first token of the set specification */
	{
		YYSTYPE b;
		int tb = asn1p_lex_raw();
		b = asn1p_lval;
		s1 = token_text(tb, &b);
		if(!s1 || (tb != '(' && tb != '{' && !is_refname(tb))) {
			if(n < 38) { tk[n] = tb; lvs[n] = b; n++; }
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
		if(is_refname(tb)) free(b.tv_str);
	}
	if(!text) goto fail;
	ok = 1;
fail:
	if(!ok) {
		for(i = 0; i < n; i++) q_push(tk[i], &lvs[i]);
		asn1p_lval = *lv0;
		return t0;
	}
	/* Name { params } ::= Class ( CONSTRAINED BY { text */
	for(i = 0; i < cls; i++) q_push(tk[i], &lvs[i]);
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
		for(i = 0; i < n; i++) q_push(ptok[i], &plv[i]);
		return '[';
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

int
asn1p_lex(void) {
	int t;
again:
	t = lex_merged();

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
		ec_pending = 1;
	}

	/*
	 * The "(" of a constraint, not the "(" of a parenthesized element set,
	 * which is inside the constraint, after an operator, another "(" or
	 * the "{" of an object set: only the first has the table constraint
	 * alternative.
	 */
	if(!from_queue && t == '{' && prev_tok == '(' && prev_prev != '(' && prev_prev != '|'
	   && prev_prev != '^' && prev_prev != ',' && prev_prev != '{'
	   && prev_prev != TOK_UNION
	   && prev_prev != TOK_INTERSECTION && prev_prev != TOK_EXCEPT
	   && prev_prev != TOK_ALL
	   && prev_prev != TOK_FROM && prev_prev != TOK_SIZE) {
		t = table_object_set();
	} else if(t == '{' && objset_open && prev_tok == TOK_opaque) {
		fprintf(stderr,
			"ASN.1 grammar error: a component relation constraint "
			"takes a defined object set, not an object set "
			"expression: ComponentRelationConstraint ::= "
			"\"{\" DefinedObjectSet \"}\" \"{\" AtNotation "
			"\",\" + \"}\" (X.682 10.3)\n");
		return -1;
	} else if(t == ')') {
		objset_open = 0;
	} else if(!from_queue && is_refname(t) && prev_tok != TOK_PPEQ
		  && prev_tok != TOK_ENCODING_CONTROL && !pset_depth) {
		YYSTYPE lv0 = asn1p_lval;
		t = pset_assignment(t, &lv0);
	} else if(t == TOK_opaque && pset_depth) {
		if(pset_first) {
			pset_first = 0;
		} else if(asn1p_lval.tv_opaque.len == 1
			  && asn1p_lval.tv_opaque.buf[0] == '{') {
			pset_depth++;
		} else if(asn1p_lval.tv_opaque.len == 1
			  && asn1p_lval.tv_opaque.buf[0] == '}') {
			if(--pset_depth == 0) {
				YYSTYPE none;
				memset(&none, 0, sizeof(none));
				q_push(')', &none);
			}
		}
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
		from_queue = 1;
		t = queue[q_head].token;
		asn1p_lval = queue[q_head].lval;
		q_head = (q_head + 1) % WRAP_QUEUE;
		q_count--;
		return t;
	}

	if(pop_opaque) {
		pop_opaque = 0;
		asn1p_lexer_hack_pop_state();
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

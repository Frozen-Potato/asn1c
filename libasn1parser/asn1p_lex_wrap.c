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
 */
#include <stdlib.h>
#include <string.h>

#include "asn1parser.h"
#include "asn1p_y.h"

int asn1p_lex(void);
int asn1p_lex_raw(void);
void asn1p_lex_wrap_reset(void);

#define	WRAP_QUEUE	8

static struct {
	int token;
	YYSTYPE lval;
} queue[WRAP_QUEUE];
static int q_head, q_count;

void
asn1p_lex_wrap_reset(void) {
	q_head = q_count = 0;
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

int
asn1p_lex(void) {
	int t, n, i;
	YYSTYPE lv;

	if(q_count) {
		t = queue[q_head].token;
		asn1p_lval = queue[q_head].lval;
		q_head = (q_head + 1) % WRAP_QUEUE;
		q_count--;
		return t;
	}

	t = asn1p_lex_raw();
	if(t != '@') return t;

	/* '@': look at what follows */
	{
		YYSTYPE at_lval = asn1p_lval;
		int dots[WRAP_QUEUE], nd = 0;

		n = 0;
		for(;;) {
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

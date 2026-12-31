%{

#include <string.h>
#include <errno.h>
#include <assert.h>
#include <ctype.h>

#include "asn1parser.h"
#include "asn1p_y.h"

/* the scanner proper; asn1p_lex() (asn1p_lex_wrap.c) merges the dots of an AtNotation */
#define YY_DECL int asn1p_lex_raw(void)
int asn1p_lex_raw(void);
int asn1p_lex(void);
void asn1p_lexer_hack_push_opaque_state(void);		/* Used in .y */
void asn1p_lexer_hack_pop_state(void);
const char *asn1p_lexer_yytext(void);
void asn1p_lexer_hack_enable_with_syntax(void);		/* Used in .y */
void asn1p_lexer_hack_push_encoding_control(void);	/* Used in .y */
int asn1p_lex_wrap_after_settings(void);		/* asn1p_lex_wrap.c */
const char *asn1p_lexer_rest(void);		/* used there too */
void asn1p_lexer_rest_done(void);

#define	YY_FATAL_ERROR(msg)	do {			\
		fprintf(stderr,				\
			"lexer error at line %d, "	\
			"text \"%s\"\n",		\
			yylineno, yytext);		\
		exit(1);				\
	} while(0)

int asn1p_lexer_pedantic_1990 = 0;
int asn1p_lexer_types_year = 0;
int asn1p_lexer_constructs_year = 0;
int asn1p_lexer_extended_values = 0;

int asn1p_as_pointer;

static int _lex_time_word(const char *s);
static asn1c_integer_t _lex_atoi(const char *ptr), _lex_digits(const char *ptr);
static double          _lex_atod(const char *ptr);
static int           _lex_numtok(int tok, int allow_dot), _lex_minus_zero(void), _lex_empty_bithex(void);
static int           _lex_commented_tuple(void);
int		asn1p_lexer_body_is_objects(void);	/* asn1p_lex_wrap.c */
static int           ec_in_str, ec_in_dash, ec_in_blk;
static void          _lex_ec_scan(const char *s, int len);
/* A comment or a string in the text of braces, see _lex_opaque_scan() */
static int           op_str, op_line, op_depth;
static void          _lex_opaque_scan(const char *s, int len);
static int           _lex_opaque_in_text(void);

/*
 * Check that the type is defined in the year of the standard choosen.
 */
#define	TYPE_LIFETIME(fyr, lyr)				\
	(!asn1p_lexer_types_year			\
	|| (fyr && fyr <= asn1p_lexer_types_year)	\
	|| (lyr && lyr  > asn1p_lexer_types_year))

/*
 * Check the the construction (or concept, i.e. CLASS) is defined in
 * a given year.
 */
#define	CONSTRUCT_LIFETIME(fyr, lyr)			\
	(!asn1p_lexer_constructs_year			\
	|| (fyr && fyr <= asn1p_lexer_constructs_year)	\
	|| (lyr && lyr  > asn1p_lexer_constructs_year))

/*
 * Append quoted string.
 */
#define	QAPPEND(text, tlen)	do {				\
		char *prev_text = asn1p_lval.tv_opaque.buf;	\
		int prev_len = asn1p_lval.tv_opaque.len;	\
		char *p;					\
								\
		p = malloc((tlen) + prev_len + 1);		\
		if(p == NULL) return -1;			\
								\
		if(prev_text) memcpy(p, prev_text, prev_len);	\
		memcpy(p + prev_len, text, tlen);		\
		p[prev_len + (tlen)] = '\0';			\
								\
		free(asn1p_lval.tv_opaque.buf);			\
		asn1p_lval.tv_opaque.buf = p;			\
		asn1p_lval.tv_opaque.len = (tlen) + prev_len;	\
	} while(0)

%}

%option	never-interactive
%option	noinput 
%option	noyywrap stack
/* Performance penalty is OK */
%option yylineno	
/* Controlled from within application */
%option debug		

%pointer

%x dash_comment
%x idash_comment
%x cpp_comment
%x quoted
%x opaque
%x encoding_control
%x with_syntax
%x extended_values

/* Newline */
NL	[\r\v\f\n]
/* White-space */
WSP	[\t\r\v\f\n ]

%%

<INITIAL>"\xef\xbb\xbf"		return UTF8_BOM;

-{3,}/[\r\n]	/* Immediately terminated long comment */
-{3,}/[^-\r\n]	yy_push_state(idash_comment);	/* Incorrect, but acceptable */
<idash_comment>{
	-{3,}	yy_pop_state(); /* Acceptable end of comment */
}

--<[ \t]*ASN1C.RepresentAsPointer[ \t]*>--	asn1p_as_pointer = 1;

<extended_values>{
    "#BIT STRING"    {
        yy_pop_state();
        return TOK_ExtValue_BIT_STRING;
    }
}

<INITIAL,with_syntax>--		yy_push_state(dash_comment);
<dash_comment,idash_comment>{

	{NL}	yy_pop_state();

	--	yy_pop_state();	/* End of comment */
	-	/* Eat single dash */
	[^\r\v\f\n-]+	/* Eat */
}

<INITIAL,cpp_comment,with_syntax>"/*"		yy_push_state(cpp_comment);
<cpp_comment>{
	[^*/<]	/* Eat */
	"*/"	yy_pop_state();
	.	/* Eat */
}


	/*
	 * This is state is being set from corresponding .y module when
	 * higher-level data is necessary to make proper parsing of the
	 * underlying data. Thus, we enter the <opaque> state and save
	 * everything for later processing.
	 */
<opaque>{

	"{"	{
			if(!_lex_opaque_in_text()) yy_push_state(opaque);
			asn1p_lval.tv_opaque.buf = strdup(yytext);
			asn1p_lval.tv_opaque.len = yyleng;
			return TOK_opaque;
		}

	"}"	{
			if(!_lex_opaque_in_text()) yy_pop_state();
			asn1p_lval.tv_opaque.buf = strdup(yytext);
			asn1p_lval.tv_opaque.len = yyleng;
			return TOK_opaque;
		}

	[^{}:=]+	{
			_lex_opaque_scan(yytext, yyleng);
			asn1p_lval.tv_opaque.buf = strdup(yytext);
			asn1p_lval.tv_opaque.len = yyleng;
			return TOK_opaque;
		}

	"::="	{
			if(_lex_opaque_in_text()) {
				asn1p_lval.tv_opaque.buf = strdup(yytext);
				asn1p_lval.tv_opaque.len = yyleng;
				return TOK_opaque;
			}
			fprintf(stderr,
				"ASN.1 Parser synchronization failure: "
				"\"%s\" at line %d must not appear "
				"inside value definition\n",
				yytext, yylineno);
			return -1;
		}

	[:=]	{
			asn1p_lval.tv_opaque.buf = strdup(yytext);
			asn1p_lval.tv_opaque.len = yyleng;
			return TOK_opaque;
		}

	}

\"[^\"]*		{
			asn1p_lval.tv_opaque.buf = 0;
			asn1p_lval.tv_opaque.len = 0;
			QAPPEND(yytext+1, yyleng-1);
			yy_push_state(quoted);
		}
<quoted>{

	\"\"	{ QAPPEND(yytext, yyleng-1); }	/* Add a single quote */
	[^\"]+	{ QAPPEND(yytext, yyleng); }

	\"	{
			yy_pop_state();
			/* Do not append last quote:
			// QAPPEND(yytext, yyleng); */

			if(asn1p_lexer_pedantic_1990
			&& strchr(yytext, '\n')) {
				fprintf(stderr, "%s: "
				"Newlines are prohibited by ASN.1:1990\n",
				asn1p_lval.tv_opaque.buf);
				return -1;
			}

			/*
			 * The string of SETTINGS is a "simplestring"
			 * (X.680 12.16), any other one a "cstring" (12.14.1).
			 */
			{
				int len = asn1p_lval.tv_opaque.len;
				asn1p_lval.tv_opaque.len = asn1p_lex_wrap_after_settings()
					? (int)asn1p_simplestring_fold(asn1p_lval.tv_opaque.buf,
						(size_t)len)
					: (int)asn1p_cstring_fold(asn1p_lval.tv_opaque.buf,
						(size_t)len);
				asn1p_lval.tv_opaque.folded
					= asn1p_lval.tv_opaque.len != len;
			}

			return TOK_cstring;
		}

	}

<encoding_control>{
	ENCODING-CONTROL	{
			if(!ec_in_str && !ec_in_dash && !ec_in_blk) {
				const char *s = "ENCODING-CONTROL";
				const char *p = s + sizeof("ENCODING-CONTROL") - 2;
				for(; p >= s; p--) unput(*p);
				yy_pop_state();
			}
		}
	END	if(!ec_in_str && !ec_in_dash && !ec_in_blk) { unput('D'); unput('N'); unput('E'); yy_pop_state(); }
	[^{} \t\r\v\f\n]+	_lex_ec_scan(yytext, yyleng);
	[[:alnum:]]+
	.	_lex_ec_scan(yytext, yyleng);
	"\n"	ec_in_dash = 0;
	}

'[0-9A-F \t\r\v\f\n]+'H {
		/* " \t\r\n" weren't allowed in ASN.1:1990. */
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_hstring;
	}

'[01 \t\r\v\f\n]+'B	{
		/* " \t\r\n" weren't allowed in ASN.1:1990. */
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_bstring;
	}


-[1-9][0-9]*	{
		asn1p_lval.a_int = _lex_atoi(yytext);
		if(errno == ERANGE)
			return -1;
		return _lex_numtok(TOK_number_negative, 1);
	}

[1-9][0-9]*	{
		asn1p_lval.a_int = _lex_atoi(yytext);
		if(errno == ERANGE)
			return -1;
		return _lex_numtok(TOK_number, 1);
	}

"0"	{
		asn1p_lval.a_int = _lex_atoi(yytext);
		if(errno == ERANGE)
			return -1;
		return _lex_numtok(TOK_number, 1);
	}

[-+]?[0-9]+[.]?([eE][-+]?)?[0-9]+ {
		asn1p_lval.a_dbl = _lex_atod(yytext);
		if(errno == ERANGE)
			return -1;
		return _lex_numtok(TOK_realnumber, strpbrk(yytext, ".eE") == NULL);
	}

ABSENT			return TOK_ABSENT;
ALL			return TOK_ALL;
ANY			{
				/* Appeared in 1990, removed in 1997 */
				if(TYPE_LIFETIME(1990, 1997))
					return TOK_ANY;	
				fprintf(stderr, "Keyword \"%s\" at line %d "
					"is obsolete\n", yytext, yylineno);
				REJECT;
			}
APPLICATION		return TOK_APPLICATION;
AUTOMATIC		return TOK_AUTOMATIC;
BEGIN			{
        if(asn1p_lexer_extended_values) {
            yy_push_state(extended_values);
        }
        return TOK_BEGIN;
    }
BIT			return TOK_BIT;
BMPString		{
				if(TYPE_LIFETIME(1994, 0))
					return TOK_BMPString;
				REJECT;
			}
BOOLEAN			return TOK_BOOLEAN;
BY			return TOK_BY;
CHARACTER		return TOK_CHARACTER;
CHOICE			return TOK_CHOICE;
CLASS			return TOK_CLASS;
COMPONENT		return TOK_COMPONENT;
COMPONENTS		return TOK_COMPONENTS;
CONSTRAINED		return TOK_CONSTRAINED;
CONTAINING		return TOK_CONTAINING;
DEFAULT			return TOK_DEFAULT;
DEFINED			{
				/* Appeared in 1990, removed in 1997 */
				if(TYPE_LIFETIME(1990, 1997))
					return TOK_DEFINED;
				fprintf(stderr, "Keyword \"%s\" at line %d "
					"is obsolete\n", yytext, yylineno);
				/* Deprecated since */
				REJECT;
			}
DEFINITIONS		return TOK_DEFINITIONS;
EMBEDDED		return TOK_EMBEDDED;
ENCODED			return TOK_ENCODED;
ENCODING-CONTROL	return TOK_ENCODING_CONTROL;
END			{
		    if(YYSTATE == extended_values) {
                yy_pop_state();
            }
            return TOK_END;
        }
ENUMERATED		return TOK_ENUMERATED;
EXCEPT			return TOK_EXCEPT;
EXPLICIT		return TOK_EXPLICIT;
EXPORTS			return TOK_EXPORTS;
EXTENSIBILITY		return TOK_EXTENSIBILITY;
EXTERNAL		return TOK_EXTERNAL;
FALSE			return TOK_FALSE;
FROM			return TOK_FROM;
GeneralizedTime		return TOK_GeneralizedTime;
GeneralString		return TOK_GeneralString;
GraphicString		return TOK_GraphicString;
IA5String		return TOK_IA5String;
IDENTIFIER		return TOK_IDENTIFIER;
IMPLICIT		return TOK_IMPLICIT;
IMPLIED			return TOK_IMPLIED;
IMPORTS			return TOK_IMPORTS;
INCLUDES		return TOK_INCLUDES;
INSTANCE		return TOK_INSTANCE;
INSTRUCTIONS		return TOK_INSTRUCTIONS;
INTEGER			return TOK_INTEGER;
INTERSECTION		return TOK_INTERSECTION;
ISO646String		return TOK_ISO646String;
MAX			return TOK_MAX;
MIN			return TOK_MIN;
MINUS-INFINITY		{ asn1p_lval.a_dbl = strtod("-inf", 0); return TOK_realnumber; }
NULL			return TOK_NULL;
NumericString		return TOK_NumericString;
OBJECT			return TOK_OBJECT;
ObjectDescriptor	return TOK_ObjectDescriptor;
OCTET			return TOK_OCTET;
OF			return TOK_OF;
OPTIONAL		return TOK_OPTIONAL;
PATTERN			return TOK_PATTERN;
PDV			return TOK_PDV;
PLUS-INFINITY		{ asn1p_lval.a_dbl = strtod("inf", 0); return TOK_realnumber; }
PRESENT			return TOK_PRESENT;
PrintableString		return TOK_PrintableString;
PRIVATE			return TOK_PRIVATE;
REAL			return TOK_REAL;
RELATIVE-OID		return TOK_RELATIVE_OID;
SEQUENCE		return TOK_SEQUENCE;
SET			return TOK_SET;
SIZE			return TOK_SIZE;
STRING			return TOK_STRING;
SYNTAX			return TOK_SYNTAX;
T61String		return TOK_T61String;
TAGS			return TOK_TAGS;
TeletexString		return TOK_TeletexString;
TRUE			return TOK_TRUE;
UNION			return TOK_UNION;
UNIQUE			return TOK_UNIQUE;
UNIVERSAL		return TOK_UNIVERSAL;
UniversalString		{
				if(TYPE_LIFETIME(1994, 0))
					return TOK_UniversalString;
				REJECT;
			}
UTCTime			return TOK_UTCTime;
UTF8String		{
				if(TYPE_LIFETIME(1994, 0))
					return TOK_UTF8String;
				REJECT;
			}
VideotexString		return TOK_VideotexString;
VisibleString		return TOK_VisibleString;
WITH			return TOK_WITH;


<INITIAL,with_syntax>&[A-Z][A-Za-z0-9]*([-][A-Za-z0-9]+)*	{
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_typefieldreference;
	}

<INITIAL,with_syntax>&[a-z][a-zA-Z0-9]*([-][a-zA-Z0-9]+)*	{
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_valuefieldreference;
	}


[a-z][a-zA-Z0-9]*([-][a-zA-Z0-9]+)*	{
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_identifier;
	}

	/*
	 * objectclassreference
	 */
<INITIAL,extended_values>[A-Z][A-Z0-9]*([-][A-Z0-9]+)*	{
		if(!strcmp(yytext, "NOT-A-NUMBER")) { asn1p_lval.a_dbl = strtod("nan", 0); return TOK_realnumber; }
		if(_lex_time_word(yytext)) return _lex_time_word(yytext);
		asn1p_lval.tv_str = strdup(yytext); return TOK_capitalreference;
	}

	/*
	 * typereference, modulereference
	 * NOTE: TOK_objectclassreference must be combined
	 * with this token to produce true typereference.
	 */
[A-Z][A-Za-z0-9]*([-][A-Za-z0-9]+)*	{
		if(_lex_time_word(yytext)) return _lex_time_word(yytext);
		asn1p_lval.tv_str = strdup(yytext);
		return TOK_typereference;
	}

<INITIAL,extended_values>"::="		return TOK_PPEQ;

"..."		return TOK_ThreeDots;
".."		return TOK_TwoDots;

<with_syntax>{

	[A-Z][A-Za-z0-9]*([-][A-Za-z0-9]+)*	{
				asn1p_lval.tv_str = strdup(yytext);
				return TOK_Literal;
			}

	","		{
				asn1p_lval.tv_str = strdup(yytext);
				return TOK_Literal;
			}

	"{"		{
				yy_push_state(with_syntax);
				asn1p_lval.tv_str = strdup(yytext);
				return TOK_Literal;
			}

	"["		return '[';
	"]"		return ']';

	{WSP}+		{
			asn1p_lval.tv_opaque.buf = strdup(yytext);
			asn1p_lval.tv_opaque.len = yyleng;
			return TOK_whitespace;
			}

	"}"		{
				yy_pop_state();
				if(YYSTATE == with_syntax) {
					asn1p_lval.tv_str = strdup(yytext);
					return TOK_Literal;
				} else {
					return '}';
				}
			}

}


<INITIAL,extended_values>{WSP}+	/* Ignore whitespace */


[{][\t\r\v\f\n ]*[0-7][,][\t\r\v\f\n ]*[0-9]+[\t\r\v\f\n ]*[}]	{
		asn1c_integer_t v1 = -1, v2 = -1;
		char *p;
		for(p = yytext; *p; p++)
			if(*p >= '0' && *p <= '9')
			{ v1 = _lex_digits(p); break; }
		while(*p >= '0' && *p <= '9') p++;	/* Skip digits */
		for(; *p; p++) if(*p >= '0' && *p <= '9')
			{ v2 = _lex_digits(p); break; }
		if(v1 < 0 || v1 > 7) {
			/* Not a Tuple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		if(v2 < 0 || v2 > 15) {
			/* Not a Tuple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		asn1p_lval.a_int = (v1 << 4) + v2;
		return TOK_tuple;
	}

[{][\t\r\v\f\n ]*[0-9]+[,][\t\r\v\f\n ]*[0-9]+[,][\t\r\v\f\n ]*[0-9]+[,][\t\r\v\f\n ]*[0-9]+[\t\r\v\f\n ]*[}]	{
		asn1c_integer_t v1 = -1, v2 = -1, v3 = -1, v4 = -1;
		char *p;
		for(p = yytext; *p; p++)
			if(*p >= '0' && *p <= '9')
			{ v1 = _lex_digits(p); break; }
		while(*p >= '0' && *p <= '9') p++;	/* Skip digits */
		for(; *p; p++) if(*p >= '0' && *p <= '9')
			{ v2 = _lex_digits(p); break; }
		while(*p >= '0' && *p <= '9') p++;
		for(; *p; p++) if(*p >= '0' && *p <= '9')
			{ v3 = _lex_digits(p); break; }
		while(*p >= '0' && *p <= '9') p++;
		for(; *p; p++) if(*p >= '0' && *p <= '9')
			{ v4 = _lex_digits(p); break; }
		if(v1 < 0 || v1 > 127) {
			/* Not a Quadruple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		if(v2 < 0 || v2 > 255) {
			/* Not a Quadruple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		if(v3 < 0 || v3 > 255) {
			/* Not a Quadruple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		if(v4 < 0 || v4 > 255) {
			/* Not a Quadruple (e.g. a SEQUENCE OF value { 1, 20 }):
			 * give back all but the brace, parse as a value. */
			yyless(1);
			return '{';
		}
		asn1p_lval.a_int = (v1 << 24) | (v2 << 16) | (v3 << 8) | v4;
		return TOK_quadruple;
	}


"[["        return TOK_VBracketLeft;
"]]"        return TOK_VBracketRight;

[(){},;:|!.&@\[\]^]	{
		if(yytext[0] == '{') {
			int rn = _lex_commented_tuple();
			if(rn) return rn;
		}
		return yytext[0];
	}

[^A-Za-z0-9:=,{}<.@()[]'\"|&^*;!-] {
		if(TYPE_LIFETIME(1994, 0))
			fprintf(stderr, "ERROR: ");
		fprintf(stderr,
		"Symbol '%c' at line %d is prohibited "
		"by ASN.1:1994 and ASN.1:1997\n",
			yytext[0], yylineno);
		if(TYPE_LIFETIME(1994, 0))
			return -1;
	}

<*>.	{
		int rn = _lex_minus_zero();
		if(rn) return rn;
		rn = _lex_empty_bithex();
		if(rn) return rn;
		/* the open end of a value range, 1<..2 and 1..<2 (X.680 51.4.3) */
		if(yytext[0] == '<') return '<';
		fprintf(stderr,
			"Unexpected token at line %d: \"%s\"\n",
			yylineno, yytext);
		while(YYSTATE != INITIAL)
			yy_pop_state();
		if(0) {
			yy_top_state();	/* Just to use this function. */
			yy_fatal_error("Parse error");
		}
		return -1;
}

<*><<EOF>>      {
		while(YYSTATE != INITIAL)
			yy_pop_state();
		yyterminate();
	}


%%

/*
 * Very dirty but wonderful hack allowing to rule states from within .y file.
 */
/* A parse which failed leaves its states behind: the next one starts afresh. */
void
asn1p_lexer_hack_reset(void) {
	yy_start_stack_ptr = 0;
	BEGIN(INITIAL);
}

void asn1p_lexer_hack_push_opaque_state() {
	op_str = op_line = op_depth = 0;
	yy_push_state(opaque);
}
void asn1p_lexer_hack_pop_state(void) { yy_pop_state(); }
const char *asn1p_lexer_yytext(void) { return yytext; }

/*
 * The input which follows the last token, for a look ahead which leaves the
 * scanner as it is; asn1p_lexer_rest_done() ends it.
 */
const char *asn1p_lexer_rest(void) {
	yytext[yyleng] = yy_hold_char;
	return yytext + yyleng;
}
void asn1p_lexer_rest_done(void) { yytext[yyleng] = '\0'; }

/*
 * Another hack which disables recognizing some tokens when inside WITH SYNTAX.
 */
void asn1p_lexer_hack_enable_with_syntax() { yy_push_state(with_syntax); }

/*
 * The text of braces is read in pieces which end at "{", "}", ":" and "=".
 * Follow its strings and comments, so that one of these inside them is only
 * text (X.680 12.6, 12.14): a line comment ends at "--" or at the end of the
 * line, block comments nest.
 */
static void
_lex_opaque_scan(const char *s, int len) {
	int i;
	for(i = 0; i < len; i++) {
		char c = s[i];
		char n = i + 1 < len ? s[i + 1] : 0;
		if(op_str) {
			if(c == '"') op_str = 0;
		} else if(op_depth) {
			if(c == '/' && n == '*') {
				op_depth++;
				i++;
			} else if(c == '*' && n == '/') {
				op_depth--;
				i++;
			}
		} else if(c == '-' && n == '-') {
			op_line = !op_line;	/* "----" is an empty comment */
			i++;
		} else if(op_line) {
			if(c == '\n' || c == '\r' || c == '\v' || c == '\f')
				op_line = 0;
		} else if(c == '"') {
			op_str = 1;
		} else if(c == '/' && n == '*') {
			op_depth = 1;
			i++;
		}
	}
}

static int
_lex_opaque_in_text(void) {
	return op_str || op_line || op_depth;
}

static int ec_in_str, ec_in_dash, ec_in_blk;

static void
_lex_ec_scan(const char *s, int len) {
	int i;
	for(i = 0; i < len; i++) {
		if(ec_in_dash) continue;
		if(ec_in_blk) {
			if(s[i] == '*' && i + 1 < len && s[i + 1] == '/') {
				ec_in_blk = 0;
				i++;
			}
			continue;
		}
		if(ec_in_str) {
			if(s[i] == '"') ec_in_str = 0;
			continue;
		}
		if(s[i] == '"') {
			ec_in_str = 1;
		} else if(s[i] == '-' && i + 1 < len && s[i + 1] == '-') {
			ec_in_dash = 1;
			i++;
		} else if(s[i] == '/' && i + 1 < len && s[i + 1] == '*') {
			ec_in_blk = 1;
			i++;
		}
	}
}

/* Yet another */
void asn1p_lexer_hack_push_encoding_control() {
	ec_in_str = ec_in_dash = ec_in_blk = 0;
	yy_push_state(encoding_control);
}

/* The reserved words of the time types (X.680 12.38), which no reference is. */
static int
_lex_time_word(const char *s) {
	if(!strcmp(s, "TIME")) return TOK_TIME;
	if(!strcmp(s, "DATE")) return TOK_DATE;
	if(!strcmp(s, "TIME-OF-DAY")) return TOK_TIME_OF_DAY;
	if(!strcmp(s, "DATE-TIME")) return TOK_DATE_TIME;
	if(!strcmp(s, "DURATION")) return TOK_DURATION;
	if(!strcmp(s, "SETTINGS")) return TOK_SETTINGS;
	return 0;
}

static asn1c_integer_t
_lex_atoi(const char *ptr) {
	asn1c_integer_t value = 0;
	errno = 0;
	if(asn1p_atoi(ptr, &value)) {
		fprintf(stderr,
			"Value \"%s\" at line %d is too large "
			"for this compiler! Please contact the asn1c author.\n",
			ptr, yylineno);
		errno = ERANGE;
	}
	return value;
}

static asn1c_integer_t
_lex_digits(const char *ptr) {
	asn1c_integer_t v = 0;
	for(; *ptr >= '0' && *ptr <= '9'; ptr++)
		if(v <= 1000) v = v * 10 + (*ptr - '0');	/* saturates, only range-checked */
	return v;
}

static double
_lex_atod(const char *ptr) {
	double value;
	errno = 0;
	value = strtod(ptr, 0);
	if(errno == ERANGE) {
		/* Beyond a double: a valid realnumber (X.680 12.9), see asn1p_value_real_clamp() */
		value = asn1p_value_real_clamp(ptr, value);
		errno = 0;
		asn1p_value_note_real_text(ptr);
	} else if(errno) {
		fprintf(stderr,
			"Value \"%s\" at line %d is outside of `double` range "
			"in this compiler! Please contact the asn1c author.\n",
			ptr, yylineno);
		errno = ERANGE;
	} else {
		/* The digits as written, kept for asn1p_value_fromdouble() */
		asn1p_value_note_real_text(ptr);
	}
	return value;
}

/*
 * X.680 12.9: a realnumber is digits, an optional "." with optional digits,
 * and an optional exponent ("1.5E0", "15e-1", "2.e3"). The scanner rules
 * match the shorter forms; these read what follows the token just matched
 * (the whole input is in memory, see asn1p_parse_buffer) and widen it.
 * _lex_real_tail() returns how many characters after offset `start` continue
 * the number, or 0.
 */
#define	LEX_AHEAD(i)	((i) == 0 ? yy_hold_char : yy_c_buf_p[(i)])
#define	LEX_ISDIGIT(c)	((c) >= '0' && (c) <= '9')

static int
_lex_real_tail(int start, int allow_dot) {
	int p = start, q, dot = 0;
	if(allow_dot && LEX_AHEAD(p) == '.') {
		if(LEX_ISDIGIT(LEX_AHEAD(p + 1))) {
			p++;
			while(LEX_ISDIGIT(LEX_AHEAD(p))) p++;
		} else if(LEX_AHEAD(p + 1) == 'e' || LEX_AHEAD(p + 1) == 'E') {
			p++;	/* "2.e3": only with an exponent */
			dot = 1;
		} else {
			int c = LEX_AHEAD(p + 1);
			/* "2." alone (12.9), not "2..5" or "2.x" */
			if(c == 0 || c == ' ' || c == '\t' || c == '\r' || c == '\n'
			   || c == ',' || c == ')' || c == '}' || c == '|')
				return p + 1 - start;
		}
	}
	if(LEX_AHEAD(p) == 'e' || LEX_AHEAD(p) == 'E') {
		q = p + 1;
		if(LEX_AHEAD(q) == '+' || LEX_AHEAD(q) == '-') q++;
		if(LEX_ISDIGIT(LEX_AHEAD(q))) {
			while(LEX_ISDIGIT(LEX_AHEAD(q))) q++;
			return q - start;
		}
	}
	return dot ? 0 : p - start;
}

/* The offset of the next lexical item at or after p: past spaces, comments. */
static int
_lex_skip_blank(int p) {
	for(;;) {
		int c = LEX_AHEAD(p);
		if(c == ' ' || c == '\t' || c == '\r' || c == '\n'
		   || c == '\f' || c == '\v') {
			p++;
		} else if(c == '-' && LEX_AHEAD(p + 1) == '-') {
			for(p += 2; (c = LEX_AHEAD(p)) && c != '\n'; p++)
				if(c == '-' && LEX_AHEAD(p + 1) == '-') {
					p += 2;
					break;
				}
		} else if(c == '/' && LEX_AHEAD(p + 1) == '*') {
			int depth = 1;
			for(p += 2; depth && LEX_AHEAD(p); p++) {
				if(LEX_AHEAD(p) == '*' && LEX_AHEAD(p + 1) == '/') {
					depth--;
					p++;
				} else if(LEX_AHEAD(p) == '/'
					  && LEX_AHEAD(p + 1) == '*') {
					depth++;
					p++;
				}
			}
		} else {
			return p;
		}
	}
}

/*
 * Whether what follows the token just read is "::= { {" and a word of a
 * class syntax or a field name (X.681 10.7, 11.5), or "::= { Name {": the
 * start of an object set and not of a value set.  Nothing is consumed.
 */
int
asn1p_lexer_body_is_objects(void) {
	static const char *const reserved[] = { "TRUE", "FALSE", "NULL",
		"CONTAINING", "PLUS-INFINITY", "MINUS-INFINITY",
		"NOT-A-NUMBER", "MIN", "MAX" };
	char word[32];
	int p = _lex_skip_blank(0);
	int c, lower = 0;
	size_t n = 0, i;

	if(LEX_AHEAD(p) != ':' || LEX_AHEAD(p + 1) != ':'
	   || LEX_AHEAD(p + 2) != '=')
		return 0;
	p = _lex_skip_blank(p + 3);
	if(LEX_AHEAD(p) != '{') return 0;
	p = _lex_skip_blank(p + 1);
	c = LEX_AHEAD(p);
	if(c >= 'A' && c <= 'Z') {	/* "Name {" */
		int q = p;
		while((c = LEX_AHEAD(q)) && (isalnum(c) || c == '-')) q++;
		return LEX_AHEAD(_lex_skip_blank(q)) == '{';
	}
	if(c != '{') return 0;
	p = _lex_skip_blank(p + 1);
	c = LEX_AHEAD(p);
	if(c == '&') return 1;
	if(c < 'A' || c > 'Z') return 0;
	for(; (c = LEX_AHEAD(p)) && (isalnum(c) || c == '-'); p++) {
		if(islower(c)) lower = 1;
		if(n + 1 < sizeof(word)) word[n++] = c;
	}
	word[n] = '\0';
	if(lower || LEX_AHEAD(_lex_skip_blank(p)) == '.') return 0;
	for(i = 0; i < sizeof(reserved) / sizeof(reserved[0]); i++)
		if(!strcmp(word, reserved[i])) return 0;
	return 1;
}

/*
 * A Tuple or Quadruple (X.680 41.8) with comments between its items, which
 * are white-space (12.6.1): the rules above match the forms without them.
 * Called after "{". Returns 0 if this is no such notation with a comment.
 */
static int
_lex_commented_tuple(void) {
	int v[4], n = 0, p = 0, comment = 0, i, lines = 0;

	for(;;) {
		int q = _lex_skip_blank(p), c;
		for(; p < q; p++)
			if(LEX_AHEAD(p) == '-' || LEX_AHEAD(p) == '/')
				comment = 1;
		if(n == 4 || !LEX_ISDIGIT(LEX_AHEAD(p))) return 0;
		for(v[n] = 0; LEX_ISDIGIT(c = LEX_AHEAD(p)); p++)
			if(v[n] <= 1000)	/* saturates */
				v[n] = v[n] * 10 + (c - '0');
		n++;
		q = _lex_skip_blank(p);
		for(; p < q; p++)
			if(LEX_AHEAD(p) == '-' || LEX_AHEAD(p) == '/')
				comment = 1;
		c = LEX_AHEAD(p);
		p++;
		if(c == '}') break;
		if(c != ',') return 0;
	}
	if(!comment) return 0;
	if(n == 2 && v[0] <= 7 && v[1] <= 15) {
		asn1p_lval.a_int = (v[0] << 4) + v[1];
	} else if(n == 4 && v[0] <= 127 && v[1] <= 255 && v[2] <= 255
		  && v[3] <= 255) {
		asn1p_lval.a_int = ((asn1c_integer_t)v[0] << 24)
				   | (v[1] << 16) | (v[2] << 8) | v[3];
	} else {
		return 0;
	}
	for(i = 0; i < p; i++)
		if(LEX_AHEAD(i) == '\n') lines++;
	yyless(yyleng + p);
	yylineno += lines;	/* yyless() counts only what it gives back */
	return n == 2 ? TOK_tuple : TOK_quadruple;
}

/* A number token `tok` that a realnumber continues (1.5E0, 15e-1, -2e3). */
static int
_lex_numtok(int tok, int allow_dot) {
	int n = _lex_real_tail(0, allow_dot);
	if(n == 0) return tok;
	yyless(yyleng + n);
	asn1p_lval.a_dbl = _lex_atod(yytext);
	if(errno == ERANGE)
		return -1;
	return TOK_realnumber;
}

/* "-0", "-0e5": minus zero, a realnumber (X.680 21.8). 0 if it is no such. */
static int
_lex_minus_zero(void) {
	if(yytext[0] != '-' || yyleng != 1 || YY_START != INITIAL
	   || LEX_AHEAD(0) != '0' || LEX_ISDIGIT(LEX_AHEAD(1)))
		return 0;
	yyless(2 + _lex_real_tail(1, 1));
	asn1p_lval.a_dbl = _lex_atod(yytext);
	if(errno == ERANGE)
		return -1;
	return TOK_realnumber;
}

/* ''B and ''H: empty bstring / hstring (X.680 12.10, 12.12.1). 0 if none. */
static int
_lex_empty_bithex(void) {
	int c;
	if(yytext[0] != '\'' || yyleng != 1 || YY_START != INITIAL
	   || LEX_AHEAD(0) != '\'')
		return 0;
	c = LEX_AHEAD(1);
	if(c != 'B' && c != 'H')
		return 0;
	yyless(3);
	asn1p_lval.tv_str = strdup(yytext);
	return (c == 'B') ? TOK_bstring : TOK_hstring;
}

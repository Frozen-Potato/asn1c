/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison implementation for Yacc-like parsers in C

   Copyright (C) 1984, 1989-1990, 2000-2015, 2018-2021 Free Software Foundation,
   Inc.

   This program is free software: you can redistribute it and/or modify
   it under the terms of the GNU General Public License as published by
   the Free Software Foundation, either version 3 of the License, or
   (at your option) any later version.

   This program is distributed in the hope that it will be useful,
   but WITHOUT ANY WARRANTY; without even the implied warranty of
   MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
   GNU General Public License for more details.

   You should have received a copy of the GNU General Public License
   along with this program.  If not, see <https://www.gnu.org/licenses/>.  */

/* As a special exception, you may create a larger work that contains
   part or all of the Bison parser skeleton and distribute that work
   under terms of your choice, so long as that work isn't itself a
   parser generator using the skeleton or a modified version thereof
   as a parser skeleton.  Alternatively, if you modify or redistribute
   the parser skeleton itself, you may (at your option) remove this
   special exception, which will cause the skeleton and the resulting
   Bison output files to be licensed under the GNU General Public
   License without this special exception.

   This special exception was added by the Free Software Foundation in
   version 2.2 of Bison.  */

/* C LALR(1) parser skeleton written by Richard Stallman, by
   simplifying the original so-called "semantic" parser.  */

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

/* All symbols defined below should begin with yy or YY, to avoid
   infringing on user name space.  This should be done even for local
   variables, as they might otherwise be expanded by user macros.
   There are some unavoidable exceptions within include files to
   define necessary library symbols; they are noted "INFRINGES ON
   USER NAME SPACE" below.  */

/* Identify Bison output, and Bison version.  */
#define YYBISON 30802

/* Bison version string.  */
#define YYBISON_VERSION "3.8.2"

/* Skeleton name.  */
#define YYSKELETON_NAME "yacc.c"

/* Pure parsers.  */
#define YYPURE 0

/* Push parsers.  */
#define YYPUSH 0

/* Pull parsers.  */
#define YYPULL 1


/* Substitute the variable and function names.  */
#define yyparse         asn1p_parse
#define yylex           asn1p_lex
#define yyerror         asn1p_error
#define yydebug         asn1p_debug
#define yynerrs         asn1p_nerrs
#define yylval          asn1p_lval
#define yychar          asn1p_char

/* First part of user prologue.  */
#line 1 "asn1p_y.y"

#include <stdlib.h>
#include <limits.h>
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <stddef.h>
#include <assert.h>
#include <ctype.h>

#include "asn1parser.h"

#define YYERROR_VERBOSE
#define YYDEBUG 1
#define YYFPRINTF   prefixed_fprintf

/*
 * Prefix parser debug with "PARSER: " for easier human eye scanning.
 */
static int
__attribute__((format(ASN1_PRINTF, 2, 3)))
prefixed_fprintf(FILE *f, const char *fmt, ...) {
    static int line_ended = 1;
    va_list ap;
    va_start(ap, fmt);
    if(line_ended) {
        fprintf(f, "PARSER: ");
        line_ended = 0;
    }
    size_t len = strlen(fmt);
    if(len && fmt[len-1] == '\n') {
        line_ended = 1;
    }
    int ret = vfprintf(f, fmt, ap);
    va_end(ap);
    return ret;
}

int yylex(void);
static int asn1p_report(const char *msg);
static int yyerror(void **param, const char *msg);

#ifdef	YYBYACC
int yyparse(void **param);	/* byacc does not produce a prototype */
#endif
void asn1p_lexer_hack_push_opaque_state(void);
void asn1p_lexer_hack_enable_with_syntax(void);
void asn1p_lexer_hack_push_encoding_control(void);
#define	yylineno	asn1p_lineno
extern int asn1p_lineno;
const char *asn1p_parse_debug_filename;
#define ASN_FILENAME asn1p_parse_debug_filename

/*
 * Process directives as <ASN1C:RepresentAsPointer>
 */
extern int asn1p_as_pointer;


static asn1p_value_t *_convert_bitstring2binary(char *str, int base);
static asn1p_value_t *open_type_value(asn1p_expr_t *type,
	asn1p_value_t *value);
static asn1p_constraint_t *open_type_value_element(asn1p_expr_t *type,
	asn1p_value_t *value);
static int check_version_number(const asn1p_expr_t *list,
				asn1c_integer_t number);
int asn1p_buffer_tags; /* see A1P_IMPLICIT_TAGS */
int asn1p_quiet; /* see A1P_QUIET */
static int tag_around(struct asn1p_type_tag_s *tag,
		struct asn1p_type_tag_s *outer);
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);
static void _name_selection(asn1p_expr_t *expr);
static char *_add_selection(asn1p_expr_t *expr, char *name);
static int wsyntx_reserved_word(const char *word);

static asn1p_module_t *currentModule;
static asn1p_ref_t *qualified_class_field(char *mod, char *cls, asn1p_ref_t *fields);
static asn1p_ref_t *named_field_ref(char *name, enum asn1p_ref_lex_type_e lex,
	asn1p_ref_t *fields);
static int parameterized_set_text(const asn1p_constraint_t *ct);
static int exception_specs_allowed(const asn1p_expr_t *assignment);
extern const char *asn1p_lex_wrap_peeked(int *line);
static asn1p_ref_t *object_field_ref(int line, asn1p_module_t *module,
	char *modname, char *text);
static asn1p_value_t *external_pvalue(int line, asn1p_module_t *module,
		char *mod, char *name, asn1p_expr_t *actuals);
#define	NEW_EXPR()	(asn1p_expr_new(yylineno, currentModule))

extern int asn1p_name_line(const char *);
/*
 * The expression of an assignment, a member or a class field is made after
 * tokens that follow its name are read (the one after `T ::= INTEGER`, the
 * first member of a SEQUENCE): its line is the one of the name.
 */
static void
name_line(asn1p_expr_t *expr, const char *name) {
	int line = asn1p_name_line(name);
	if(line > 0)
		expr->_lineno = line;
}

#define	checkmem(ptr)	do {						\
		if(!(ptr))						\
		return asn1p_report("Memory failure");			\
	} while(0)

#define	CONSTRAINT_INSERT(root, constr_type, arg1, arg2) do {		\
		if(arg1->type != constr_type) {				\
			int __ret;					\
			root = asn1p_constraint_new(yylineno, currentModule);	\
			checkmem(root);					\
			root->type = constr_type;			\
			__ret = asn1p_constraint_insert(root,		\
				arg1);					\
			checkmem(__ret == 0);				\
		} else {						\
			root = arg1;					\
		}							\
		if(arg2) {						\
			int __ret					\
			= asn1p_constraint_insert(root, arg2);		\
			checkmem(__ret == 0);				\
		}							\
	} while(0)

/*
 * Attach the constraint list c (possibly empty) that trails a SEQUENCE OF /
 * SET OF to its element type e; for nested lists (SEQUENCE OF SEQUENCE OF
 * INTEGER (0..7)) that is the innermost element. The element may already
 * carry constraints of its own, in which case the two are combined; with no
 * trailing constraint it is left alone.
 */
#define	ASSIGN_INNER_CONSTRAINTS(e, c) do {				\
		asn1p_expr_t *__e = (e);				\
		while((__e->expr_type == ASN_CONSTR_SEQUENCE_OF		\
		    || __e->expr_type == ASN_CONSTR_SET_OF)		\
		    && TQ_FIRST(&__e->members))				\
			__e = TQ_FIRST(&__e->members);			\
		asn1p_constraint_t *__c = (c);				\
		if(__c) {						\
			if(__e->constraints) {				\
				asn1p_constraint_t *__old = __e->constraints;	\
				CONSTRAINT_INSERT(__e->constraints,	\
					ACT_CA_SET, __old, __c);	\
			} else {					\
				__e->constraints = __c;			\
			}						\
		}							\
	} while(0)

#ifdef	AL_IMPORT
#error	AL_IMPORT DEFINED ELSEWHERE!
#endif
#define AL_IMPORT(to, where, from, field)                                      \
    do {                                                                       \
        if(!(from)) break;                                                     \
        while(TQ_FIRST(&((from)->where))) {                                    \
            TQ_ADD(&((to)->where), TQ_REMOVE(&((from)->where), field), field); \
        }                                                                      \
        assert(TQ_FIRST(&((from)->where)) == 0);                               \
    } while(0)


#line 243 "asn1p_y.c"

# ifndef YY_CAST
#  ifdef __cplusplus
#   define YY_CAST(Type, Val) static_cast<Type> (Val)
#   define YY_REINTERPRET_CAST(Type, Val) reinterpret_cast<Type> (Val)
#  else
#   define YY_CAST(Type, Val) ((Type) (Val))
#   define YY_REINTERPRET_CAST(Type, Val) ((Type) (Val))
#  endif
# endif
# ifndef YY_NULLPTR
#  if defined __cplusplus
#   if 201103L <= __cplusplus
#    define YY_NULLPTR nullptr
#   else
#    define YY_NULLPTR 0
#   endif
#  else
#   define YY_NULLPTR ((void*)0)
#  endif
# endif

#include "asn1p_y.h"
/* Symbol kind.  */
enum yysymbol_kind_t
{
  YYSYMBOL_YYEMPTY = -2,
  YYSYMBOL_YYEOF = 0,                      /* "end of file"  */
  YYSYMBOL_YYerror = 1,                    /* error  */
  YYSYMBOL_YYUNDEF = 2,                    /* "invalid token"  */
  YYSYMBOL_TOK_PPEQ = 3,                   /* TOK_PPEQ  */
  YYSYMBOL_TOK_VBracketLeft = 4,           /* TOK_VBracketLeft  */
  YYSYMBOL_TOK_VBracketRight = 5,          /* TOK_VBracketRight  */
  YYSYMBOL_TOK_whitespace = 6,             /* TOK_whitespace  */
  YYSYMBOL_TOK_opaque = 7,                 /* TOK_opaque  */
  YYSYMBOL_TOK_bstring = 8,                /* TOK_bstring  */
  YYSYMBOL_TOK_cstring = 9,                /* TOK_cstring  */
  YYSYMBOL_TOK_hstring = 10,               /* TOK_hstring  */
  YYSYMBOL_TOK_identifier = 11,            /* "identifier"  */
  YYSYMBOL_TOK_typefromobject = 12,        /* TOK_typefromobject  */
  YYSYMBOL_TOK_valuefromobject = 13,       /* TOK_valuefromobject  */
  YYSYMBOL_TOK_number = 14,                /* "number"  */
  YYSYMBOL_TOK_number_negative = 15,       /* "negative number"  */
  YYSYMBOL_TOK_realnumber = 16,            /* TOK_realnumber  */
  YYSYMBOL_TOK_tuple = 17,                 /* TOK_tuple  */
  YYSYMBOL_TOK_quadruple = 18,             /* TOK_quadruple  */
  YYSYMBOL_TOK_typereference = 19,         /* TOK_typereference  */
  YYSYMBOL_TOK_capitalreference = 20,      /* TOK_capitalreference  */
  YYSYMBOL_TOK_typefieldreference = 21,    /* TOK_typefieldreference  */
  YYSYMBOL_TOK_valuefieldreference = 22,   /* TOK_valuefieldreference  */
  YYSYMBOL_TOK_Literal = 23,               /* TOK_Literal  */
  YYSYMBOL_TOK_ExtValue_BIT_STRING = 24,   /* TOK_ExtValue_BIT_STRING  */
  YYSYMBOL_TOK_ABSENT = 25,                /* TOK_ABSENT  */
  YYSYMBOL_TOK_ABSTRACT_SYNTAX = 26,       /* TOK_ABSTRACT_SYNTAX  */
  YYSYMBOL_TOK_ALL = 27,                   /* TOK_ALL  */
  YYSYMBOL_TOK_ANY = 28,                   /* TOK_ANY  */
  YYSYMBOL_TOK_APPLICATION = 29,           /* TOK_APPLICATION  */
  YYSYMBOL_TOK_AUTOMATIC = 30,             /* TOK_AUTOMATIC  */
  YYSYMBOL_TOK_BEGIN = 31,                 /* TOK_BEGIN  */
  YYSYMBOL_TOK_BIT = 32,                   /* TOK_BIT  */
  YYSYMBOL_TOK_BMPString = 33,             /* TOK_BMPString  */
  YYSYMBOL_TOK_BOOLEAN = 34,               /* TOK_BOOLEAN  */
  YYSYMBOL_TOK_BY = 35,                    /* TOK_BY  */
  YYSYMBOL_TOK_CHARACTER = 36,             /* TOK_CHARACTER  */
  YYSYMBOL_TOK_CHOICE = 37,                /* TOK_CHOICE  */
  YYSYMBOL_TOK_CLASS = 38,                 /* TOK_CLASS  */
  YYSYMBOL_TOK_COMPONENT = 39,             /* TOK_COMPONENT  */
  YYSYMBOL_TOK_COMPONENTS = 40,            /* TOK_COMPONENTS  */
  YYSYMBOL_TOK_CONSTRAINED = 41,           /* TOK_CONSTRAINED  */
  YYSYMBOL_TOK_CONTAINING = 42,            /* TOK_CONTAINING  */
  YYSYMBOL_TOK_DEFAULT = 43,               /* TOK_DEFAULT  */
  YYSYMBOL_TOK_DEFINITIONS = 44,           /* TOK_DEFINITIONS  */
  YYSYMBOL_TOK_DATE = 45,                  /* TOK_DATE  */
  YYSYMBOL_TOK_DATE_TIME = 46,             /* TOK_DATE_TIME  */
  YYSYMBOL_TOK_DURATION = 47,              /* TOK_DURATION  */
  YYSYMBOL_TOK_DEFINED = 48,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 49,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 50,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 51,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 52,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 53,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 54,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 55,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 56,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 57,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 58,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 59,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 60,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 61,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 62,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 63,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 64,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 65,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 66,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 67,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 68,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 69,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 70,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 71,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 72,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 73,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 74,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 75,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 76,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 77,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 78,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 79,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 80,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 81,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 82,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 83,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 84,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 85,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 86,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 87,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 88,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 89,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 90,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 91,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 92,                   /* TOK_SET  */
  YYSYMBOL_TOK_SETTINGS = 93,              /* TOK_SETTINGS  */
  YYSYMBOL_TOK_SIZE = 94,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 95,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 96,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 97,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 98,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 99,         /* TOK_TeletexString  */
  YYSYMBOL_TOK_TIME = 100,                 /* TOK_TIME  */
  YYSYMBOL_TOK_TIME_OF_DAY = 101,          /* TOK_TIME_OF_DAY  */
  YYSYMBOL_TOK_TRUE = 102,                 /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 103,      /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 104,               /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 105,            /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 106,      /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 107,              /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 108,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 109,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 110,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 111,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 112,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 113,               /* TOK_EXCEPT  */
  YYSYMBOL_114_ = 114,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 115,         /* TOK_INTERSECTION  */
  YYSYMBOL_116_ = 116,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 117,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 118,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 119,            /* "..."  */
  YYSYMBOL_TOK_modulevaluereference = 120, /* TOK_modulevaluereference  */
  YYSYMBOL_TOK_jer_base64 = 121,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 122,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 123,          /* TOK_jer_control  */
  YYSYMBOL_124_concrete_TypeDeclaration_ = 124, /* "concrete TypeDeclaration"  */
  YYSYMBOL_125_ = 125,                     /* '{'  */
  YYSYMBOL_126_ = 126,                     /* '}'  */
  YYSYMBOL_127_ = 127,                     /* '('  */
  YYSYMBOL_128_ = 128,                     /* ')'  */
  YYSYMBOL_129_ = 129,                     /* ';'  */
  YYSYMBOL_130_ = 130,                     /* ','  */
  YYSYMBOL_131_ = 131,                     /* ':'  */
  YYSYMBOL_132_ = 132,                     /* '.'  */
  YYSYMBOL_133_ = 133,                     /* '['  */
  YYSYMBOL_134_ = 134,                     /* ']'  */
  YYSYMBOL_135_ = 135,                     /* '!'  */
  YYSYMBOL_136_ = 136,                     /* '<'  */
  YYSYMBOL_137_ = 137,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 138,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 139,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 140,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 141,         /* ModuleDefinition  */
  YYSYMBOL_142_1 = 142,                    /* $@1  */
  YYSYMBOL_143_2 = 143,                    /* $@2  */
  YYSYMBOL_optObjectIdentifier = 144,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 145,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 146,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 147,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 148, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 149,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 150,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 151,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 152,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 153,           /* AssignmentList  */
  YYSYMBOL_Assignment = 154,               /* Assignment  */
  YYSYMBOL_optImports = 155,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 156,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 157,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 158,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 159,       /* AssignedIdentifier  */
  YYSYMBOL_ModuleValueReference = 160,     /* ModuleValueReference  */
  YYSYMBOL_SelectionOption = 161,          /* SelectionOption  */
  YYSYMBOL_ImportsBundle = 162,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 163,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 164,           /* ImportsElement  */
  YYSYMBOL_optExports = 165,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 166,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 167,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 168,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 169,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 170,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 171,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 172,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 173,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 174,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 175,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 176,          /* ActualParameter  */
  YYSYMBOL_177_3 = 177,                    /* $@3  */
  YYSYMBOL_optComponentTypeLists = 178,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 179,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 180,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 181,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 182,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 183,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 184,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 185,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 186,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 187,                /* FieldSpec  */
  YYSYMBOL_ClassField = 188,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 189,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 190,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 191,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 192,               /* WithSyntax  */
  YYSYMBOL_193_4 = 193,                    /* $@4  */
  YYSYMBOL_WithSyntaxList = 194,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 195,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 196,    /* ExtensionAndException  */
  YYSYMBOL_ExceptionIdentification = 197,  /* ExceptionIdentification  */
  YYSYMBOL_Type = 198,                     /* Type  */
  YYSYMBOL_SelectionType = 199,            /* SelectionType  */
  YYSYMBOL_TaggedType = 200,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 201,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 202,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 203,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 204,      /* NSTD_IndirectMarker  */
  YYSYMBOL_ElementSelection = 205,         /* ElementSelection  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 206, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 207,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 208,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ConstructedType = 209,          /* ConstructedType  */
  YYSYMBOL_ComplexTypeReference = 210,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 211, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 212, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 213,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 214,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 215,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 216,          /* ValueAssignment  */
  YYSYMBOL_Value = 217,                    /* Value  */
  YYSYMBOL_NonContainingValue = 218,       /* NonContainingValue  */
  YYSYMBOL_219_5 = 219,                    /* $@5  */
  YYSYMBOL_SimpleValue = 220,              /* SimpleValue  */
  YYSYMBOL_ValueActuals = 221,             /* ValueActuals  */
  YYSYMBOL_DefinedValue = 222,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 223, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 224,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 225,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 226,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 227,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 228, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 229,              /* BuiltinType  */
  YYSYMBOL_NamedBuiltinType = 230,         /* NamedBuiltinType  */
  YYSYMBOL_BasicString = 231,              /* BasicString  */
  YYSYMBOL_UnionMark = 232,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 233,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 234,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 235,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 236,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 237,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 238,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 239,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 240,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 241,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 242,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 243,                   /* Unions  */
  YYSYMBOL_Intersections = 244,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 245,     /* IntersectionElements  */
  YYSYMBOL_Elements = 246,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 247,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 248,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 249,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 250,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 251,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 252,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 253,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 254,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 255,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 256,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 257,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 258,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 259,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 260,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 261,              /* SingleValue  */
  YYSYMBOL_TypedValue = 262,               /* TypedValue  */
  YYSYMBOL_OpenTypeValueType = 263,        /* OpenTypeValueType  */
  YYSYMBOL_WrittenType = 264,              /* WrittenType  */
  YYSYMBOL_BitStringValue = 265,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 266,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 267,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 268,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 269,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 270,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 271,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 272,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 273,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 274,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 275,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 276,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 277,    /* UserDefinedConstraint  */
  YYSYMBOL_278_6 = 278,                    /* $@6  */
  YYSYMBOL_ContentsConstraint = 279,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 280,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 281,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 282,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 283, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 284,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 285,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 286,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 287,                /* optMarker  */
  YYSYMBOL_Marker = 288,                   /* Marker  */
  YYSYMBOL_IdentifierList = 289,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 290,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 291,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 292,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 293,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 294,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 295,             /* Enumerations  */
  YYSYMBOL_UniverationList = 296,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 297,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 298,             /* SignedNumber  */
  YYSYMBOL_RealValue = 299,                /* RealValue  */
  YYSYMBOL_optTag = 300,                   /* optTag  */
  YYSYMBOL_Tag = 301,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 302,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 303,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 304,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 305,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 306,            /* optIdentifier  */
  YYSYMBOL_Identifier = 307,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 308,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 309         /* IdentifierAsValue  */
};
typedef enum yysymbol_kind_t yysymbol_kind_t;




#ifdef short
# undef short
#endif

/* On compilers that do not define __PTRDIFF_MAX__ etc., make sure
   <limits.h> and (if available) <stdint.h> are included
   so that the code can choose integer types of a good width.  */

#ifndef __PTRDIFF_MAX__
# include <limits.h> /* INFRINGES ON USER NAME SPACE */
# if defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stdint.h> /* INFRINGES ON USER NAME SPACE */
#  define YY_STDINT_H
# endif
#endif

/* Narrow types that promote to a signed type and that can represent a
   signed or unsigned integer of at least N bits.  In tables they can
   save space and decrease cache pressure.  Promoting to a signed type
   helps avoid bugs in integer arithmetic.  */

#ifdef __INT_LEAST8_MAX__
typedef __INT_LEAST8_TYPE__ yytype_int8;
#elif defined YY_STDINT_H
typedef int_least8_t yytype_int8;
#else
typedef signed char yytype_int8;
#endif

#ifdef __INT_LEAST16_MAX__
typedef __INT_LEAST16_TYPE__ yytype_int16;
#elif defined YY_STDINT_H
typedef int_least16_t yytype_int16;
#else
typedef short yytype_int16;
#endif

/* Work around bug in HP-UX 11.23, which defines these macros
   incorrectly for preprocessor constants.  This workaround can likely
   be removed in 2023, as HPE has promised support for HP-UX 11.23
   (aka HP-UX 11i v2) only through the end of 2022; see Table 2 of
   <https://h20195.www2.hpe.com/V2/getpdf.aspx/4AA4-7673ENW.pdf>.  */
#ifdef __hpux
# undef UINT_LEAST8_MAX
# undef UINT_LEAST16_MAX
# define UINT_LEAST8_MAX 255
# define UINT_LEAST16_MAX 65535
#endif

#if defined __UINT_LEAST8_MAX__ && __UINT_LEAST8_MAX__ <= __INT_MAX__
typedef __UINT_LEAST8_TYPE__ yytype_uint8;
#elif (!defined __UINT_LEAST8_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST8_MAX <= INT_MAX)
typedef uint_least8_t yytype_uint8;
#elif !defined __UINT_LEAST8_MAX__ && UCHAR_MAX <= INT_MAX
typedef unsigned char yytype_uint8;
#else
typedef short yytype_uint8;
#endif

#if defined __UINT_LEAST16_MAX__ && __UINT_LEAST16_MAX__ <= __INT_MAX__
typedef __UINT_LEAST16_TYPE__ yytype_uint16;
#elif (!defined __UINT_LEAST16_MAX__ && defined YY_STDINT_H \
       && UINT_LEAST16_MAX <= INT_MAX)
typedef uint_least16_t yytype_uint16;
#elif !defined __UINT_LEAST16_MAX__ && USHRT_MAX <= INT_MAX
typedef unsigned short yytype_uint16;
#else
typedef int yytype_uint16;
#endif

#ifndef YYPTRDIFF_T
# if defined __PTRDIFF_TYPE__ && defined __PTRDIFF_MAX__
#  define YYPTRDIFF_T __PTRDIFF_TYPE__
#  define YYPTRDIFF_MAXIMUM __PTRDIFF_MAX__
# elif defined PTRDIFF_MAX
#  ifndef ptrdiff_t
#   include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  endif
#  define YYPTRDIFF_T ptrdiff_t
#  define YYPTRDIFF_MAXIMUM PTRDIFF_MAX
# else
#  define YYPTRDIFF_T long
#  define YYPTRDIFF_MAXIMUM LONG_MAX
# endif
#endif

#ifndef YYSIZE_T
# ifdef __SIZE_TYPE__
#  define YYSIZE_T __SIZE_TYPE__
# elif defined size_t
#  define YYSIZE_T size_t
# elif defined __STDC_VERSION__ && 199901 <= __STDC_VERSION__
#  include <stddef.h> /* INFRINGES ON USER NAME SPACE */
#  define YYSIZE_T size_t
# else
#  define YYSIZE_T unsigned
# endif
#endif

#define YYSIZE_MAXIMUM                                  \
  YY_CAST (YYPTRDIFF_T,                                 \
           (YYPTRDIFF_MAXIMUM < YY_CAST (YYSIZE_T, -1)  \
            ? YYPTRDIFF_MAXIMUM                         \
            : YY_CAST (YYSIZE_T, -1)))

#define YYSIZEOF(X) YY_CAST (YYPTRDIFF_T, sizeof (X))


/* Stored state numbers (used for stacks). */
typedef yytype_int16 yy_state_t;

/* State numbers in computations.  */
typedef int yy_state_fast_t;

#ifndef YY_
# if defined YYENABLE_NLS && YYENABLE_NLS
#  if ENABLE_NLS
#   include <libintl.h> /* INFRINGES ON USER NAME SPACE */
#   define YY_(Msgid) dgettext ("bison-runtime", Msgid)
#  endif
# endif
# ifndef YY_
#  define YY_(Msgid) Msgid
# endif
#endif


#ifndef YY_ATTRIBUTE_PURE
# if defined __GNUC__ && 2 < __GNUC__ + (96 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_PURE __attribute__ ((__pure__))
# else
#  define YY_ATTRIBUTE_PURE
# endif
#endif

#ifndef YY_ATTRIBUTE_UNUSED
# if defined __GNUC__ && 2 < __GNUC__ + (7 <= __GNUC_MINOR__)
#  define YY_ATTRIBUTE_UNUSED __attribute__ ((__unused__))
# else
#  define YY_ATTRIBUTE_UNUSED
# endif
#endif

/* Suppress unused-variable warnings by "using" E.  */
#if ! defined lint || defined __GNUC__
# define YY_USE(E) ((void) (E))
#else
# define YY_USE(E) /* empty */
#endif

/* Suppress an incorrect diagnostic about yylval being uninitialized.  */
#if defined __GNUC__ && ! defined __ICC && 406 <= __GNUC__ * 100 + __GNUC_MINOR__
# if __GNUC__ * 100 + __GNUC_MINOR__ < 407
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")
# else
#  define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN                           \
    _Pragma ("GCC diagnostic push")                                     \
    _Pragma ("GCC diagnostic ignored \"-Wuninitialized\"")              \
    _Pragma ("GCC diagnostic ignored \"-Wmaybe-uninitialized\"")
# endif
# define YY_IGNORE_MAYBE_UNINITIALIZED_END      \
    _Pragma ("GCC diagnostic pop")
#else
# define YY_INITIAL_VALUE(Value) Value
#endif
#ifndef YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
# define YY_IGNORE_MAYBE_UNINITIALIZED_END
#endif
#ifndef YY_INITIAL_VALUE
# define YY_INITIAL_VALUE(Value) /* Nothing. */
#endif

#if defined __cplusplus && defined __GNUC__ && ! defined __ICC && 6 <= __GNUC__
# define YY_IGNORE_USELESS_CAST_BEGIN                          \
    _Pragma ("GCC diagnostic push")                            \
    _Pragma ("GCC diagnostic ignored \"-Wuseless-cast\"")
# define YY_IGNORE_USELESS_CAST_END            \
    _Pragma ("GCC diagnostic pop")
#endif
#ifndef YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_BEGIN
# define YY_IGNORE_USELESS_CAST_END
#endif


#define YY_ASSERT(E) ((void) (0 && (E)))

#if !defined yyoverflow

/* The parser invokes alloca or malloc; define the necessary symbols.  */

# ifdef YYSTACK_USE_ALLOCA
#  if YYSTACK_USE_ALLOCA
#   ifdef __GNUC__
#    define YYSTACK_ALLOC __builtin_alloca
#   elif defined __BUILTIN_VA_ARG_INCR
#    include <alloca.h> /* INFRINGES ON USER NAME SPACE */
#   elif defined _AIX
#    define YYSTACK_ALLOC __alloca
#   elif defined _MSC_VER
#    include <malloc.h> /* INFRINGES ON USER NAME SPACE */
#    define alloca _alloca
#   else
#    define YYSTACK_ALLOC alloca
#    if ! defined _ALLOCA_H && ! defined EXIT_SUCCESS
#     include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
      /* Use EXIT_SUCCESS as a witness for stdlib.h.  */
#     ifndef EXIT_SUCCESS
#      define EXIT_SUCCESS 0
#     endif
#    endif
#   endif
#  endif
# endif

# ifdef YYSTACK_ALLOC
   /* Pacify GCC's 'empty if-body' warning.  */
#  define YYSTACK_FREE(Ptr) do { /* empty */; } while (0)
#  ifndef YYSTACK_ALLOC_MAXIMUM
    /* The OS might guarantee only one guard page at the bottom of the stack,
       and a page size can be as small as 4096 bytes.  So we cannot safely
       invoke alloca (N) if N exceeds 4096.  Use a slightly smaller number
       to allow for a few compiler-allocated temporary stack slots.  */
#   define YYSTACK_ALLOC_MAXIMUM 4032 /* reasonable circa 2006 */
#  endif
# else
#  define YYSTACK_ALLOC YYMALLOC
#  define YYSTACK_FREE YYFREE
#  ifndef YYSTACK_ALLOC_MAXIMUM
#   define YYSTACK_ALLOC_MAXIMUM YYSIZE_MAXIMUM
#  endif
#  if (defined __cplusplus && ! defined EXIT_SUCCESS \
       && ! ((defined YYMALLOC || defined malloc) \
             && (defined YYFREE || defined free)))
#   include <stdlib.h> /* INFRINGES ON USER NAME SPACE */
#   ifndef EXIT_SUCCESS
#    define EXIT_SUCCESS 0
#   endif
#  endif
#  ifndef YYMALLOC
#   define YYMALLOC malloc
#   if ! defined malloc && ! defined EXIT_SUCCESS
void *malloc (YYSIZE_T); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
#  ifndef YYFREE
#   define YYFREE free
#   if ! defined free && ! defined EXIT_SUCCESS
void free (void *); /* INFRINGES ON USER NAME SPACE */
#   endif
#  endif
# endif
#endif /* !defined yyoverflow */

#if (! defined yyoverflow \
     && (! defined __cplusplus \
         || (defined YYSTYPE_IS_TRIVIAL && YYSTYPE_IS_TRIVIAL)))

/* A type that is properly aligned for any stack member.  */
union yyalloc
{
  yy_state_t yyss_alloc;
  YYSTYPE yyvs_alloc;
};

/* The size of the maximum gap between one aligned stack and the next.  */
# define YYSTACK_GAP_MAXIMUM (YYSIZEOF (union yyalloc) - 1)

/* The size of an array large to enough to hold all stacks, each with
   N elements.  */
# define YYSTACK_BYTES(N) \
     ((N) * (YYSIZEOF (yy_state_t) + YYSIZEOF (YYSTYPE)) \
      + YYSTACK_GAP_MAXIMUM)

# define YYCOPY_NEEDED 1

/* Relocate STACK from its old location to the new one.  The
   local variables YYSIZE and YYSTACKSIZE give the old and new number of
   elements in the stack, and YYPTR gives the new location of the
   stack.  Advance YYPTR to a properly aligned location for the next
   stack.  */
# define YYSTACK_RELOCATE(Stack_alloc, Stack)                           \
    do                                                                  \
      {                                                                 \
        YYPTRDIFF_T yynewbytes;                                         \
        YYCOPY (&yyptr->Stack_alloc, Stack, yysize);                    \
        Stack = &yyptr->Stack_alloc;                                    \
        yynewbytes = yystacksize * YYSIZEOF (*Stack) + YYSTACK_GAP_MAXIMUM; \
        yyptr += yynewbytes / YYSIZEOF (*yyptr);                        \
      }                                                                 \
    while (0)

#endif

#if defined YYCOPY_NEEDED && YYCOPY_NEEDED
/* Copy COUNT objects from SRC to DST.  The source and destination do
   not overlap.  */
# ifndef YYCOPY
#  if defined __GNUC__ && 1 < __GNUC__
#   define YYCOPY(Dst, Src, Count) \
      __builtin_memcpy (Dst, Src, YY_CAST (YYSIZE_T, (Count)) * sizeof (*(Src)))
#  else
#   define YYCOPY(Dst, Src, Count)              \
      do                                        \
        {                                       \
          YYPTRDIFF_T yyi;                      \
          for (yyi = 0; yyi < (Count); yyi++)   \
            (Dst)[yyi] = (Src)[yyi];            \
        }                                       \
      while (0)
#  endif
# endif
#endif /* !YYCOPY_NEEDED */

/* YYFINAL -- State number of the termination state.  */
#define YYFINAL  9
/* YYLAST -- Last index in YYTABLE.  */
#define YYLAST   2247

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  138
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  172
/* YYNRULES -- Number of rules.  */
#define YYNRULES  463
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  761

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   377


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_uint8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   135,     2,     2,     2,     2,     2,     2,
     127,   128,     2,     2,   130,     2,   132,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   131,   129,
     136,     2,     2,     2,   137,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   133,     2,   134,   114,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   125,   116,   126,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     1,     2,     3,     4,
       5,     6,     7,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    22,    23,    24,
      25,    26,    27,    28,    29,    30,    31,    32,    33,    34,
      35,    36,    37,    38,    39,    40,    41,    42,    43,    44,
      45,    46,    47,    48,    49,    50,    51,    52,    53,    54,
      55,    56,    57,    58,    59,    60,    61,    62,    63,    64,
      65,    66,    67,    68,    69,    70,    71,    72,    73,    74,
      75,    76,    77,    78,    79,    80,    81,    82,    83,    84,
      85,    86,    87,    88,    89,    90,    91,    92,    93,    94,
      95,    96,    97,    98,    99,   100,   101,   102,   103,   104,
     105,   106,   107,   108,   109,   110,   111,   112,   113,   115,
     117,   118,   119,   120,   121,   122,   123,   124
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   519,   519,   522,   528,   533,   550,   555,   550,   582,
     583,   587,   590,   596,   602,   611,   615,   619,   629,   630,
     639,   642,   651,   654,   657,   660,   664,   687,   688,   697,
     710,   713,   730,   738,   753,   761,   767,   779,   792,   793,
     796,   802,   808,   809,   812,   817,   824,   825,   838,   843,
     851,   867,   868,   881,   896,   901,   908,   914,   920,   926,
     936,   937,   949,   952,   955,   963,   968,   975,   981,   987,
     993,  1002,  1005,  1015,  1045,  1055,  1063,  1089,  1122,  1129,
    1146,  1153,  1162,  1173,  1186,  1191,  1196,  1201,  1207,  1216,
    1221,  1228,  1229,  1230,  1237,  1245,  1253,  1267,  1267,  1296,
    1297,  1300,  1305,  1312,  1326,  1327,  1331,  1339,  1347,  1353,
    1359,  1367,  1373,  1378,  1389,  1412,  1423,  1435,  1441,  1447,
    1451,  1454,  1461,  1471,  1472,  1476,  1483,  1493,  1503,  1514,
    1527,  1543,  1569,  1598,  1611,  1622,  1634,  1645,  1657,  1680,
    1692,  1705,  1706,  1713,  1733,  1741,  1758,  1759,  1766,  1765,
    1774,  1778,  1785,  1789,  1798,  1802,  1808,  1816,  1832,  1833,
    1835,  1842,  1842,  1849,  1854,  1866,  1875,  1897,  1919,  1944,
    1955,  1959,  1966,  1985,  1986,  1989,  1990,  1994,  2000,  2006,
    2012,  2022,  2032,  2046,  2060,  2070,  2080,  2094,  2108,  2114,
    2126,  2141,  2149,  2157,  2168,  2183,  2187,  2192,  2197,  2222,
    2226,  2234,  2238,  2242,  2249,  2257,  2266,  2270,  2275,  2284,
    2289,  2294,  2302,  2308,  2323,  2332,  2344,  2345,  2354,  2355,
    2356,  2364,  2364,  2373,  2378,  2383,  2388,  2389,  2390,  2391,
    2396,  2398,  2413,  2431,  2433,  2440,  2448,  2459,  2473,  2491,
    2495,  2503,  2508,  2513,  2520,  2531,  2545,  2546,  2552,  2553,
    2558,  2559,  2560,  2561,  2562,  2563,  2564,  2565,  2566,  2567,
    2568,  2569,  2570,  2571,  2572,  2573,  2574,  2581,  2582,  2583,
    2587,  2593,  2597,  2602,  2607,  2612,  2617,  2626,  2627,  2631,
    2635,  2636,  2637,  2638,  2639,  2643,  2644,  2645,  2646,  2650,
    2651,  2658,  2658,  2659,  2659,  2663,  2664,  2668,  2669,  2673,
    2674,  2675,  2681,  2685,  2694,  2695,  2704,  2704,  2706,  2709,
    2713,  2714,  2720,  2731,  2732,  2738,  2739,  2745,  2746,  2753,
    2754,  2760,  2761,  2772,  2778,  2784,  2785,  2791,  2795,  2803,
    2817,  2818,  2819,  2821,  2831,  2835,  2836,  2842,  2851,  2860,
    2861,  2867,  2868,  2874,  2875,  2881,  2882,  2888,  2889,  2900,
    2901,  2915,  2920,  2925,  2930,  2942,  2951,  2952,  2958,  2959,
    2964,  2968,  2969,  2973,  2981,  2988,  2989,  3002,  3006,  3013,
    3023,  3028,  3036,  3042,  3048,  3058,  3070,  3073,  3079,  3080,
    3080,  3081,  3083,  3096,  3101,  3107,  3121,  3122,  3126,  3129,
    3132,  3140,  3141,  3142,  3147,  3146,  3158,  3166,  3172,  3184,
    3185,  3186,  3187,  3190,  3193,  3202,  3216,  3235,  3243,  3268,
    3274,  3288,  3299,  3315,  3318,  3338,  3342,  3346,  3350,  3358,
    3364,  3373,  3378,  3384,  3393,  3398,  3405,  3413,  3423,  3428,
    3435,  3443,  3453,  3468,  3473,  3480,  3487,  3495,  3503,  3510,
    3519,  3531,  3535,  3542,  3573,  3574,  3578,  3583,  3591,  3598,
    3605,  3606,  3607,  3608,  3612,  3613,  3614,  3618,  3622,  3630,
    3631,  3637,  3644,  3651
};
#endif

/** Accessing symbol of state STATE.  */
#define YY_ACCESSING_SYMBOL(State) YY_CAST (yysymbol_kind_t, yystos[State])

#if YYDEBUG || 0
/* The user-facing name of the symbol whose (internal) number is
   YYSYMBOL.  No bounds checking.  */
static const char *yysymbol_name (yysymbol_kind_t yysymbol) YY_ATTRIBUTE_UNUSED;

/* YYTNAME[SYMBOL-NUM] -- String name of the symbol SYMBOL-NUM.
   First, the terminals, then, starting at YYNTOKENS, nonterminals.  */
static const char *const yytname[] =
{
  "\"end of file\"", "error", "\"invalid token\"", "TOK_PPEQ",
  "TOK_VBracketLeft", "TOK_VBracketRight", "TOK_whitespace", "TOK_opaque",
  "TOK_bstring", "TOK_cstring", "TOK_hstring", "\"identifier\"",
  "TOK_typefromobject", "TOK_valuefromobject", "\"number\"",
  "\"negative number\"", "TOK_realnumber", "TOK_tuple", "TOK_quadruple",
  "TOK_typereference", "TOK_capitalreference", "TOK_typefieldreference",
  "TOK_valuefieldreference", "TOK_Literal", "TOK_ExtValue_BIT_STRING",
  "TOK_ABSENT", "TOK_ABSTRACT_SYNTAX", "TOK_ALL", "TOK_ANY",
  "TOK_APPLICATION", "TOK_AUTOMATIC", "TOK_BEGIN", "TOK_BIT",
  "TOK_BMPString", "TOK_BOOLEAN", "TOK_BY", "TOK_CHARACTER", "TOK_CHOICE",
  "TOK_CLASS", "TOK_COMPONENT", "TOK_COMPONENTS", "TOK_CONSTRAINED",
  "TOK_CONTAINING", "TOK_DEFAULT", "TOK_DEFINITIONS", "TOK_DATE",
  "TOK_DATE_TIME", "TOK_DURATION", "TOK_DEFINED", "TOK_EMBEDDED",
  "TOK_ENCODED", "TOK_ENCODING_CONTROL", "TOK_END", "TOK_ENUMERATED",
  "TOK_EXPLICIT", "TOK_EXPORTS", "TOK_EXTENSIBILITY", "TOK_EXTERNAL",
  "TOK_FALSE", "TOK_FROM", "TOK_GeneralizedTime", "TOK_GeneralString",
  "TOK_GraphicString", "TOK_IA5String", "TOK_IDENTIFIER", "TOK_IMPLICIT",
  "TOK_IMPLIED", "TOK_IMPORTS", "TOK_INCLUDES", "TOK_INSTANCE",
  "TOK_INSTRUCTIONS", "TOK_INTEGER", "TOK_ISO646String", "TOK_MAX",
  "TOK_MIN", "TOK_MINUS_INFINITY", "TOK_NULL", "TOK_NumericString",
  "TOK_OBJECT", "TOK_ObjectDescriptor", "TOK_OCTET", "TOK_OF",
  "TOK_OPTIONAL", "TOK_PATTERN", "TOK_PDV", "TOK_PLUS_INFINITY",
  "TOK_PRESENT", "TOK_PrintableString", "TOK_PRIVATE", "TOK_REAL",
  "TOK_RELATIVE_OID", "TOK_SEQUENCE", "TOK_SET", "TOK_SETTINGS",
  "TOK_SIZE", "TOK_STRING", "TOK_SYNTAX", "TOK_T61String", "TOK_TAGS",
  "TOK_TeletexString", "TOK_TIME", "TOK_TIME_OF_DAY", "TOK_TRUE",
  "TOK_TYPE_IDENTIFIER", "TOK_UNIQUE", "TOK_UNIVERSAL",
  "TOK_UniversalString", "TOK_UTCTime", "TOK_UTF8String",
  "TOK_VideotexString", "TOK_VisibleString", "TOK_WITH",
  "\"UTF-8 byte order mark\"", "TOK_EXCEPT", "'^'", "TOK_INTERSECTION",
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_modulevaluereference",
  "TOK_jer_base64", "TOK_jer_instruction", "TOK_jer_control",
  "\"concrete TypeDeclaration\"", "'{'", "'}'", "'('", "')'", "';'", "','",
  "':'", "'.'", "'['", "']'", "'!'", "'<'", "'@'", "$accept",
  "ParsedGrammar", "ModuleList", "ModuleDefinition", "$@1", "$@2",
  "optObjectIdentifier", "ObjectIdentifier", "ObjectIdentifierBody",
  "ObjectIdentifierElement", "optModuleDefinitionFlags",
  "ModuleDefinitionFlags", "ModuleDefinitionFlag", "optModuleBody",
  "ModuleBody", "AssignmentList", "Assignment", "optImports",
  "ImportsDefinition", "optImportsBundleSet", "ImportsBundleSet",
  "AssignedIdentifier", "ModuleValueReference", "SelectionOption",
  "ImportsBundle", "ImportsList", "ImportsElement", "optExports",
  "ExportsDefinition", "ExportsBody", "ExportsElement", "ValueSet",
  "ValueSetTypeAssignment", "DefinedType", "DataTypeReference",
  "ParameterArgumentList", "ParameterArgumentName", "ActualParameterList",
  "ActualParameter", "$@3", "optComponentTypeLists", "ComponentTypeLists",
  "optVersionNumber", "ComponentType", "AlternativeTypeLists",
  "AlternativeGroupTypes", "AlternativeType", "ObjectClass", "optUNIQUE",
  "FieldSpec", "ClassField", "ClassFieldTypeRef", "ClassFieldTypeRef0",
  "optWithSyntax", "WithSyntax", "$@4", "WithSyntaxList",
  "WithSyntaxToken", "ExtensionAndException", "ExceptionIdentification",
  "Type", "SelectionType", "TaggedType", "DefinedUntaggedType",
  "UntaggedType", "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "ElementSelection", "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ConstructedType", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "NonContainingValue", "$@5", "SimpleValue",
  "ValueActuals", "DefinedValue", "RestrictedCharacterStringValue",
  "Opaque", "OpaqueFirstToken", "BasicTypeId", "BasicTypeIdNotNull",
  "BasicTypeId_UniverationCompatible", "BuiltinType", "NamedBuiltinType",
  "BasicString", "UnionMark", "IntersectionMark", "optConstraint",
  "optManyConstraints", "optSizeOrConstraint", "Constraint",
  "ManyConstraints", "ConstraintSpec", "SubtypeConstraint",
  "ElementSetSpecs", "ElementSetSpec", "Unions", "Intersections",
  "IntersectionElements", "Elements", "SubtypeElements",
  "VSElementSetSpecs", "VSElementSetSpec", "VSUnions", "VSIntersections",
  "VSIntersectionElements", "VSElements", "VSSubtypeElements",
  "PermittedAlphabet", "SizeConstraint", "PatternConstraint", "ValueRange",
  "LowerEndValue", "UpperEndValue", "SingleValue", "TypedValue",
  "OpenTypeValueType", "WrittenType", "BitStringValue", "ContainedSubtype",
  "InnerTypeConstraints", "SingleTypeConstraint",
  "MultipleTypeConstraints", "FullSpecification", "PartialSpecification",
  "TypeConstraints", "NamedConstraint", "optPresenceConstraint",
  "PresenceConstraint", "GeneralConstraint", "UserDefinedConstraint",
  "$@6", "ContentsConstraint", "ConstraintRangeSpec", "TableConstraint",
  "SimpleTableConstraint", "ComponentRelationConstraint", "AtNotationList",
  "AtNotationElement", "ComponentIdList", "optMarker", "Marker",
  "IdentifierList", "IdentifierElement", "NamedNumberList", "NamedNumber",
  "NamedBitList", "NamedBit", "Enumerations", "UniverationList",
  "UniverationElement", "SignedNumber", "RealValue", "optTag", "Tag",
  "TagTypeValue", "TagClass", "TagPlicit", "TypeRefName", "optIdentifier",
  "Identifier", "IdentifierAsReference", "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-500)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-459)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     268,  -500,  -500,    80,    58,    80,  -500,  -500,    80,  -500,
    -500,   -10,    97,   116,  -500,  -500,  -500,  -500,   123,  -500,
      -1,   421,  -500,  -500,   176,   128,   134,   146,   191,   193,
     271,   421,  -500,   172,  -500,  -500,  -500,  -500,  -500,   278,
    -500,  -500,  -500,    92,    86,   270,  -500,   285,  -500,   206,
    -500,   -59,  -500,   216,   245,  -500,   389,  2054,  -500,  -500,
    -500,   460,   247,   258,  -500,   265,   460,  -500,   -13,  -500,
     277,   320,  -500,   395,  -500,  -500,  -500,  -500,  -500,  -500,
    -500,  -500,  -500,  -500,  -500,  -500,  -500,  2054,  -500,  -500,
    -500,  -500,  -500,    31,   351,  -500,  -500,  -500,  -500,  -500,
      80,   460,   326,   335,   341,  -500,   463,   346,   290,   290,
    1716,   121,   488,  -500,  -500,  2137,   290,    78,  1716,   515,
     120,  -500,  -500,  -500,  -500,   407,  -500,  -500,   108,  -500,
     290,  -500,  -500,   363,   457,   415,   498,   459,  -500,   476,
     468,  -500,  -500,  -500,   504,   481,  -500,  -500,   501,   484,
    -500,   567,   569,  -500,  -500,   221,   274,  -500,  -500,  -500,
    -500,   154,  -500,   516,   574,  -500,  -500,    13,  -500,  -500,
    -500,  -500,  -500,  -500,  2137,  -500,  -500,  -500,  -500,   598,
     578,   576,   580,  -500,   699,  -500,  -500,  -500,   195,  1511,
    -500,  -500,   605,    76,   404,  -500,  -500,   307,   556,    45,
     690,   601,  -500,   513,  -500,    62,   385,   717,  -500,  -500,
     574,   309,   836,   652,  -500,  -500,   309,   653,    85,  1716,
     460,  -500,  -500,   574,  -500,  -500,  1614,   606,   604,   969,
    -500,   607,   108,  -500,  -500,  -500,  -500,  -500,  -500,  -500,
    -500,  -500,   608,   613,  1819,  -500,   617,  -500,  -500,   574,
     620,   574,  -500,  -500,  -500,  -500,  -500,   574,   574,  -500,
     621,  -500,  -500,  -500,  -500,   290,   625,    76,  -500,   737,
    -500,  -500,  -500,  1614,  -500,   703,   232,   260,  -500,  -500,
     626,   627,  -500,  -500,   633,  -500,  -500,  -500,  -500,   634,
     636,   633,  -500,  -500,   292,  -500,  -500,   717,   717,   346,
     637,   310,  -500,  -500,  -500,  -500,  -500,   108,   638,   643,
     644,  -500,  -500,   649,  -500,   328,  -500,   650,  -500,   698,
     654,   651,  -500,  -500,    88,    88,   108,   655,   675,   749,
     108,   756,   574,   108,  -500,   208,   783,   470,  -500,    80,
    1199,   662,  -500,   574,   236,  -500,  -500,   664,   413,   511,
    -500,   682,  -500,  -500,  -500,  -500,  -500,   -55,   -33,   666,
     668,  -500,  -500,  -500,   676,  -500,  -500,   680,  -500,   789,
     681,   789,   463,   805,  -500,  -500,  -500,  -500,   683,  -500,
     472,  -500,  -500,  -500,  -500,  -500,   290,   678,   460,  -500,
     701,  1819,   686,  1095,  -500,   689,   687,   413,   511,  -500,
     707,  -500,   108,   808,   742,   710,   691,   694,  -500,  -500,
     596,  -500,  1511,  -500,  -500,  -500,  1511,  2137,  1819,  -500,
    -500,   485,    48,  -500,   108,  -500,    88,   574,    88,    -2,
      88,   365,   708,   708,    -2,    88,   711,   404,   631,   631,
     631,   631,   631,  -500,   717,  -500,   492,  -500,   700,  1900,
    -500,   548,  2137,   574,  -500,  -500,  1900,  -500,    62,   500,
    -500,   717,   500,   290,  -500,   517,  1511,  -500,  -500,  -500,
    -500,    88,    88,   631,  1407,   696,   778,  1819,  -500,  -500,
    -500,  -500,  -500,   574,   705,   140,   704,  1511,   706,  -500,
    1900,   712,  -500,  -500,  1407,  -500,  -500,  1407,  1407,   702,
     716,  1849,  1511,   720,   720,   722,  -500,   290,   828,  -500,
    -500,   290,   828,  -500,  -500,   578,   596,  -500,  1614,  1992,
    1819,  -500,  -500,  1303,  -500,  1095,   713,  -500,   721,  1303,
    1303,  1303,  -500,  1511,  -500,   718,   734,   648,   717,  -500,
     835,  -500,  -500,  -500,  -500,  -500,  -500,  -500,  1614,   671,
      36,  -500,  -500,   574,  -500,   685,  -500,  -500,    88,   -61,
    -500,    88,    88,  -500,  -500,   765,  -500,  -500,  -500,   633,
     633,  -500,   633,   633,  -500,  -500,   717,   531,  -500,   731,
    -500,  -500,  -500,   851,  -500,  -500,  -500,  -500,  -500,   738,
     739,  -500,   743,   746,  -500,   851,  -500,   744,  -500,   745,
    -500,  -500,   633,  -500,  -500,   844,  -500,  -500,  -500,    93,
    -500,  -500,  -500,  -500,    80,  -500,  -500,   752,   754,   511,
    -500,  -500,  -500,   751,  -500,  -500,  -500,  -500,    25,   514,
    -500,   519,   828,  -500,   290,   722,  -500,  -500,   290,  -500,
    -500,   835,  -500,  -500,  -500,  -500,  -500,  -500,   758,   511,
    -500,  -500,  -500,  1614,  1614,  -500,   545,   760,   633,  -500,
    -500,  -500,  -500,    88,  -500,  -500,   775,  -500,   762,   773,
    1819,   771,   513,  -500,  -500,  -500,  -500,   555,  1511,  1511,
     596,  1819,   776,   552,  -500,  -500,   574,   777,  -500,  1199,
    -500,   717,   779,  -500,  -500,   720,  -500,  -500,  -500,  -500,
     828,  -500,   828,  1095,   554,   564,  -500,   631,  -500,  -500,
    -500,  -500,  -500,  -500,    18,  -500,    28,  -500,  -500,   835,
    -500,   717,  -500,   717,   212,  -500,  -500,  -500,   779,   717,
    -500,  -500,  -500,  -500,  -500,  -500,   633,    61,  -500,   513,
    -500,   572,  -500,  -500,  -500,  -500,  -500,  -500,  -500,  -500,
    -500,    61,   101,  -500,  -500,  -500,  -500,   156,  -500,  -500,
    -500
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   457,   458,     0,     0,     3,     4,     6,     2,     1,
       5,     9,     0,     0,    10,   461,    17,    12,     0,    13,
      15,    18,    11,    14,     0,     0,     0,     0,     0,     0,
       0,    19,    20,     0,    26,    24,    22,    25,    23,     0,
      21,    16,     7,    60,     0,     0,    28,    38,    61,     0,
      64,     0,    65,    67,    69,     8,    42,     0,    39,    63,
      62,     0,     0,     0,    41,     0,    43,    44,     0,    54,
      56,    58,   277,     0,   278,   279,   280,   281,   282,   290,
     283,   284,   285,   286,   287,   288,   289,    29,    30,    34,
      32,    33,    37,   444,   444,    66,    68,    70,    40,    45,
       0,     0,     0,     0,    36,    31,   444,     0,   444,   444,
       0,   450,     0,   162,   161,     0,   444,   454,     0,     0,
      46,    55,    57,    59,    35,     0,    79,    78,   444,   446,
     444,   447,   201,   191,   192,     0,   188,     0,   250,     0,
       0,   261,   263,   264,     0,   268,   255,   259,     0,   267,
     248,     0,     0,   251,   254,   299,   299,   260,   262,   258,
     174,     0,    82,     0,   297,   173,   176,    74,   270,   249,
     266,   175,   271,   265,     0,    84,   452,   453,   451,     0,
       0,   191,   192,   165,   445,   456,   455,   448,     0,     0,
      50,    47,    51,    48,     0,   163,   445,     0,     0,     0,
       0,   269,   257,   444,   256,     0,     0,     0,   253,   252,
       0,   444,     0,     0,   300,   301,   444,     0,   444,     0,
       0,   167,   304,   298,    76,    77,     0,     0,     0,     0,
      72,     0,   444,   370,   241,   371,   234,   441,   442,   443,
     242,   243,   191,   192,     0,   224,   223,   225,   221,   297,
       0,   297,   361,   216,   218,   219,   228,   297,   297,   214,
       0,   365,   229,   226,   227,   444,   462,   463,   233,     0,
      53,   231,   232,     0,    49,   444,   444,     0,   125,   202,
     457,   458,   207,   208,   195,   204,   206,   193,   203,   457,
     458,   198,   194,   276,     0,   421,   423,     0,     0,   461,
     156,     0,   112,   120,   119,   121,   169,   444,   439,     0,
     432,   433,   438,   435,   190,     0,   424,     0,   352,     0,
       0,   100,   101,   111,   415,   415,   444,   461,     0,     0,
     444,     0,     0,   444,   357,     0,     0,     0,   309,   221,
       0,   373,   360,   297,     0,   306,   308,   310,   313,   315,
     317,   319,   321,   325,   326,   331,   332,     0,   323,     0,
     375,   324,   330,   307,   391,   393,   392,   403,   404,   459,
       0,   459,   444,     0,    83,    86,    85,   305,   223,    97,
       0,    89,    92,    91,    94,    95,   444,   462,     0,   449,
       0,     0,   334,     0,   349,     0,   335,   339,   341,   343,
     345,   347,   444,     0,     0,     0,     0,     0,   223,   217,
       0,   166,     0,   368,   364,   367,     0,     0,     0,   236,
      52,     0,   212,   209,   444,   128,   415,   141,   415,   415,
     415,   212,   123,   123,   415,   415,   146,     0,     0,     0,
       0,     0,     0,   275,     0,   189,     0,   428,     0,     0,
     177,   444,     0,   297,   118,   117,     0,   273,     0,     0,
     272,     0,     0,   444,   178,   444,     0,   417,   108,   416,
     109,   415,   415,     0,     0,     0,   396,     0,   351,   372,
     353,   354,   333,     0,     0,     0,     0,     0,   374,   302,
       0,     0,   291,   292,     0,   293,   294,     0,     0,   399,
       0,     0,     0,     0,     0,   461,   180,   444,   460,   179,
     184,   444,   460,    81,    80,     0,     0,    75,     0,     0,
       0,    88,    87,     0,   350,     0,     0,    71,     0,     0,
       0,     0,   164,     0,   235,   237,   238,     0,     0,   246,
     222,   244,   247,   362,   363,   369,   220,   230,     0,     0,
     415,   129,   139,   142,   137,     0,   136,   140,   415,   123,
     124,   415,   415,   134,   135,     0,   122,   147,   126,   197,
     199,   205,   196,   200,   422,   274,     0,     0,   157,     0,
     158,   159,   462,   104,   113,   172,   168,   440,   434,     0,
       0,   425,     0,     0,   110,   104,   102,     0,   418,     0,
     107,   106,   329,   314,   394,     0,   397,   378,   376,     0,
     377,   379,   380,   405,     0,   322,   327,     0,   311,   316,
     318,   320,   400,   401,   359,   355,   358,   328,     0,     0,
     409,     0,   169,   169,   444,     0,   181,   169,   444,   185,
      73,    98,    90,    93,    96,   340,   338,   348,   336,   342,
     344,   346,   215,     0,     0,   245,     0,   213,   143,   138,
     210,   211,   131,   415,   133,   130,     0,   429,     0,     0,
       0,     0,   444,   437,   436,   427,   426,   444,     0,     0,
       0,     0,     0,     0,   383,   463,   295,     0,   303,     0,
     402,     0,   411,   413,   408,     0,   407,   171,   170,   183,
     445,   187,   445,     0,     0,     0,   145,     0,   132,   148,
     430,   431,   160,   105,     0,   115,     0,   419,   420,   395,
     398,     0,   381,     0,   386,   296,   406,   312,   412,     0,
     410,   182,   186,   337,   239,   240,   144,     0,   114,   444,
     103,     0,   384,   389,   390,   388,   385,   387,   414,   152,
     153,     0,     0,   150,   154,   116,   382,     0,   149,   151,
     155
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -500,  -500,   906,   353,  -500,  -500,  -500,   797,  -500,   900,
    -500,  -500,   889,  -500,  -500,  -500,   834,  -500,  -500,  -500,
    -500,  -500,  -500,  -500,   856,  -500,   823,  -500,  -500,  -500,
     870,   417,  -500,  -105,  -500,   816,   729,  -272,   422,  -500,
     723,   264,   354,   489,  -500,  -500,  -425,   581,  -405,  -500,
     520,   674,  -500,  -500,  -500,  -500,   205,  -421,  -207,  -416,
     411,    43,  -500,   -99,   118,  -161,  -500,  -357,   -77,   506,
    -500,    51,   753,  -174,   524,  -374,   684,   692,  -500,  -215,
    -191,  -500,  -131,   724,   165,  -500,  -494,  -500,  -500,   273,
    -500,  -500,    82,    11,   568,  -378,  -500,  -198,   810,   -94,
       2,  -500,  -500,  -500,  -333,  -500,   473,   474,  -278,  -201,
    -500,  -385,  -500,   441,   442,  -318,  -500,  -500,   563,  -500,
    -500,  -500,  -500,   491,  -400,    -6,    71,  -500,  -500,  -500,
    -500,  -500,  -500,  -500,   252,   251,  -500,  -500,  -500,  -500,
    -500,  -500,  -500,  -500,  -500,  -500,   471,   295,   303,   228,
    -500,  -500,   551,  -500,   537,  -500,   423,  -500,  -500,   542,
     161,  -500,   -44,   -91,  -500,  -500,  -500,    -9,   639,   -12,
    -499,  -473
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    43,    13,    14,    18,    19,
      30,    31,    32,    45,    46,    87,    88,    57,    58,    65,
      66,   192,   193,   270,    67,    68,    69,    47,    48,    51,
      52,   230,    89,   249,    90,   161,   162,   380,   381,   516,
     320,   321,   672,   322,   301,   714,   302,   126,   561,   277,
     278,   426,   427,   566,   567,   737,   752,   753,   303,   578,
     112,   113,   114,   341,   383,   305,   452,   506,   453,   164,
     165,   251,   167,   284,   285,   286,   429,   430,    91,   252,
     253,   410,   254,   274,   255,   256,   540,   541,   168,   169,
     170,   171,   258,   173,   494,   497,   724,   221,   213,   222,
     223,   344,   345,   346,   347,   348,   349,   350,   351,   394,
     395,   396,   397,   398,   399,   400,   401,   353,   354,   355,
     356,   357,   625,   358,   259,   359,   360,   262,   361,   362,
     608,   610,   611,   612,   683,   684,   746,   747,   363,   364,
     680,   365,   501,   366,   367,   368,   629,   630,   692,   468,
     469,   294,   295,   315,   316,   446,   447,   309,   310,   311,
     263,   264,   115,   265,   117,   179,   187,     7,   507,   266,
     267,   268
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   421,   116,   116,   323,   160,    20,   486,   526,   323,
     160,   352,   543,   160,   510,   116,   544,   130,   130,   174,
     530,   342,   641,   738,   291,   130,   584,   174,   562,   409,
     224,   225,    54,   740,   106,    53,    15,   116,   342,   130,
     587,   466,   107,   560,    71,    94,   100,    70,    93,    54,
     325,   411,    53,   413,    71,   325,    15,    70,     9,   414,
     415,   214,   214,   499,   129,   131,   212,   749,    92,   160,
      60,    61,   184,    15,   617,    94,   237,   238,    93,   466,
     467,   500,   282,   283,   750,  -356,   196,   616,   372,    71,
     250,   120,    70,   271,   272,   384,   107,    15,    92,     1,
       2,   175,   627,  -356,    15,     1,     2,   749,    15,   175,
     685,    16,   116,    49,   160,    12,   318,   101,   467,   107,
     116,   160,   282,   283,   750,   116,    24,   116,   174,   377,
     555,   466,   185,   652,    15,   386,   686,    16,   226,   352,
     646,   116,   384,   186,   -27,   488,   455,    44,   739,   342,
     176,   636,   108,   109,   663,   639,   110,   691,   465,   306,
      21,   166,   749,   212,   111,   472,   166,   306,   160,   166,
     467,   293,   306,   548,   130,   212,   524,   282,   283,   750,
     549,   308,   386,   260,   116,   116,   719,   296,   287,   292,
      33,   307,   172,   313,   751,   317,   603,   172,    34,   326,
     172,   273,   342,   546,   326,   645,   108,   109,   376,   177,
     175,   375,   682,   651,   387,    50,   116,   480,   111,    15,
     621,   417,   685,    17,   685,   166,   178,   758,   163,   108,
     109,   291,    35,   183,   751,   116,   163,   743,   478,   116,
     190,   111,   116,   107,    36,    12,   304,   715,   686,    22,
     686,   598,   431,   423,   324,   586,   172,    37,   323,   324,
     261,   387,   606,   306,   569,   570,   613,   572,   573,   382,
     166,   530,   614,   352,    39,   697,   656,   166,   717,   718,
     218,   116,   306,   342,   219,   445,   448,     1,     2,   751,
     760,    38,   227,   352,   744,   130,   352,   352,   745,   602,
      41,   172,   594,   342,   325,   644,   342,   342,   172,    42,
     342,   116,   160,   250,   755,   210,   382,   250,   733,   279,
     299,   232,    55,   481,   166,   219,   280,   281,   282,   283,
     485,   759,   342,   116,   342,    59,   759,   163,   342,   342,
     342,    62,   519,   731,   160,   732,   211,   160,   212,   319,
     454,   160,    56,   108,   109,   172,   727,   508,    10,   512,
     116,    10,   107,   754,   489,   111,   312,   597,   210,   471,
      63,   490,   130,    96,   116,   658,   522,   754,   754,   521,
       3,   704,   705,   754,    97,   160,   436,   384,   250,   607,
     437,   385,   535,   536,    98,   287,   292,   132,   542,   216,
      15,   212,   102,   250,   181,   182,   260,   306,     1,     2,
     260,   108,   109,   160,   160,   104,   634,   384,   443,   306,
     638,   306,   444,   111,   550,   275,   276,   386,   300,   553,
     108,   109,   296,   559,   250,   -99,   450,   582,   385,   307,
     451,    25,   111,   160,   582,   103,   313,   582,    64,   317,
     582,    26,   122,   326,   460,   712,   377,   386,   461,   377,
     599,   123,   257,   633,   124,   377,   720,   637,   166,   558,
     323,    15,   108,   109,   107,    27,   118,    28,   582,     1,
       2,   260,   128,   261,   111,   343,    29,   261,   352,  -457,
     548,   180,   212,  -457,   304,   197,   260,   549,   342,   172,
     166,   125,   343,   166,   542,   119,   387,   166,   324,   483,
     484,    15,   342,   236,   237,   238,   325,   127,   189,   406,
     407,   595,   384,   384,   299,   535,   536,   260,   299,   492,
     493,   172,   194,   736,   172,   545,   387,   261,   172,   195,
     199,   166,    15,   130,   236,   668,   200,   130,   160,   160,
     406,   407,   583,   470,   201,   698,   699,   319,   261,   299,
     701,   382,   386,   386,   448,   582,   299,   579,   288,   166,
     166,   202,   172,   261,   579,   289,   290,   282,   283,   250,
     250,   116,   206,  -458,   108,   109,   116,  -458,   204,   198,
     700,   382,   725,   203,   702,   319,   111,   582,   517,   166,
     172,   172,   518,   539,   261,   687,   205,    15,   579,   207,
     581,   547,   228,   343,   580,   518,   693,   581,   575,   312,
     590,   580,   576,   593,   589,   495,   496,   592,   306,   373,
     172,   208,   300,   306,   108,   109,   300,   643,   108,   109,
     694,   387,   387,   403,   695,   696,   111,   220,   116,   695,
     111,   581,   282,   283,   552,   580,   554,   556,   557,    15,
     307,   534,   563,   564,   209,   326,   343,   300,   542,   108,
     109,   706,   260,   260,   300,   518,   108,   109,   722,   693,
     734,   111,   723,   385,   518,   257,   428,   433,   111,   257,
     735,   657,   282,   283,   518,   306,   382,   382,   756,   600,
     601,   212,   723,   229,   166,   166,   660,   661,   197,   582,
     231,   582,   198,   385,   107,   304,   269,   748,   215,   215,
     324,    15,   288,   422,   423,   297,   298,   307,    15,   289,
     290,   282,   283,   369,   371,   172,   172,   388,   389,   257,
     404,   476,   669,   402,   479,   405,   424,   343,  -366,   261,
     261,   412,   416,    15,   279,   534,   418,   420,   438,   439,
     257,   280,   281,   282,   283,   440,   441,   343,   442,   457,
     343,   343,   449,   456,   458,   257,   459,   462,   659,   463,
     464,   465,   304,   514,   475,   425,   662,   473,   474,   664,
     665,   477,   482,   487,   491,   498,   343,   502,   343,  -365,
     505,   503,   343,   343,   343,   504,   257,   509,   515,   520,
    -248,   533,   560,   532,   523,   527,   525,   528,   385,   385,
     531,   604,   565,   537,   108,   109,   538,   577,   605,  -127,
     609,   618,   615,  -127,   623,   551,   111,  -364,   622,   635,
     648,   647,   655,   653,   233,   234,   235,   327,   132,   236,
     237,   238,   239,   240,   241,   242,   243,   628,   632,   654,
     135,   666,   670,   328,   136,   671,   673,   674,   137,    72,
     138,   675,   139,   140,   676,   678,   679,   329,   330,   681,
     688,   141,   142,   143,   689,   144,   331,   690,   703,   145,
     710,   708,   707,   146,   245,   332,   147,    74,    75,    76,
     709,   711,   713,   726,   333,   148,   721,   149,    77,     8,
     334,   729,   246,    78,   151,    79,   152,   191,    23,   335,
      40,   105,    99,    80,   121,   153,   154,   155,   156,   336,
     210,    95,   640,    81,   188,    82,   157,   158,   247,   370,
     642,   716,    83,   159,    84,    85,    86,   337,   374,   677,
     432,   257,   257,   513,   596,   338,   757,   568,   585,   314,
     434,   339,   343,   340,   571,   529,   217,   619,   435,   111,
     649,   620,   650,   741,   742,   631,   343,   233,   234,   235,
     327,   132,   236,   237,   238,   239,   240,   241,   242,   243,
     730,   419,   626,   135,   728,   574,   390,   136,   591,   667,
     588,   137,    72,   138,     0,   139,   140,     0,     0,     0,
     511,   391,     0,     0,   141,   142,   143,     0,   144,     0,
       0,     0,   145,     0,     0,     0,   146,   245,   332,   147,
      74,    75,    76,     0,     0,     0,     0,   333,   148,     0,
     149,    77,     0,   334,     0,   246,    78,   151,    79,   152,
       0,     0,   335,     0,     0,     0,    80,     0,   153,   154,
     155,   156,   336,   210,     0,     0,    81,     0,    82,   157,
     158,   247,     0,     0,     0,    83,   159,    84,    85,    86,
     337,     0,     0,     0,     0,     0,     0,     0,   392,     0,
       0,     0,     0,     0,   248,     0,   393,     0,     0,     0,
       0,     0,   111,   233,   234,   235,   327,   132,   236,   237,
     238,   239,   240,   241,   242,   243,     0,     0,     0,   135,
       0,     0,   390,   136,     0,     0,     0,   137,    72,   138,
       0,   139,   140,     0,     0,     0,     0,   391,     0,     0,
     141,   142,   143,     0,   144,     0,     0,     0,   145,     0,
       0,     0,   146,   245,   332,   147,    74,    75,    76,     0,
       0,     0,     0,   333,   148,     0,   149,    77,     0,   334,
       0,   246,    78,   151,    79,   152,     0,     0,   335,     0,
       0,     0,    80,     0,   153,   154,   155,   156,   336,   210,
       0,     0,    81,     0,    82,   157,   158,   247,     0,     0,
       0,    83,   159,    84,    85,    86,   337,   233,   234,   235,
     327,   132,   236,   237,   238,   239,   240,   241,   242,   243,
     248,     0,   393,   135,     0,     0,   328,   136,   111,     0,
       0,   137,    72,   138,     0,   139,   140,     0,     0,     0,
       0,     0,     0,     0,   141,   142,   143,     0,   144,     0,
       0,     0,   145,     0,     0,     0,   146,   245,   332,   147,
      74,    75,    76,     0,     0,     0,     0,   333,   148,     0,
     149,    77,     0,   334,     0,   246,    78,   151,    79,   152,
       0,     0,   335,     0,     0,     0,    80,     0,   153,   154,
     155,   156,   336,   210,     0,     0,    81,     0,    82,   157,
     158,   247,     0,     0,     0,    83,   159,    84,    85,    86,
     337,   233,   234,   235,   327,   132,   236,   237,   238,   239,
     240,   241,   242,   243,   248,     0,   340,   135,     0,     0,
       0,   136,   111,     0,     0,   137,    72,   138,     0,   139,
     140,     0,     0,     0,     0,   391,     0,     0,   141,   142,
     143,     0,   144,     0,     0,     0,   145,     0,     0,     0,
     146,   245,   332,   147,    74,    75,    76,     0,     0,     0,
       0,   333,   148,     0,   149,    77,     0,   334,     0,   246,
      78,   151,    79,   152,     0,     0,   335,     0,     0,     0,
      80,     0,   153,   154,   155,   156,   336,   210,     0,     0,
      81,     0,    82,   157,   158,   247,     0,     0,     0,    83,
     159,    84,    85,    86,   337,   233,   234,   235,   327,   132,
     236,   237,   238,   239,   240,   241,   242,   243,   248,     0,
     393,   135,     0,     0,     0,   136,   111,     0,     0,   137,
      72,   138,     0,   139,   140,     0,     0,     0,     0,     0,
       0,     0,   141,   142,   143,     0,   144,     0,     0,     0,
     145,     0,     0,     0,   146,   245,   332,   147,    74,    75,
      76,     0,     0,     0,     0,   333,   148,     0,   149,    77,
       0,   334,     0,   246,    78,   151,    79,   152,     0,     0,
     335,     0,     0,     0,    80,     0,   153,   154,   155,   156,
     336,   210,     0,     0,    81,     0,    82,   157,   158,   247,
       0,     0,     0,    83,   159,    84,    85,    86,   337,   233,
     234,   235,    15,   132,   236,   237,   238,   239,   240,   241,
     242,   243,   248,     0,   340,   135,     0,     0,     0,   136,
     111,     0,     0,   137,    72,   138,     0,   139,   140,     0,
       0,     0,     0,   244,     0,     0,   141,   142,   143,     0,
     144,     0,     0,     0,   145,     0,     0,     0,   146,   245,
       0,   147,    74,    75,    76,     0,     0,     0,     0,     0,
     148,     0,   149,    77,     0,     0,     0,   246,    78,   151,
      79,   152,     0,     0,     0,     0,     0,     0,    80,     0,
     153,   154,   155,   156,     0,     0,     0,     0,    81,     0,
      82,   157,   158,   247,     0,     0,     0,    83,   159,    84,
      85,    86,   233,   234,   235,   299,   132,   236,   237,   238,
     239,   240,   241,   242,   243,     0,   248,     0,   135,     0,
       0,     0,   136,     0,   111,     0,   137,    72,   138,     0,
     139,   140,     0,     0,     0,     0,     0,     0,     0,   141,
     142,   143,     0,   144,     0,     0,     0,   145,     0,     0,
       0,   146,   245,     0,   147,    74,    75,    76,     0,     0,
       0,     0,     0,   148,     0,   149,    77,     0,     0,     0,
     378,    78,   151,    79,   152,     0,     0,     0,     0,     0,
       0,    80,     0,   153,   154,   155,   156,     0,     0,     0,
       0,    81,     0,    82,   157,   158,   247,     0,     0,     0,
      83,   159,    84,    85,    86,     0,     0,     0,   132,     0,
       0,     0,     0,     0,     0,   133,   134,     0,     0,   379,
     135,     0,     0,     0,   136,     0,     0,   111,   137,    72,
     138,     0,   139,   140,     0,     0,     0,     0,     0,     0,
       0,   141,   142,   143,     0,   144,     0,     0,     0,   145,
       0,     0,     0,   146,     0,     0,   147,    74,    75,    76,
       0,     0,     0,     0,     0,   148,     0,   149,    77,     0,
       0,     0,   150,    78,   151,    79,   152,     0,     0,     0,
       0,     0,     0,    80,     0,   153,   154,   155,   156,     0,
       0,     0,     0,    81,     0,    82,   157,   158,     0,     0,
       0,     0,    83,   159,    84,    85,    86,   233,   234,   235,
      15,     0,   236,   237,   238,   239,   240,   241,   406,   407,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   111,
       0,     0,     0,     0,     0,     0,     0,   233,   234,   235,
      15,   244,   236,   237,   238,   239,   240,   241,   406,   407,
       0,     0,     0,     0,     0,     0,     0,   245,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   408,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   245,     0,     0,
       0,    15,   132,   236,   237,   238,     0,     0,     0,   242,
     243,   247,   624,     0,   135,   408,     0,     0,   136,     0,
       0,     0,   137,    72,   138,     0,   139,   140,     0,     0,
       0,     0,     0,     0,   248,   141,   142,   143,     0,   144,
       0,   247,     0,   145,     0,     0,     0,   146,     0,     0,
     147,    74,    75,    76,     0,     0,     0,     0,     0,   148,
       0,   149,    77,     0,   248,     0,   150,    78,   151,    79,
     152,     0,     0,     0,     0,     0,     0,    80,     0,   153,
     154,   155,   156,     0,     0,     0,     0,    81,     0,    82,
     157,   158,     0,   231,   132,     0,    83,   159,    84,    85,
      86,   181,   182,     0,     0,     0,   135,     0,     0,     0,
     136,     0,     0,     0,   137,    72,   138,     0,   139,   140,
       0,     0,     0,     0,     0,     0,     0,   141,   142,   143,
       0,   144,     0,     0,     0,   145,     0,     0,     0,   146,
       0,     0,   147,    74,    75,    76,     0,     0,     0,     0,
       0,   148,     0,   149,    77,    15,     0,     0,   150,    78,
     151,    79,   152,     1,     2,     0,     0,     0,     0,    80,
       0,   153,   154,   155,   156,     0,     0,    72,     0,    81,
       0,    82,   157,   158,     0,     0,     0,     0,    83,   159,
      84,    85,    86,     0,     0,    73,     0,     0,     0,     0,
       0,     0,     0,     0,     0,    74,    75,    76,     0,     0,
       0,     0,     0,     0,     0,     0,    77,     0,     0,     0,
       0,    78,     0,    79,     0,     0,     0,     0,     0,     0,
       0,    80,     0,     0,     0,     0,     0,     0,     0,   132,
       0,    81,     0,    82,     0,     0,   181,   182,     0,     0,
      83,   135,    84,    85,    86,   136,     0,     0,     0,   137,
      72,   138,     0,   139,   140,     0,     0,     0,     0,     0,
       0,     0,   141,   142,   143,     0,   144,     0,     0,     0,
     145,     0,     0,     0,   146,     0,     0,   147,    74,    75,
      76,     0,     0,     0,     0,     0,   148,     0,   149,    77,
       0,     0,     0,   150,    78,   151,    79,   152,     0,     0,
       0,     0,     0,     0,    80,     0,   153,   154,   155,   156,
       0,     0,     0,     0,    81,     0,    82,   157,   158,     0,
       0,     0,     0,    83,   159,    84,    85,    86
};

static const yytype_int16 yycheck[] =
{
      12,   273,    93,    94,   211,   110,    18,   340,   393,   216,
     115,   212,   412,   118,   371,   106,   416,   108,   109,   110,
     398,   212,   516,     5,   198,   116,   451,   118,   433,   244,
      17,    18,    44,     5,     3,    44,    11,   128,   229,   130,
     456,    43,    11,   104,    56,    57,    59,    56,    57,    61,
     211,   249,    61,   251,    66,   216,    11,    66,     0,   257,
     258,   155,   156,   118,   108,   109,   127,     6,    57,   174,
     129,   130,   116,    11,   490,    87,    14,    15,    87,    43,
      82,   136,    21,    22,    23,   118,   130,   487,     3,   101,
     189,   100,   101,    17,    18,   226,    11,    11,    87,    19,
      20,   110,   502,   136,    11,    19,    20,     6,    11,   118,
     609,    14,   203,    27,   219,   125,   210,   130,    82,    11,
     211,   226,    21,    22,    23,   216,   127,   218,   219,   223,
     132,    43,    54,   533,    11,   226,   609,    14,   125,   340,
     525,   232,   273,    65,    52,   343,   307,    55,   130,   340,
      29,   508,   121,   122,   559,   512,   125,   132,   130,   203,
      44,   110,     6,   127,   133,   326,   115,   211,   273,   118,
      82,   126,   216,   125,   265,   127,   391,    21,    22,    23,
     132,   119,   273,   189,   275,   276,   680,   199,   197,   198,
      14,   203,   110,   205,   133,   207,   474,   115,    70,   211,
     118,   125,   393,   418,   216,   523,   121,   122,   220,    88,
     219,   220,   119,   531,   226,   129,   307,     9,   133,    11,
     498,   265,   721,   126,   723,   174,   105,   126,   110,   121,
     122,   405,    98,   115,   133,   326,   118,    25,   332,   330,
     120,   133,   333,    11,    98,   125,   203,   672,   721,   126,
     723,   466,    20,    21,   211,   453,   174,    66,   465,   216,
     189,   273,   477,   307,   438,   439,   126,   441,   442,   226,
     219,   649,   132,   474,     3,   632,   548,   226,   678,   679,
     126,   372,   326,   474,   130,   297,   298,    19,    20,   133,
     134,    98,   174,   494,    82,   386,   497,   498,    86,   473,
     128,   219,   463,   494,   465,   520,   497,   498,   226,    31,
     501,   402,   417,   412,   739,    94,   273,   416,   703,    12,
      11,   126,    52,   335,   273,   130,    19,    20,    21,    22,
     339,   752,   523,   424,   525,   129,   757,   219,   529,   530,
     531,   125,   386,   700,   449,   702,   125,   452,   127,    40,
     307,   456,    67,   121,   122,   273,   689,   369,     5,   371,
     451,     8,    11,   737,   128,   133,   205,   466,    94,   326,
     125,   135,   463,   126,   465,   549,   388,   751,   752,   388,
     112,   653,   654,   757,   126,   490,   126,   518,   487,   483,
     130,   226,   404,   405,   129,   404,   405,    12,   410,   125,
      11,   127,   125,   502,    19,    20,   412,   451,    19,    20,
     416,   121,   122,   518,   519,    20,   507,   548,   126,   463,
     511,   465,   130,   133,   422,    21,    22,   518,   119,   427,
     121,   122,   444,   431,   533,   126,   126,   449,   273,   451,
     130,    20,   133,   548,   456,   125,   458,   459,    59,   461,
     462,    30,   126,   465,   126,   670,   550,   548,   130,   553,
     466,   126,   189,   507,   123,   559,   681,   511,   417,   104,
     677,    11,   121,   122,    11,    54,   125,    56,   490,    19,
      20,   487,   136,   412,   133,   212,    65,   416,   689,   126,
     125,     3,   127,   130,   451,   132,   502,   132,   689,   417,
     449,    38,   229,   452,   516,    94,   518,   456,   465,    39,
      40,    11,   703,    13,    14,    15,   677,   106,     3,    19,
      20,     4,   653,   654,    11,   537,   538,   533,    11,   116,
     117,   449,   125,   707,   452,   417,   548,   466,   456,   128,
     125,   490,    11,   634,    13,    14,    48,   638,   653,   654,
      19,    20,     4,   325,    95,   632,   633,    40,   487,    11,
     637,   518,   653,   654,   576,   577,    11,   449,    12,   518,
     519,    95,   490,   502,   456,    19,    20,    21,    22,   678,
     679,   672,    81,   126,   121,   122,   677,   130,    84,   132,
     634,   548,   686,   125,   638,    40,   133,   609,   126,   548,
     518,   519,   130,     7,   533,   614,   125,    11,   490,   125,
     449,   126,    14,   340,   449,   130,   628,   456,   126,   458,
     459,   456,   130,   462,   459,   114,   115,   462,   672,   218,
     548,    64,   119,   677,   121,   122,   119,   519,   121,   122,
     126,   653,   654,   232,   130,   126,   133,   131,   739,   130,
     133,   490,    21,    22,   426,   490,   428,   429,   430,    11,
     672,    13,   434,   435,    95,   677,   393,   119,   680,   121,
     122,   126,   678,   679,   119,   130,   121,   122,   126,   691,
     126,   133,   130,   518,   130,   412,   275,   276,   133,   416,
     126,    20,    21,    22,   130,   739,   653,   654,   126,   471,
     472,   127,   130,   125,   653,   654,    21,    22,   132,   721,
      11,   723,   132,   548,    11,   672,   111,   729,   155,   156,
     677,    11,    12,    20,    21,    35,   125,   739,    11,    19,
      20,    21,    22,    81,    81,   653,   654,   131,   134,   466,
     132,   330,   577,   136,   333,   132,    43,   474,   131,   678,
     679,   131,   131,    11,    12,    13,   131,    20,   132,   132,
     487,    19,    20,    21,    22,   132,   132,   494,   132,   126,
     497,   498,   135,   135,   130,   502,   127,   127,   550,    81,
     126,   130,   739,   372,    35,    82,   558,   132,   113,   561,
     562,    35,     9,   131,   130,   113,   523,   131,   525,   131,
      11,   125,   529,   530,   531,   125,   533,   126,     3,   131,
     127,     3,   104,   402,   113,   126,   130,   130,   653,   654,
     113,   125,   111,   132,   121,   122,   132,   127,    50,   126,
     125,   119,   128,   130,   118,   424,   133,   131,   136,    11,
     119,   128,     7,   125,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,   137,   136,   125,
      24,    96,   131,    27,    28,    14,   128,   128,    32,    33,
      34,   128,    36,    37,   128,   131,   131,    41,    42,    35,
     128,    45,    46,    47,   130,    49,    50,   136,   130,    53,
     128,   663,   132,    57,    58,    59,    60,    61,    62,    63,
     125,   128,   131,   126,    68,    69,   130,    71,    72,     3,
      74,   132,    76,    77,    78,    79,    80,   120,    18,    83,
      31,    87,    66,    87,   101,    89,    90,    91,    92,    93,
      94,    61,   515,    97,   118,    99,   100,   101,   102,   216,
     518,   677,   106,   107,   108,   109,   110,   111,   219,   595,
     276,   678,   679,   372,   465,   119,   751,   437,   452,   206,
     276,   125,   689,   127,   440,   397,   156,   494,   276,   133,
     529,   497,   530,   721,   723,   504,   703,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
     695,   267,   501,    24,   691,   444,    27,    28,   461,   576,
     458,    32,    33,    34,    -1,    36,    37,    -1,    -1,    -1,
     371,    42,    -1,    -1,    45,    46,    47,    -1,    49,    -1,
      -1,    -1,    53,    -1,    -1,    -1,    57,    58,    59,    60,
      61,    62,    63,    -1,    -1,    -1,    -1,    68,    69,    -1,
      71,    72,    -1,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    -1,    -1,    -1,    87,    -1,    89,    90,
      91,    92,    93,    94,    -1,    -1,    97,    -1,    99,   100,
     101,   102,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   119,    -1,
      -1,    -1,    -1,    -1,   125,    -1,   127,    -1,    -1,    -1,
      -1,    -1,   133,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    -1,    -1,    -1,    24,
      -1,    -1,    27,    28,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    37,    -1,    -1,    -1,    -1,    42,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    58,    59,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    68,    69,    -1,    71,    72,    -1,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    -1,
      -1,    -1,    87,    -1,    89,    90,    91,    92,    93,    94,
      -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
     125,    -1,   127,    24,    -1,    -1,    27,    28,   133,    -1,
      -1,    32,    33,    34,    -1,    36,    37,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    45,    46,    47,    -1,    49,    -1,
      -1,    -1,    53,    -1,    -1,    -1,    57,    58,    59,    60,
      61,    62,    63,    -1,    -1,    -1,    -1,    68,    69,    -1,
      71,    72,    -1,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    -1,    -1,    -1,    87,    -1,    89,    90,
      91,    92,    93,    94,    -1,    -1,    97,    -1,    99,   100,
     101,   102,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,   125,    -1,   127,    24,    -1,    -1,
      -1,    28,   133,    -1,    -1,    32,    33,    34,    -1,    36,
      37,    -1,    -1,    -1,    -1,    42,    -1,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,
      57,    58,    59,    60,    61,    62,    63,    -1,    -1,    -1,
      -1,    68,    69,    -1,    71,    72,    -1,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,
      87,    -1,    89,    90,    91,    92,    93,    94,    -1,    -1,
      97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,   125,    -1,
     127,    24,    -1,    -1,    -1,    28,   133,    -1,    -1,    32,
      33,    34,    -1,    36,    37,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,
      53,    -1,    -1,    -1,    57,    58,    59,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    68,    69,    -1,    71,    72,
      -1,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    -1,    -1,    -1,    87,    -1,    89,    90,    91,    92,
      93,    94,    -1,    -1,    97,    -1,    99,   100,   101,   102,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,   125,    -1,   127,    24,    -1,    -1,    -1,    28,
     133,    -1,    -1,    32,    33,    34,    -1,    36,    37,    -1,
      -1,    -1,    -1,    42,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      -1,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,
      69,    -1,    71,    72,    -1,    -1,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    -1,    -1,    -1,    87,    -1,
      89,    90,    91,    92,    -1,    -1,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    -1,   125,    -1,    24,    -1,
      -1,    -1,    28,    -1,   133,    -1,    32,    33,    34,    -1,
      36,    37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,
      46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,
      -1,    57,    58,    -1,    60,    61,    62,    63,    -1,    -1,
      -1,    -1,    -1,    69,    -1,    71,    72,    -1,    -1,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,    -1,
      -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,
     106,   107,   108,   109,   110,    -1,    -1,    -1,    12,    -1,
      -1,    -1,    -1,    -1,    -1,    19,    20,    -1,    -1,   125,
      24,    -1,    -1,    -1,    28,    -1,    -1,   133,    32,    33,
      34,    -1,    36,    37,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,
      -1,    -1,    -1,    57,    -1,    -1,    60,    61,    62,    63,
      -1,    -1,    -1,    -1,    -1,    69,    -1,    71,    72,    -1,
      -1,    -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    87,    -1,    89,    90,    91,    92,    -1,
      -1,    -1,    -1,    97,    -1,    99,   100,   101,    -1,    -1,
      -1,    -1,   106,   107,   108,   109,   110,     8,     9,    10,
      11,    -1,    13,    14,    15,    16,    17,    18,    19,    20,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   133,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,     8,     9,    10,
      11,    42,    13,    14,    15,    16,    17,    18,    19,    20,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    58,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    76,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    58,    -1,    -1,
      -1,    11,    12,    13,    14,    15,    -1,    -1,    -1,    19,
      20,   102,    73,    -1,    24,    76,    -1,    -1,    28,    -1,
      -1,    -1,    32,    33,    34,    -1,    36,    37,    -1,    -1,
      -1,    -1,    -1,    -1,   125,    45,    46,    47,    -1,    49,
      -1,   102,    -1,    53,    -1,    -1,    -1,    57,    -1,    -1,
      60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,    69,
      -1,    71,    72,    -1,   125,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    87,    -1,    89,
      90,    91,    92,    -1,    -1,    -1,    -1,    97,    -1,    99,
     100,   101,    -1,    11,    12,    -1,   106,   107,   108,   109,
     110,    19,    20,    -1,    -1,    -1,    24,    -1,    -1,    -1,
      28,    -1,    -1,    -1,    32,    33,    34,    -1,    36,    37,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,
      -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,
      -1,    -1,    60,    61,    62,    63,    -1,    -1,    -1,    -1,
      -1,    69,    -1,    71,    72,    11,    -1,    -1,    76,    77,
      78,    79,    80,    19,    20,    -1,    -1,    -1,    -1,    87,
      -1,    89,    90,    91,    92,    -1,    -1,    33,    -1,    97,
      -1,    99,   100,   101,    -1,    -1,    -1,    -1,   106,   107,
     108,   109,   110,    -1,    -1,    51,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    61,    62,    63,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    72,    -1,    -1,    -1,
      -1,    77,    -1,    79,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    87,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    12,
      -1,    97,    -1,    99,    -1,    -1,    19,    20,    -1,    -1,
     106,    24,   108,   109,   110,    28,    -1,    -1,    -1,    32,
      33,    34,    -1,    36,    37,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,
      53,    -1,    -1,    -1,    57,    -1,    -1,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    -1,    69,    -1,    71,    72,
      -1,    -1,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      -1,    -1,    -1,    -1,    87,    -1,    89,    90,    91,    92,
      -1,    -1,    -1,    -1,    97,    -1,    99,   100,   101,    -1,
      -1,    -1,    -1,   106,   107,   108,   109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   139,   140,   141,   305,   140,     0,
     141,   142,   125,   144,   145,    11,    14,   126,   146,   147,
     307,    44,   126,   147,   127,    20,    30,    54,    56,    65,
     148,   149,   150,    14,    70,    98,    98,    66,    98,     3,
     150,   128,    31,   143,    55,   151,   152,   165,   166,    27,
     129,   167,   168,   305,   307,    52,    67,   155,   156,   129,
     129,   130,   125,   125,    59,   157,   158,   162,   163,   164,
     305,   307,    33,    51,    61,    62,    63,    72,    77,    79,
      87,    97,    99,   106,   108,   109,   110,   153,   154,   170,
     172,   216,   231,   305,   307,   168,   126,   126,   129,   162,
      59,   130,   125,   125,    20,   154,     3,    11,   121,   122,
     125,   133,   198,   199,   200,   300,   301,   302,   125,   198,
     305,   164,   126,   126,   123,    38,   185,   198,   136,   300,
     301,   300,    12,    19,    20,    24,    28,    32,    34,    36,
      37,    45,    46,    47,    49,    53,    57,    60,    69,    71,
      76,    78,    80,    89,    90,    91,    92,   100,   101,   107,
     171,   173,   174,   202,   207,   208,   209,   210,   226,   227,
     228,   229,   230,   231,   301,   305,    29,    88,   105,   303,
       3,    19,    20,   202,   300,    54,    65,   304,   173,     3,
     120,   145,   159,   160,   125,   198,   300,   132,   132,   125,
      48,    95,    95,   125,    84,   125,    81,   125,    64,    95,
      94,   125,   127,   236,   237,   256,   125,   236,   126,   130,
     131,   235,   237,   238,    17,    18,   125,   202,    14,   125,
     169,    11,   126,     8,     9,    10,    13,    14,    15,    16,
      17,    18,    19,    20,    42,    58,    76,   102,   125,   171,
     201,   209,   217,   218,   220,   222,   223,   227,   230,   262,
     263,   264,   265,   298,   299,   301,   307,   308,   309,   111,
     161,    17,    18,   125,   221,    21,    22,   187,   188,    12,
      19,    20,    21,    22,   211,   212,   213,   305,    12,    19,
      20,   211,   305,   126,   289,   290,   307,    35,   125,    11,
     119,   182,   184,   196,   199,   203,   300,   307,   119,   295,
     296,   297,   298,   307,   210,   291,   292,   307,   237,    40,
     178,   179,   181,   196,   199,   203,   307,    11,    27,    41,
      42,    50,    59,    68,    74,    83,    93,   111,   119,   125,
     127,   201,   218,   227,   239,   240,   241,   242,   243,   244,
     245,   246,   247,   255,   256,   257,   258,   259,   261,   263,
     264,   266,   267,   276,   277,   279,   281,   282,   283,    81,
     178,    81,     3,   198,   174,   305,   307,   237,    76,   125,
     175,   176,   199,   202,   220,   222,   301,   307,   131,   134,
      27,    42,   119,   127,   247,   248,   249,   250,   251,   252,
     253,   254,   136,   198,   132,   132,    19,    20,    76,   217,
     219,   235,   131,   235,   235,   235,   131,   300,   131,   221,
      20,   175,    20,    21,    43,    82,   189,   190,   198,   214,
     215,    20,   189,   198,   214,   215,   126,   130,   132,   132,
     132,   132,   132,   126,   130,   307,   293,   294,   307,   135,
     126,   130,   204,   206,   199,   203,   135,   126,   130,   127,
     126,   130,   127,    81,   126,   130,    43,    82,   287,   288,
     287,   199,   203,   132,   113,    35,   198,    35,   237,   198,
       9,   307,     9,    39,    40,   305,   242,   131,   235,   128,
     135,   130,   116,   117,   232,   114,   115,   233,   113,   118,
     136,   280,   131,   125,   125,    11,   205,   306,   307,   126,
     205,   306,   307,   185,   198,     3,   177,   126,   130,   300,
     131,   305,   307,   113,   217,   130,   249,   126,   130,   232,
     233,   113,   198,     3,    13,   307,   307,   132,   132,     7,
     224,   225,   307,   262,   262,   202,   217,   126,   125,   132,
     238,   198,   287,   238,   287,   132,   287,   287,   104,   238,
     104,   186,   186,   287,   287,   111,   191,   192,   188,   211,
     211,   212,   211,   211,   290,   126,   130,   127,   197,   202,
     222,   298,   307,     4,   184,   207,   235,   197,   297,   222,
     298,   292,   222,   298,   203,     4,   181,   201,   217,   263,
     287,   287,   211,   246,   125,    50,   217,   237,   268,   125,
     269,   270,   271,   126,   132,   128,   262,   197,   119,   244,
     245,   246,   136,   118,    73,   260,   261,   262,   137,   284,
     285,   284,   136,   300,   301,    11,   205,   300,   301,   205,
     169,   224,   176,   202,   217,   253,   249,   128,   119,   251,
     252,   253,   262,   125,   125,     7,   175,    20,   211,   287,
      21,    22,   287,   186,   287,   287,    96,   294,    14,   222,
     131,    14,   180,   128,   128,   128,   128,   180,   131,   131,
     278,    35,   119,   272,   273,   308,   309,   305,   128,   130,
     136,   132,   286,   307,   126,   130,   126,   205,   206,   206,
     300,   206,   300,   130,   175,   175,   126,   132,   287,   125,
     128,   128,   217,   131,   183,   184,   179,   262,   262,   224,
     217,   130,   126,   130,   234,   237,   126,   242,   286,   132,
     285,   205,   205,   249,   126,   126,   211,   193,     5,   130,
       5,   272,   273,    25,    82,    86,   274,   275,   307,     6,
      23,   133,   194,   195,   213,   184,   126,   194,   126,   195,
     134
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   138,   139,   139,   140,   140,   142,   143,   141,   144,
     144,   145,   145,   146,   146,   147,   147,   147,   148,   148,
     149,   149,   150,   150,   150,   150,   150,   151,   151,   152,
     153,   153,   154,   154,   154,   154,   154,   154,   155,   155,
     156,   156,   157,   157,   158,   158,   159,   159,   159,   159,
     160,   161,   161,   162,   163,   163,   164,   164,   164,   164,
     165,   165,   166,   166,   166,   167,   167,   168,   168,   168,
     168,   169,   170,   170,   171,   171,   171,   171,   172,   172,
     172,   172,   173,   173,   174,   174,   174,   174,   174,   175,
     175,   176,   176,   176,   176,   176,   176,   177,   176,   178,
     178,   179,   179,   179,   180,   180,   181,   181,   181,   181,
     181,   181,   182,   182,   182,   183,   183,   184,   184,   184,
     184,   184,   185,   186,   186,   187,   187,   188,   188,   188,
     188,   188,   188,   188,   188,   188,   188,   188,   188,   188,
     188,   189,   189,   190,   190,   190,   191,   191,   193,   192,
     194,   194,   195,   195,   195,   195,   196,   196,   197,   197,
     197,   198,   198,   199,   199,   200,   201,   202,   203,   204,
     205,   205,   206,   207,   207,   208,   208,   209,   209,   209,
     209,   209,   209,   209,   209,   209,   209,   209,   209,   209,
     209,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   211,   211,   212,   213,   213,   214,
     214,   214,   215,   215,   216,   216,   217,   217,   218,   218,
     218,   219,   218,   220,   220,   220,   220,   220,   220,   220,
     221,   221,   221,   222,   222,   222,   222,   222,   222,   222,
     222,   223,   223,   223,   224,   224,   225,   225,   226,   226,
     227,   227,   227,   227,   227,   227,   227,   227,   227,   227,
     227,   227,   227,   227,   227,   227,   227,   228,   228,   228,
     229,   229,   230,   230,   230,   230,   230,   231,   231,   231,
     231,   231,   231,   231,   231,   231,   231,   231,   231,   231,
     231,   232,   232,   233,   233,   234,   234,   235,   235,   236,
     236,   236,   237,   237,   238,   238,   239,   239,   240,   241,
     241,   241,   241,   242,   242,   243,   243,   244,   244,   245,
     245,   246,   246,   247,   247,   247,   247,   247,   247,   247,
     247,   247,   247,   247,   248,   248,   248,   248,   248,   249,
     249,   250,   250,   251,   251,   252,   252,   253,   253,   254,
     254,   255,   256,   257,   257,   258,   259,   259,   260,   260,
     261,   262,   262,   262,   263,   263,   263,   264,   264,   264,
     265,   265,   266,   266,   266,   266,   267,   267,   268,   269,
     269,   270,   271,   272,   272,   273,   274,   274,   275,   275,
     275,   276,   276,   276,   278,   277,   279,   279,   279,   280,
     280,   280,   280,   281,   281,   282,   282,   283,   283,   284,
     284,   285,   285,   286,   286,   287,   287,   288,   288,   288,
     288,   289,   289,   290,   291,   291,   292,   292,   293,   293,
     294,   294,   295,   296,   296,   297,   297,   297,   297,   297,
     297,   298,   298,   299,   300,   300,   300,   300,   301,   302,
     303,   303,   303,   303,   304,   304,   304,   305,   305,   306,
     306,   307,   308,   309
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     0,    10,     0,
       1,     3,     2,     1,     2,     1,     4,     1,     0,     1,
       1,     2,     2,     2,     2,     2,     2,     0,     1,     3,
       1,     2,     1,     1,     1,     3,     2,     1,     0,     1,
       3,     2,     0,     1,     1,     2,     0,     1,     1,     2,
       1,     0,     2,     5,     1,     3,     1,     3,     1,     3,
       0,     1,     3,     3,     2,     1,     3,     1,     3,     1,
       3,     3,     4,     7,     1,     4,     2,     2,     3,     3,
       6,     6,     1,     3,     1,     3,     3,     4,     4,     1,
       3,     1,     1,     3,     1,     1,     3,     0,     3,     0,
       1,     1,     3,     6,     0,     2,     3,     3,     2,     2,
       3,     1,     1,     3,     6,     1,     3,     2,     2,     1,
       1,     1,     5,     0,     1,     1,     3,     1,     2,     3,
       4,     4,     5,     4,     3,     3,     3,     3,     4,     3,
       3,     1,     2,     3,     5,     4,     0,     1,     0,     6,
       1,     2,     1,     1,     1,     3,     1,     3,     1,     1,
       3,     1,     1,     3,     5,     2,     2,     2,     3,     0,
       3,     3,     2,     1,     1,     1,     1,     4,     4,     4,
       4,     5,     7,     6,     4,     5,     7,     6,     1,     4,
       3,     1,     1,     3,     3,     3,     5,     5,     3,     5,
       5,     1,     3,     3,     1,     3,     1,     1,     1,     1,
       3,     3,     1,     3,     4,     7,     1,     2,     1,     1,
       3,     0,     3,     1,     1,     1,     1,     1,     1,     1,
       3,     1,     1,     1,     1,     3,     2,     3,     3,     6,
       6,     1,     1,     1,     1,     2,     1,     1,     1,     1,
       1,     1,     2,     2,     1,     1,     2,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       1,     1,     4,     4,     5,     4,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     0,     1,     0,     1,     0,
       1,     1,     3,     5,     1,     2,     1,     1,     1,     1,
       1,     3,     5,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     1,     1,     1,     3,     3,     3,
       1,     1,     1,     2,     1,     1,     3,     5,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       2,     2,     2,     2,     2,     3,     1,     1,     1,     1,
       1,     1,     3,     3,     2,     1,     1,     2,     2,     3,
       1,     1,     2,     1,     2,     1,     3,     3,     1,     1,
       1,     3,     5,     1,     3,     3,     0,     1,     1,     1,
       1,     1,     1,     1,     0,     5,     2,     3,     5,     1,
       2,     2,     3,     1,     1,     3,     5,     4,     4,     1,
       3,     2,     3,     1,     3,     0,     1,     1,     2,     4,
       4,     1,     3,     1,     1,     3,     4,     4,     1,     3,
       4,     4,     1,     1,     3,     1,     4,     4,     1,     1,
       3,     1,     1,     1,     0,     2,     2,     2,     2,     4,
       0,     1,     1,     1,     0,     1,     1,     1,     1,     0,
       1,     1,     1,     1
};


enum { YYENOMEM = -2 };

#define yyerrok         (yyerrstatus = 0)
#define yyclearin       (yychar = YYEMPTY)

#define YYACCEPT        goto yyacceptlab
#define YYABORT         goto yyabortlab
#define YYERROR         goto yyerrorlab
#define YYNOMEM         goto yyexhaustedlab


#define YYRECOVERING()  (!!yyerrstatus)

#define YYBACKUP(Token, Value)                                    \
  do                                                              \
    if (yychar == YYEMPTY)                                        \
      {                                                           \
        yychar = (Token);                                         \
        yylval = (Value);                                         \
        YYPOPSTACK (yylen);                                       \
        yystate = *yyssp;                                         \
        goto yybackup;                                            \
      }                                                           \
    else                                                          \
      {                                                           \
        yyerror (param, YY_("syntax error: cannot back up")); \
        YYERROR;                                                  \
      }                                                           \
  while (0)

/* Backward compatibility with an undocumented macro.
   Use YYerror or YYUNDEF. */
#define YYERRCODE YYUNDEF


/* Enable debugging if requested.  */
#if YYDEBUG

# ifndef YYFPRINTF
#  include <stdio.h> /* INFRINGES ON USER NAME SPACE */
#  define YYFPRINTF fprintf
# endif

# define YYDPRINTF(Args)                        \
do {                                            \
  if (yydebug)                                  \
    YYFPRINTF Args;                             \
} while (0)




# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)                    \
do {                                                                      \
  if (yydebug)                                                            \
    {                                                                     \
      YYFPRINTF (stderr, "%s ", Title);                                   \
      yy_symbol_print (stderr,                                            \
                  Kind, Value, param); \
      YYFPRINTF (stderr, "\n");                                           \
    }                                                                     \
} while (0)


/*-----------------------------------.
| Print this symbol's value on YYO.  |
`-----------------------------------*/

static void
yy_symbol_value_print (FILE *yyo,
                       yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void **param)
{
  FILE *yyoutput = yyo;
  YY_USE (yyoutput);
  YY_USE (param);
  if (!yyvaluep)
    return;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  YY_USE (yykind);
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/*---------------------------.
| Print this symbol on YYO.  |
`---------------------------*/

static void
yy_symbol_print (FILE *yyo,
                 yysymbol_kind_t yykind, YYSTYPE const * const yyvaluep, void **param)
{
  YYFPRINTF (yyo, "%s %s (",
             yykind < YYNTOKENS ? "token" : "nterm", yysymbol_name (yykind));

  yy_symbol_value_print (yyo, yykind, yyvaluep, param);
  YYFPRINTF (yyo, ")");
}

/*------------------------------------------------------------------.
| yy_stack_print -- Print the state stack from its BOTTOM up to its |
| TOP (included).                                                   |
`------------------------------------------------------------------*/

static void
yy_stack_print (yy_state_t *yybottom, yy_state_t *yytop)
{
  YYFPRINTF (stderr, "Stack now");
  for (; yybottom <= yytop; yybottom++)
    {
      int yybot = *yybottom;
      YYFPRINTF (stderr, " %d", yybot);
    }
  YYFPRINTF (stderr, "\n");
}

# define YY_STACK_PRINT(Bottom, Top)                            \
do {                                                            \
  if (yydebug)                                                  \
    yy_stack_print ((Bottom), (Top));                           \
} while (0)


/*------------------------------------------------.
| Report that the YYRULE is going to be reduced.  |
`------------------------------------------------*/

static void
yy_reduce_print (yy_state_t *yyssp, YYSTYPE *yyvsp,
                 int yyrule, void **param)
{
  int yylno = yyrline[yyrule];
  int yynrhs = yyr2[yyrule];
  int yyi;
  YYFPRINTF (stderr, "Reducing stack by rule %d (line %d):\n",
             yyrule - 1, yylno);
  /* The symbols being reduced.  */
  for (yyi = 0; yyi < yynrhs; yyi++)
    {
      YYFPRINTF (stderr, "   $%d = ", yyi + 1);
      yy_symbol_print (stderr,
                       YY_ACCESSING_SYMBOL (+yyssp[yyi + 1 - yynrhs]),
                       &yyvsp[(yyi + 1) - (yynrhs)], param);
      YYFPRINTF (stderr, "\n");
    }
}

# define YY_REDUCE_PRINT(Rule)          \
do {                                    \
  if (yydebug)                          \
    yy_reduce_print (yyssp, yyvsp, Rule, param); \
} while (0)

/* Nonzero means print parse trace.  It is left uninitialized so that
   multiple parsers can coexist.  */
int yydebug;
#else /* !YYDEBUG */
# define YYDPRINTF(Args) ((void) 0)
# define YY_SYMBOL_PRINT(Title, Kind, Value, Location)
# define YY_STACK_PRINT(Bottom, Top)
# define YY_REDUCE_PRINT(Rule)
#endif /* !YYDEBUG */


/* YYINITDEPTH -- initial size of the parser's stacks.  */
#ifndef YYINITDEPTH
# define YYINITDEPTH 200
#endif

/* YYMAXDEPTH -- maximum size the stacks can grow to (effective only
   if the built-in stack extension method is used).

   Do not make this value too large; the results are undefined if
   YYSTACK_ALLOC_MAXIMUM < YYSTACK_BYTES (YYMAXDEPTH)
   evaluated with infinite-precision integer arithmetic.  */

#ifndef YYMAXDEPTH
# define YYMAXDEPTH 10000
#endif






/*-----------------------------------------------.
| Release the memory associated to this symbol.  |
`-----------------------------------------------*/

static void
yydestruct (const char *yymsg,
            yysymbol_kind_t yykind, YYSTYPE *yyvaluep, void **param)
{
  YY_USE (yyvaluep);
  YY_USE (param);
  if (!yymsg)
    yymsg = "Deleting";
  YY_SYMBOL_PRINT (yymsg, yykind, yyvaluep, yylocationp);

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  switch (yykind)
    {
    case YYSYMBOL_TOK_jer_instruction: /* TOK_jer_instruction  */
#line 348 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2208 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 351 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2214 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 349 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2220 "asn1p_y.c"
        break;

      default:
        break;
    }
  YY_IGNORE_MAYBE_UNINITIALIZED_END
}


/* Lookahead token kind.  */
int yychar;

/* The semantic value of the lookahead symbol.  */
YYSTYPE yylval;
/* Number of syntax errors so far.  */
int yynerrs;




/*----------.
| yyparse.  |
`----------*/

int
yyparse (void **param)
{
    yy_state_fast_t yystate = 0;
    /* Number of tokens to shift before error messages enabled.  */
    int yyerrstatus = 0;

    /* Refer to the stacks through separate pointers, to allow yyoverflow
       to reallocate them elsewhere.  */

    /* Their size.  */
    YYPTRDIFF_T yystacksize = YYINITDEPTH;

    /* The state stack: array, bottom, top.  */
    yy_state_t yyssa[YYINITDEPTH];
    yy_state_t *yyss = yyssa;
    yy_state_t *yyssp = yyss;

    /* The semantic value stack: array, bottom, top.  */
    YYSTYPE yyvsa[YYINITDEPTH];
    YYSTYPE *yyvs = yyvsa;
    YYSTYPE *yyvsp = yyvs;

  int yyn;
  /* The return value of yyparse.  */
  int yyresult;
  /* Lookahead symbol kind.  */
  yysymbol_kind_t yytoken = YYSYMBOL_YYEMPTY;
  /* The variables used to return semantic value and location from the
     action routines.  */
  YYSTYPE yyval;



#define YYPOPSTACK(N)   (yyvsp -= (N), yyssp -= (N))

  /* The number of symbols on the RHS of the reduced rule.
     Keep to zero when no symbol should be popped.  */
  int yylen = 0;

  YYDPRINTF ((stderr, "Starting parse\n"));

  yychar = YYEMPTY; /* Cause a token to be read.  */

  goto yysetstate;


/*------------------------------------------------------------.
| yynewstate -- push a new state, which is found in yystate.  |
`------------------------------------------------------------*/
yynewstate:
  /* In all cases, when you get here, the value and location stacks
     have just been pushed.  So pushing a state here evens the stacks.  */
  yyssp++;


/*--------------------------------------------------------------------.
| yysetstate -- set current state (the top of the stack) to yystate.  |
`--------------------------------------------------------------------*/
yysetstate:
  YYDPRINTF ((stderr, "Entering state %d\n", yystate));
  YY_ASSERT (0 <= yystate && yystate < YYNSTATES);
  YY_IGNORE_USELESS_CAST_BEGIN
  *yyssp = YY_CAST (yy_state_t, yystate);
  YY_IGNORE_USELESS_CAST_END
  YY_STACK_PRINT (yyss, yyssp);

  if (yyss + yystacksize - 1 <= yyssp)
#if !defined yyoverflow && !defined YYSTACK_RELOCATE
    YYNOMEM;
#else
    {
      /* Get the current used size of the three stacks, in elements.  */
      YYPTRDIFF_T yysize = yyssp - yyss + 1;

# if defined yyoverflow
      {
        /* Give user a chance to reallocate the stack.  Use copies of
           these so that the &'s don't force the real ones into
           memory.  */
        yy_state_t *yyss1 = yyss;
        YYSTYPE *yyvs1 = yyvs;

        /* Each stack pointer address is followed by the size of the
           data in use in that stack, in bytes.  This used to be a
           conditional around just the two extra args, but that might
           be undefined if yyoverflow is a macro.  */
        yyoverflow (YY_("memory exhausted"),
                    &yyss1, yysize * YYSIZEOF (*yyssp),
                    &yyvs1, yysize * YYSIZEOF (*yyvsp),
                    &yystacksize);
        yyss = yyss1;
        yyvs = yyvs1;
      }
# else /* defined YYSTACK_RELOCATE */
      /* Extend the stack our own way.  */
      if (YYMAXDEPTH <= yystacksize)
        YYNOMEM;
      yystacksize *= 2;
      if (YYMAXDEPTH < yystacksize)
        yystacksize = YYMAXDEPTH;

      {
        yy_state_t *yyss1 = yyss;
        union yyalloc *yyptr =
          YY_CAST (union yyalloc *,
                   YYSTACK_ALLOC (YY_CAST (YYSIZE_T, YYSTACK_BYTES (yystacksize))));
        if (! yyptr)
          YYNOMEM;
        YYSTACK_RELOCATE (yyss_alloc, yyss);
        YYSTACK_RELOCATE (yyvs_alloc, yyvs);
#  undef YYSTACK_RELOCATE
        if (yyss1 != yyssa)
          YYSTACK_FREE (yyss1);
      }
# endif

      yyssp = yyss + yysize - 1;
      yyvsp = yyvs + yysize - 1;

      YY_IGNORE_USELESS_CAST_BEGIN
      YYDPRINTF ((stderr, "Stack size increased to %ld\n",
                  YY_CAST (long, yystacksize)));
      YY_IGNORE_USELESS_CAST_END

      if (yyss + yystacksize - 1 <= yyssp)
        YYABORT;
    }
#endif /* !defined yyoverflow && !defined YYSTACK_RELOCATE */


  if (yystate == YYFINAL)
    YYACCEPT;

  goto yybackup;


/*-----------.
| yybackup.  |
`-----------*/
yybackup:
  /* Do appropriate processing given the current state.  Read a
     lookahead token if we need one and don't already have one.  */

  /* First try to decide what to do without reference to lookahead token.  */
  yyn = yypact[yystate];
  if (yypact_value_is_default (yyn))
    goto yydefault;

  /* Not known => get a lookahead token if don't already have one.  */

  /* YYCHAR is either empty, or end-of-input, or a valid lookahead.  */
  if (yychar == YYEMPTY)
    {
      YYDPRINTF ((stderr, "Reading a token\n"));
      yychar = yylex ();
    }

  if (yychar <= YYEOF)
    {
      yychar = YYEOF;
      yytoken = YYSYMBOL_YYEOF;
      YYDPRINTF ((stderr, "Now at end of input.\n"));
    }
  else if (yychar == YYerror)
    {
      /* The scanner already issued an error message, process directly
         to error recovery.  But do not keep the error token as
         lookahead, it is too special and may lead us to an endless
         loop in error recovery. */
      yychar = YYUNDEF;
      yytoken = YYSYMBOL_YYerror;
      goto yyerrlab1;
    }
  else
    {
      yytoken = YYTRANSLATE (yychar);
      YY_SYMBOL_PRINT ("Next token is", yytoken, &yylval, &yylloc);
    }

  /* If the proper action on seeing token YYTOKEN is to reduce or to
     detect an error, take that action.  */
  yyn += yytoken;
  if (yyn < 0 || YYLAST < yyn || yycheck[yyn] != yytoken)
    goto yydefault;
  yyn = yytable[yyn];
  if (yyn <= 0)
    {
      if (yytable_value_is_error (yyn))
        goto yyerrlab;
      yyn = -yyn;
      goto yyreduce;
    }

  /* Count tokens shifted since error; after three, turn off error
     status.  */
  if (yyerrstatus)
    yyerrstatus--;

  /* Shift the lookahead token.  */
  YY_SYMBOL_PRINT ("Shifting", yytoken, &yylval, &yylloc);
  yystate = yyn;
  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END

  /* Discard the shifted token.  */
  yychar = YYEMPTY;
  goto yynewstate;


/*-----------------------------------------------------------.
| yydefault -- do the default action for the current state.  |
`-----------------------------------------------------------*/
yydefault:
  yyn = yydefact[yystate];
  if (yyn == 0)
    goto yyerrlab;
  goto yyreduce;


/*-----------------------------.
| yyreduce -- do a reduction.  |
`-----------------------------*/
yyreduce:
  /* yyn is the number of a rule to reduce with.  */
  yylen = yyr2[yyn];

  /* If YYLEN is nonzero, implement the default value of the action:
     '$$ = $1'.

     Otherwise, the following line sets YYVAL to garbage.
     This behavior is undocumented and Bison
     users should not rely upon it.  Assigning to YYVAL
     unconditionally makes the parser a bit smaller, and it avoids a
     GCC warning that YYVAL may be used uninitialized.  */
  yyval = yyvsp[1-yylen];


  YY_REDUCE_PRINT (yyn);
  switch (yyn)
    {
  case 2: /* ParsedGrammar: "UTF-8 byte order mark" ModuleList  */
#line 519 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2492 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 522 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2500 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 528 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2510 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 533 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2519 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 550 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2525 "asn1p_y.c"
    break;

  case 7: /* $@2: %empty  */
#line 555 "asn1p_y.y"
                        { currentModule->module_flags = (yyvsp[-2].a_module_flags) | asn1p_buffer_tags; }
#line 2531 "asn1p_y.c"
    break;

  case 8: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN $@2 optModuleBody TOK_END  */
#line 557 "asn1p_y.y"
                        {

		(yyval.a_module) = currentModule;

		if((yyvsp[-1].a_module)) {
			asn1p_module_t tmp = *((yyval.a_module));
			*((yyval.a_module)) = *((yyvsp[-1].a_module));
            (yyval.a_module)->has_jer_prefix = tmp.has_jer_prefix;
			*((yyvsp[-1].a_module)) = tmp;
			asn1p_module_free((yyvsp[-1].a_module));
		} else {
			/* There's a chance that a module is just plain empty */
		}

		(yyval.a_module)->ModuleName = (yyvsp[-9].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-7].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-5].a_module_flags);
	}
#line 2554 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: %empty  */
#line 582 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2560 "asn1p_y.c"
    break;

  case 10: /* optObjectIdentifier: ObjectIdentifier  */
#line 583 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2566 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 587 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2574 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifier: '{' '}'  */
#line 590 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2582 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 596 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2593 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 602 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2604 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier  */
#line 611 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2613 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 615 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2622 "asn1p_y.c"
    break;

  case 17: /* ObjectIdentifierElement: "number"  */
#line 619 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2631 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: %empty  */
#line 629 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2637 "asn1p_y.c"
    break;

  case 19: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 630 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2645 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 639 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2653 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 642 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2661 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 651 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2669 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 654 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2677 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 657 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2685 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 660 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2693 "asn1p_y.c"
    break;

  case 26: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 664 "asn1p_y.y"
                                                {
		/* X.680Amd1 specifies TAG and XER */
		if(strcmp((yyvsp[-1].tv_str), "TAG") == 0) {
		 	(yyval.a_module_flags) = MSF_TAG_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "XER") == 0) {
		 	(yyval.a_module_flags) = MSF_XER_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "JER") == 0) {
		 	(yyval.a_module_flags) = MSF_JER_INSTRUCTIONS;
		} else {
			fprintf(stderr,
				"WARNING: %s INSTRUCTIONS at %s:%d: "
				"Unrecognized encoding reference\n",
				(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		 	(yyval.a_module_flags) = MSF_unk_INSTRUCTIONS;
		}
		free((yyvsp[-1].tv_str));
	}
#line 2715 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: %empty  */
#line 687 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2721 "asn1p_y.c"
    break;

  case 28: /* optModuleBody: ModuleBody  */
#line 688 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2729 "asn1p_y.c"
    break;

  case 29: /* ModuleBody: optExports optImports AssignmentList  */
#line 697 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2744 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: Assignment  */
#line 710 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2752 "asn1p_y.c"
    break;

  case 31: /* AssignmentList: AssignmentList Assignment  */
#line 713 "asn1p_y.y"
                                    {
		if((yyvsp[-1].a_module)) {
			(yyval.a_module) = (yyvsp[-1].a_module);
		} else {
			(yyval.a_module) = (yyvsp[0].a_module);
			break;
		}
        asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2767 "asn1p_y.c"
    break;

  case 32: /* Assignment: DataTypeReference  */
#line 730 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2780 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueAssignment  */
#line 738 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2793 "asn1p_y.c"
    break;

  case 34: /* Assignment: ValueSetTypeAssignment  */
#line 753 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2806 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 761 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2817 "asn1p_y.c"
    break;

  case 36: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 767 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2830 "asn1p_y.c"
    break;

  case 37: /* Assignment: BasicString  */
#line 779 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2840 "asn1p_y.c"
    break;

  case 38: /* optImports: %empty  */
#line 792 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2846 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 796 "asn1p_y.y"
                                            {
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2854 "asn1p_y.c"
    break;

  case 41: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 802 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2862 "asn1p_y.c"
    break;

  case 42: /* optImportsBundleSet: %empty  */
#line 808 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2868 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundle  */
#line 812 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2878 "asn1p_y.c"
    break;

  case 45: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 817 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2887 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: %empty  */
#line 824 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2893 "asn1p_y.c"
    break;

  case 47: /* AssignedIdentifier: ObjectIdentifier  */
#line 825 "asn1p_y.y"
                           {
		asn1p_oid_t *oid = (yyvsp[0].a_oid);
		/* the other members too: the value on the stack has only $1 */
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			(yyval.a_aid).oid = oid;
	}
#line 2907 "asn1p_y.c"
    break;

  case 48: /* AssignedIdentifier: ModuleValueReference  */
#line 838 "asn1p_y.y"
                               {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[0].a_value);
	}
#line 2916 "asn1p_y.c"
    break;

  case 49: /* AssignedIdentifier: ModuleValueReference ValueActuals  */
#line 843 "asn1p_y.y"
                                            {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[-1].a_value);
		(yyval.a_aid).value->pspecs = (yyvsp[0].a_expr);
	}
#line 2926 "asn1p_y.c"
    break;

  case 50: /* ModuleValueReference: TOK_modulevaluereference  */
#line 851 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		char *name = strchr((yyvsp[0].tv_str), '.');
		checkmem(ref);
		if(name) *name++ = '\0';
		if(name) checkmem(!asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_UNKNOWN));
		checkmem(!asn1p_ref_add_component(ref, name ? name : (yyvsp[0].tv_str),
			RLT_lowercase));
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 2943 "asn1p_y.c"
    break;

  case 51: /* SelectionOption: %empty  */
#line 867 "asn1p_y.y"
        { (yyval.a_int) = XPS_NONE; }
#line 2949 "asn1p_y.c"
    break;

  case 52: /* SelectionOption: TOK_WITH TOK_capitalreference  */
#line 868 "asn1p_y.y"
                                        {
		if(!strcmp((yyvsp[0].tv_str), "SUCCESSORS")) (yyval.a_int) = XPS_SUCCESSORS;
		else if(!strcmp((yyvsp[0].tv_str), "DESCENDANTS")) (yyval.a_int) = XPS_DESCENDANTS;
		else {
			free((yyvsp[0].tv_str));
			return asn1p_report("SUCCESSORS or DESCENDANTS "
					"expected after WITH (X.680 13.1)");
		}
		free((yyvsp[0].tv_str));
	}
#line 2964 "asn1p_y.c"
    break;

  case 53: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption  */
#line 881 "asn1p_y.y"
                                                                            {
		(yyval.a_xports) = (yyvsp[-4].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-2].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[-1].a_aid);
		(yyval.a_xports)->selection = (yyvsp[0].a_int);
		checkmem((yyval.a_xports));
		if((yyval.a_xports)->selection != XPS_NONE
		   && !(yyval.a_xports)->identifier.oid && !(yyval.a_xports)->identifier.value)
			return asn1p_report("WITH SUCCESSORS and WITH "
					"DESCENDANTS need the object identifier "
					"of the module (X.680 13.16 f)");
	}
#line 2981 "asn1p_y.c"
    break;

  case 54: /* ImportsList: ImportsElement  */
#line 896 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2991 "asn1p_y.c"
    break;

  case 55: /* ImportsList: ImportsList ',' ImportsElement  */
#line 901 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3000 "asn1p_y.c"
    break;

  case 56: /* ImportsElement: TypeRefName  */
#line 908 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3011 "asn1p_y.c"
    break;

  case 57: /* ImportsElement: TypeRefName '{' '}'  */
#line 914 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3022 "asn1p_y.c"
    break;

  case 58: /* ImportsElement: Identifier  */
#line 920 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3033 "asn1p_y.c"
    break;

  case 59: /* ImportsElement: Identifier '{' '}'  */
#line 926 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3044 "asn1p_y.c"
    break;

  case 60: /* optExports: %empty  */
#line 936 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 3050 "asn1p_y.c"
    break;

  case 61: /* optExports: ExportsDefinition  */
#line 937 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 3064 "asn1p_y.c"
    break;

  case 62: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 949 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 3072 "asn1p_y.c"
    break;

  case 63: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 952 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 3080 "asn1p_y.c"
    break;

  case 64: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 955 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 3090 "asn1p_y.c"
    break;

  case 65: /* ExportsBody: ExportsElement  */
#line 963 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3100 "asn1p_y.c"
    break;

  case 66: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 968 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3109 "asn1p_y.c"
    break;

  case 67: /* ExportsElement: TypeRefName  */
#line 975 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3120 "asn1p_y.c"
    break;

  case 68: /* ExportsElement: TypeRefName '{' '}'  */
#line 981 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3131 "asn1p_y.c"
    break;

  case 69: /* ExportsElement: Identifier  */
#line 987 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3142 "asn1p_y.c"
    break;

  case 70: /* ExportsElement: Identifier '{' '}'  */
#line 993 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3153 "asn1p_y.c"
    break;

  case 71: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 1002 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 3159 "asn1p_y.c"
    break;

  case 72: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 1005 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		/* X.680 16.8: kept for a value set used as a type */
		(yyval.a_expr)->type_constraints = (yyval.a_expr)->constraints;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 3174 "asn1p_y.c"
    break;

  case 73: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 1015 "asn1p_y.y"
                                                                           {
		/* X.680 16.8: the value set is a subtype constraint on Type. */
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->_mark |= TM_VALUESET_TEMPLATE;
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
		if((yyval.a_expr)->constraints) {
			asn1p_constraint_t *prior = (yyval.a_expr)->constraints;
			CONSTRAINT_INSERT((yyval.a_expr)->constraints, ACT_CA_SET, prior, (yyvsp[0].a_constr));
		} else {
			(yyval.a_expr)->constraints = asn1p_constraint_new(yylineno, currentModule);
			checkmem((yyval.a_expr)->constraints);
			(yyval.a_expr)->constraints->type = ACT_CA_SET;
			checkmem(asn1p_constraint_insert((yyval.a_expr)->constraints, (yyvsp[0].a_constr)) == 0);
		}
	}
#line 3196 "asn1p_y.c"
    break;

  case 74: /* DefinedType: ComplexTypeReference  */
#line 1045 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3208 "asn1p_y.c"
    break;

  case 75: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 1055 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3221 "asn1p_y.c"
    break;

  case 76: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 1063 "asn1p_y.y"
                                         {
		asn1p_expr_t *list = NEW_EXPR();
		asn1p_expr_t *p1 = NEW_EXPR();
		asn1p_expr_t *p2 = NEW_EXPR();
		checkmem(list);
		checkmem(p1);
		checkmem(p2);
		p1->Identifier = strdup("?");
		p1->expr_type = A1TC_REFERENCE;
		p1->meta_type = AMT_VALUE;
		p1->value = asn1p_value_fromint(((yyvsp[0].a_int) >> 4) & 0x7);
		checkmem(p1->value);
		p2->Identifier = strdup("?");
		p2->expr_type = A1TC_REFERENCE;
		p2->meta_type = AMT_VALUE;
		p2->value = asn1p_value_fromint((yyvsp[0].a_int) & 0xf);
		checkmem(p2->value);
		asn1p_expr_add(list, p1);
		asn1p_expr_add(list, p2);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->rhs_pspecs = list;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3252 "asn1p_y.c"
    break;

  case 77: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1089 "asn1p_y.y"
                                             {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(((yyvsp[0].a_int) >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->rhs_pspecs = list;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3278 "asn1p_y.c"
    break;

  case 78: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1122 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3290 "asn1p_y.c"
    break;

  case 79: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1129 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3302 "asn1p_y.c"
    break;

  case 80: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1146 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3313 "asn1p_y.c"
    break;

  case 81: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1153 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3324 "asn1p_y.c"
    break;

  case 82: /* ParameterArgumentList: ParameterArgumentName  */
#line 1162 "asn1p_y.y"
                              {
		int ret;
		(yyval.a_plist) = asn1p_paramlist_new(yylineno);
		checkmem((yyval.a_plist));
		ret = asn1p_paramlist_add_param_expr((yyval.a_plist),
			(yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).governor_expr, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		asn1p_expr_free((yyvsp[0].a_parg).governor_expr);
		free((yyvsp[0].a_parg).argument);
	}
#line 3340 "asn1p_y.c"
    break;

  case 83: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1173 "asn1p_y.y"
                                                          {
		int ret;
		(yyval.a_plist) = (yyvsp[-2].a_plist);
		ret = asn1p_paramlist_add_param_expr((yyval.a_plist),
			(yyvsp[0].a_parg).governor, (yyvsp[0].a_parg).governor_expr, (yyvsp[0].a_parg).argument);
		checkmem(ret == 0);
		asn1p_ref_free((yyvsp[0].a_parg).governor);
		asn1p_expr_free((yyvsp[0].a_parg).governor_expr);
		free((yyvsp[0].a_parg).argument);
	}
#line 3355 "asn1p_y.c"
    break;

  case 84: /* ParameterArgumentName: TypeRefName  */
#line 1186 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3365 "asn1p_y.c"
    break;

  case 85: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1191 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3375 "asn1p_y.c"
    break;

  case 86: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1196 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3385 "asn1p_y.c"
    break;

  case 87: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1201 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3396 "asn1p_y.c"
    break;

  case 88: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1207 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3407 "asn1p_y.c"
    break;

  case 89: /* ActualParameterList: ActualParameter  */
#line 1216 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3417 "asn1p_y.c"
    break;

  case 90: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1221 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3426 "asn1p_y.c"
    break;

  case 93: /* ActualParameter: Tag optTag UntaggedType  */
#line 1230 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3438 "asn1p_y.c"
    break;

  case 94: /* ActualParameter: SimpleValue  */
#line 1237 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3451 "asn1p_y.c"
    break;

  case 95: /* ActualParameter: DefinedValue  */
#line 1245 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3464 "asn1p_y.c"
    break;

  case 96: /* ActualParameter: Identifier ':' Value  */
#line 1253 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		asn1p_value_t *cv = asn1p_value_fromint(0);
		checkmem(cv);
		cv->type = ATV_CHOICE_IDENTIFIER;
		cv->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		cv->value.choice_identifier.value = (yyvsp[0].a_value);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = cv;
	}
#line 3483 "asn1p_y.c"
    break;

  case 97: /* $@3: %empty  */
#line 1267 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3489 "asn1p_y.c"
    break;

  case 98: /* ActualParameter: '{' $@3 Opaque  */
#line 1267 "asn1p_y.y"
                                                               {
		/* Value (constructed) or ValueSet / ObjectSet: resolved by governor */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_expr)->value);
		(yyval.a_expr)->value->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_expr)->value) == 0);
	}
#line 3506 "asn1p_y.c"
    break;

  case 99: /* optComponentTypeLists: %empty  */
#line 1296 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3512 "asn1p_y.c"
    break;

  case 100: /* optComponentTypeLists: ComponentTypeLists  */
#line 1297 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3518 "asn1p_y.c"
    break;

  case 101: /* ComponentTypeLists: ComponentType  */
#line 1300 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3528 "asn1p_y.c"
    break;

  case 102: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1305 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3540 "asn1p_y.c"
    break;

  case 103: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1312 "asn1p_y.y"
                                                                                                        {
		(yyval.a_expr) = (yyvsp[-5].a_expr);
		if(check_version_number((yyval.a_expr), (yyvsp[-2].a_int)))
			YYABORT;
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		(yyvsp[-1].a_expr)->ext_version = (yyvsp[-2].a_int) < 0 ? -1 : (yyvsp[-2].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3555 "asn1p_y.c"
    break;

  case 104: /* optVersionNumber: %empty  */
#line 1326 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3561 "asn1p_y.c"
    break;

  case 105: /* optVersionNumber: "number" ':'  */
#line 1327 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3567 "asn1p_y.c"
    break;

  case 106: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1331 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3580 "asn1p_y.c"
    break;

  case 107: /* ComponentType: Identifier SelectionType optMarker  */
#line 1339 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3593 "asn1p_y.c"
    break;

  case 108: /* ComponentType: SelectionType optMarker  */
#line 1347 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_name_selection((yyval.a_expr));
	}
#line 3604 "asn1p_y.c"
    break;

  case 109: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1353 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3615 "asn1p_y.c"
    break;

  case 110: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1359 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3628 "asn1p_y.c"
    break;

  case 111: /* ComponentType: ExtensionAndException  */
#line 1367 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3636 "asn1p_y.c"
    break;

  case 112: /* AlternativeTypeLists: AlternativeType  */
#line 1373 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3646 "asn1p_y.c"
    break;

  case 113: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1378 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3658 "asn1p_y.c"
    break;

  case 114: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1389 "asn1p_y.y"
                                                                                                             {
		asn1p_expr_t *m;
		int group = 1;
		(yyval.a_expr) = (yyvsp[-5].a_expr);
		if((yyval.a_expr)->ext_markers != 1) {
			fprintf(stderr, "ERROR: a [[ ]] group of a CHOICE at "
				"line %d is not among the extension additions "
				"(X.680 29.1)\n", (yyvsp[-1].a_expr)->_lineno);
			YYABORT;
		}
		if(check_version_number((yyval.a_expr), (yyvsp[-2].a_int)))
			YYABORT;
		while((m = TQ_REMOVE(&((yyvsp[-1].a_expr)->members), next))) {
			m->ext_version = (yyvsp[-2].a_int) < 0 ? 0 : (yyvsp[-2].a_int);
			m->choice_group = group;
			group = 2;
			asn1p_expr_add((yyval.a_expr), m);
		}
		asn1p_expr_free((yyvsp[-1].a_expr));
	}
#line 3683 "asn1p_y.c"
    break;

  case 115: /* AlternativeGroupTypes: AlternativeType  */
#line 1412 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3699 "asn1p_y.c"
    break;

  case 116: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1423 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3713 "asn1p_y.c"
    break;

  case 117: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1435 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3724 "asn1p_y.c"
    break;

  case 118: /* AlternativeType: Identifier SelectionType  */
#line 1441 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3735 "asn1p_y.c"
    break;

  case 119: /* AlternativeType: SelectionType  */
#line 1447 "asn1p_y.y"
                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_name_selection((yyval.a_expr));
	}
#line 3744 "asn1p_y.c"
    break;

  case 120: /* AlternativeType: ExtensionAndException  */
#line 1451 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3752 "asn1p_y.c"
    break;

  case 121: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1454 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3761 "asn1p_y.c"
    break;

  case 122: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1461 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3773 "asn1p_y.c"
    break;

  case 123: /* optUNIQUE: %empty  */
#line 1471 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3779 "asn1p_y.c"
    break;

  case 124: /* optUNIQUE: TOK_UNIQUE  */
#line 1472 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3785 "asn1p_y.c"
    break;

  case 125: /* FieldSpec: ClassField  */
#line 1476 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3797 "asn1p_y.c"
    break;

  case 126: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1483 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3806 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference  */
#line 1493 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		name_line((yyval.a_expr), (yyvsp[0].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3821 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1503 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3836 "asn1p_y.c"
    break;

  case 129: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1514 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_DEFAULT;
		(yyval.a_expr)->marker.default_value = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_expr)->marker.default_value);
	}
#line 3852 "asn1p_y.c"
    break;

  case 130: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1527 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3867 "asn1p_y.c"
    break;

  case 131: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1543 "asn1p_y.y"
                                                                            {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-2].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = 1;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3893 "asn1p_y.c"
    break;

  case 132: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1569 "asn1p_y.y"
                                                                                           {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-3].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-3].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = (yyvsp[-2].a_constr);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-4].tv_str);
		name_line((yyval.a_expr), (yyvsp[-4].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3920 "asn1p_y.c"
    break;

  case 133: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1598 "asn1p_y.y"
                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3936 "asn1p_y.c"
    break;

  case 134: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1611 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3950 "asn1p_y.c"
    break;

  case 135: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1622 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3965 "asn1p_y.c"
    break;

  case 136: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1634 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3979 "asn1p_y.c"
    break;

  case 137: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1645 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3994 "asn1p_y.c"
    break;

  case 138: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1657 "asn1p_y.y"
                                                                                {
		int ret;
		asn1p_expr_t *tref = NEW_EXPR();
		checkmem(tref);
		tref->reference = asn1p_ref_new(yylineno, currentModule);
		checkmem(tref->reference);
		ret = asn1p_ref_add_component(tref->reference, (yyvsp[-2].tv_str), RLT_CAPITALS);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		tref->expr_type = A1TC_REFERENCE;
		tref->meta_type = AMT_TYPEREF;
		tref->constraints = (yyvsp[-1].a_constr);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), tref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4020 "asn1p_y.c"
    break;

  case 139: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1680 "asn1p_y.y"
                                                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4035 "asn1p_y.c"
    break;

  case 140: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1692 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4050 "asn1p_y.c"
    break;

  case 142: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1706 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 4059 "asn1p_y.c"
    break;

  case 143: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1713 "asn1p_y.y"
                                                             {
		int ret;
		asn1p_ref_t *ref = (yyvsp[0].a_ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_CAPITALS);
		free((yyvsp[-2].tv_str));
		checkmem(ret == 0);
		/* Move the last element in front, as ComplexTypeReference does */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = ref->components[ref->comp_count-1];
			memmove(&ref->components[1], &ref->components[0],
				sizeof(ref->components[0]) * (ref->comp_count - 1));
			ref->components[0] = tmp_comp;
		}
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = ref;
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 4084 "asn1p_y.c"
    break;

  case 144: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1733 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 4097 "asn1p_y.c"
    break;

  case 145: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1741 "asn1p_y.y"
                                                           {
		int ret;
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-3].tv_str), RLT_CAPITALS);
		free((yyvsp[-3].tv_str));
		checkmem(ret == 0);
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = ref;
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 4116 "asn1p_y.c"
    break;

  case 146: /* optWithSyntax: %empty  */
#line 1758 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 4122 "asn1p_y.c"
    break;

  case 147: /* optWithSyntax: WithSyntax  */
#line 1759 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 4130 "asn1p_y.c"
    break;

  case 148: /* $@4: %empty  */
#line 1766 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 4136 "asn1p_y.c"
    break;

  case 149: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@4 WithSyntaxList '}'  */
#line 1768 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 4144 "asn1p_y.c"
    break;

  case 150: /* WithSyntaxList: WithSyntaxToken  */
#line 1774 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4153 "asn1p_y.c"
    break;

  case 151: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1778 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4162 "asn1p_y.c"
    break;

  case 152: /* WithSyntaxToken: TOK_whitespace  */
#line 1785 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 4171 "asn1p_y.c"
    break;

  case 153: /* WithSyntaxToken: TOK_Literal  */
#line 1789 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 4185 "asn1p_y.c"
    break;

  case 154: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1798 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 4194 "asn1p_y.c"
    break;

  case 155: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1802 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 4202 "asn1p_y.c"
    break;

  case 156: /* ExtensionAndException: "..."  */
#line 1808 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4215 "asn1p_y.c"
    break;

  case 157: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1816 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4229 "asn1p_y.c"
    break;

  case 160: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1835 "asn1p_y.y"
                                 {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4239 "asn1p_y.c"
    break;

  case 163: /* SelectionType: "identifier" '<' Type  */
#line 1849 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4249 "asn1p_y.c"
    break;

  case 164: /* SelectionType: Tag optTag "identifier" '<' Type  */
#line 1854 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
		(yyval.a_expr)->jer_base64 = (yyvsp[-3].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-3].a_prefix).jer;
		/* (tags written after "<" are those of the CHOICE type) */
		if(tag_around(&(yyvsp[-3].a_prefix).tag, &(yyvsp[-4].a_tag))) YYABORT;
		if(tag_around(&(yyval.a_expr)->tag, &(yyvsp[-3].a_prefix).tag)) YYABORT;
	}
#line 4264 "asn1p_y.c"
    break;

  case 165: /* TaggedType: optTag UntaggedType  */
#line 1866 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4275 "asn1p_y.c"
    break;

  case 166: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1875 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[0].a_constr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4299 "asn1p_y.c"
    break;

  case 167: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1897 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[0].a_constr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4323 "asn1p_y.c"
    break;

  case 168: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1919 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-2].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-2].a_prefix).jer;
		/*
		 * Outer constraint for SEQUENCE OF and SET OF applies
		 * to the inner type.
		 */
		if((yyval.a_expr)->expr_type == ASN_CONSTR_SEQUENCE_OF
		|| (yyval.a_expr)->expr_type == ASN_CONSTR_SET_OF) {
			ASSIGN_INNER_CONSTRAINTS(TQ_FIRST(&((yyval.a_expr)->members)), (yyvsp[0].a_constr));
		} else {
			if((yyval.a_expr)->constraints) {
				assert(!(yyvsp[-1].a_expr));
				/* Check this : optManyConstraints is not used ?! */
				asn1p_constraint_free((yyvsp[0].a_constr));
			} else {
				(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
			}
		}
	}
#line 4350 "asn1p_y.c"
    break;

  case 169: /* NSTD_IndirectMarker: %empty  */
#line 1944 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4359 "asn1p_y.c"
    break;

  case 170: /* ElementSelection: "identifier" '<' MaybeIndirectTypeDeclaration  */
#line 1955 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4368 "asn1p_y.c"
    break;

  case 171: /* ElementSelection: "identifier" '<' ElementSelection  */
#line 1959 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4377 "asn1p_y.c"
    break;

  case 172: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1966 "asn1p_y.y"
                                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->marker.flags |= (yyvsp[-1].a_int);

		if(((yyval.a_expr)->marker.flags & EM_INDIRECT)
		&& ((yyval.a_expr)->marker.flags & EM_OPTIONAL) != EM_OPTIONAL) {
			fprintf(stderr,
				"INFO: Directive <ASN1C:RepresentAsPointer> "
				"applied to %s at %s:%d\n",
				ASN_EXPR_TYPE2STR((yyval.a_expr)->expr_type)
					?  ASN_EXPR_TYPE2STR((yyval.a_expr)->expr_type)
					: "member",
				ASN_FILENAME, (yyval.a_expr)->_lineno
			);
		}
    }
#line 4398 "asn1p_y.c"
    break;

  case 177: /* ConstructedType: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1994 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4409 "asn1p_y.c"
    break;

  case 178: /* ConstructedType: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 2000 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4420 "asn1p_y.c"
    break;

  case 179: /* ConstructedType: TOK_SET '{' optComponentTypeLists '}'  */
#line 2006 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4431 "asn1p_y.c"
    break;

  case 180: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF ElementSelection  */
#line 2012 "asn1p_y.y"
                                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-2].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		(yyvsp[0].a_expr)->Identifier = 0;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4446 "asn1p_y.c"
    break;

  case 181: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2022 "asn1p_y.y"
                                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-3].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-2].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-1].tv_str);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4461 "asn1p_y.c"
    break;

  case 182: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2032 "asn1p_y.y"
                                                                                            {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4480 "asn1p_y.c"
    break;

  case 183: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2046 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-3].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4499 "asn1p_y.c"
    break;

  case 184: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF ElementSelection  */
#line 2060 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-2].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		(yyvsp[0].a_expr)->Identifier = 0;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4514 "asn1p_y.c"
    break;

  case 185: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2070 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-3].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-2].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-1].tv_str);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4529 "asn1p_y.c"
    break;

  case 186: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2080 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4548 "asn1p_y.c"
    break;

  case 187: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2094 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		/* The element begins at OF: its type is read further. */
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-3].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4567 "asn1p_y.c"
    break;

  case 188: /* ConstructedType: TOK_ANY  */
#line 2108 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4578 "asn1p_y.c"
    break;

  case 189: /* ConstructedType: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 2114 "asn1p_y.y"
                                                        {
		int ret;
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_expr)->reference,
			(yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		free((yyvsp[0].tv_str));
	}
#line 4595 "asn1p_y.c"
    break;

  case 190: /* ConstructedType: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 2126 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4607 "asn1p_y.c"
    break;

  case 191: /* ComplexTypeReference: TOK_typereference  */
#line 2141 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4620 "asn1p_y.c"
    break;

  case 192: /* ComplexTypeReference: TOK_capitalreference  */
#line 2149 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4633 "asn1p_y.c"
    break;

  case 193: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 2157 "asn1p_y.y"
                                            {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4649 "asn1p_y.c"
    break;

  case 194: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 2168 "asn1p_y.y"
                                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 4665 "asn1p_y.c"
    break;

  case 195: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2183 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4674 "asn1p_y.c"
    break;

  case 196: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2187 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4684 "asn1p_y.c"
    break;

  case 197: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2192 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4694 "asn1p_y.c"
    break;

  case 198: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2197 "asn1p_y.y"
                                                               {
		int ret;
		(yyval.a_ref) = (yyvsp[0].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[-2].tv_str), RLT_CAPITALS);
		free((yyvsp[-2].tv_str));
		checkmem(ret == 0);
		/*
		 * Move the last element infront.
		 */
		{
			struct asn1p_ref_component_s tmp_comp;
			tmp_comp = (yyval.a_ref)->components[(yyval.a_ref)->comp_count-1];
			memmove(&(yyval.a_ref)->components[1],
				&(yyval.a_ref)->components[0],
				sizeof((yyval.a_ref)->components[0])
				* ((yyval.a_ref)->comp_count - 1));
			(yyval.a_ref)->components[0] = tmp_comp;
		}
	}
#line 4718 "asn1p_y.c"
    break;

  case 199: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2222 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4727 "asn1p_y.c"
    break;

  case 200: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2226 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4736 "asn1p_y.c"
    break;

  case 201: /* ComplexTypeReference: TOK_typefromobject  */
#line 2234 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4745 "asn1p_y.c"
    break;

  case 202: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2238 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4754 "asn1p_y.c"
    break;

  case 203: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2242 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4763 "asn1p_y.c"
    break;

  case 204: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2249 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4776 "asn1p_y.c"
    break;

  case 205: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2257 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4788 "asn1p_y.c"
    break;

  case 207: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2270 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4797 "asn1p_y.c"
    break;

  case 208: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2275 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4806 "asn1p_y.c"
    break;

  case 209: /* FieldName: TOK_typefieldreference  */
#line 2284 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4816 "asn1p_y.c"
    break;

  case 210: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2289 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4826 "asn1p_y.c"
    break;

  case 211: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2294 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4836 "asn1p_y.c"
    break;

  case 212: /* DefinedObjectClass: TOK_capitalreference  */
#line 2302 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4846 "asn1p_y.c"
    break;

  case 213: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2308 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4857 "asn1p_y.c"
    break;

  case 214: /* ValueAssignment: Identifier Type TOK_PPEQ TypedValue  */
#line 2323 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4870 "asn1p_y.c"
    break;

  case 215: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ TypedValue  */
#line 2332 "asn1p_y.y"
                                                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4884 "asn1p_y.c"
    break;

  case 217: /* Value: TOK_CONTAINING Value  */
#line 2345 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4895 "asn1p_y.c"
    break;

  case 220: /* NonContainingValue: Identifier ':' Value  */
#line 2356 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4908 "asn1p_y.c"
    break;

  case 221: /* $@5: %empty  */
#line 2364 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4914 "asn1p_y.c"
    break;

  case 222: /* NonContainingValue: '{' $@5 Opaque  */
#line 2364 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4925 "asn1p_y.c"
    break;

  case 223: /* SimpleValue: TOK_NULL  */
#line 2373 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4935 "asn1p_y.c"
    break;

  case 224: /* SimpleValue: TOK_FALSE  */
#line 2378 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4945 "asn1p_y.c"
    break;

  case 225: /* SimpleValue: TOK_TRUE  */
#line 2383 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4955 "asn1p_y.c"
    break;

  case 230: /* ValueActuals: '{' ActualParameterList '}'  */
#line 2396 "asn1p_y.y"
                                    { (yyval.a_expr) = (yyvsp[-1].a_expr); }
#line 4961 "asn1p_y.c"
    break;

  case 231: /* ValueActuals: TOK_tuple  */
#line 2398 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		int i;
		checkmem((yyval.a_expr));
		for(i = 1; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(i ? (((yyvsp[0].a_int) >> 4) & 0x7) : ((yyvsp[0].a_int) & 0xf));
			checkmem(p->value);
			asn1p_expr_add((yyval.a_expr), p);
		}
	}
#line 4981 "asn1p_y.c"
    break;

  case 232: /* ValueActuals: TOK_quadruple  */
#line 2413 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		int i;
		checkmem((yyval.a_expr));
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(((yyvsp[0].a_int) >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add((yyval.a_expr), p);
		}
	}
#line 5001 "asn1p_y.c"
    break;

  case 234: /* DefinedValue: TOK_valuefromobject  */
#line 2433 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5013 "asn1p_y.c"
    break;

  case 235: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2440 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5025 "asn1p_y.c"
    break;

  case 236: /* DefinedValue: IdentifierAsReference ValueActuals  */
#line 2448 "asn1p_y.y"
                                             {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[0].a_expr);
	}
#line 5035 "asn1p_y.c"
    break;

  case 237: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2459 "asn1p_y.y"
                                           {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 5054 "asn1p_y.c"
    break;

  case 238: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2473 "asn1p_y.y"
                                              {
		asn1p_ref_t *ref;
		int ret;
		ref = asn1p_ref_new(yylineno, currentModule);
		checkmem(ref);
		ret = asn1p_ref_add_component(ref, (yyvsp[-2].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		checkmem(ret == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 5073 "asn1p_y.c"
    break;

  case 239: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2491 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5082 "asn1p_y.c"
    break;

  case 240: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2495 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5091 "asn1p_y.c"
    break;

  case 241: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2503 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 5101 "asn1p_y.c"
    break;

  case 242: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2508 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 5111 "asn1p_y.c"
    break;

  case 243: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2513 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 5121 "asn1p_y.c"
    break;

  case 244: /* Opaque: OpaqueFirstToken  */
#line 2520 "asn1p_y.y"
                     {
		checkmem((yyvsp[0].tv_opaque).len < INT_MAX);
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).capacity = (size_t)(yyval.tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc((yyval.tv_opaque).capacity);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 5137 "asn1p_y.c"
    break;

  case 245: /* Opaque: Opaque TOK_opaque  */
#line 2531 "asn1p_y.y"
                            {
		checkmem((yyvsp[0].tv_opaque).len <= INT_MAX - (yyvsp[-1].tv_opaque).len);
		(yyval.tv_opaque).len = (yyvsp[-1].tv_opaque).len + (yyvsp[0].tv_opaque).len;
		if((size_t)(yyval.tv_opaque).len >= (yyval.tv_opaque).capacity) {
			(yyval.tv_opaque).capacity = 2 * (size_t)(yyval.tv_opaque).len + 1;
			(yyval.tv_opaque).buf = realloc((yyvsp[-1].tv_opaque).buf, (yyval.tv_opaque).capacity);
			checkmem((yyval.tv_opaque).buf);
		}
		memcpy((yyval.tv_opaque).buf + (yyvsp[-1].tv_opaque).len, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
	}
#line 5154 "asn1p_y.c"
    break;

  case 247: /* OpaqueFirstToken: Identifier  */
#line 2546 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 5163 "asn1p_y.c"
    break;

  case 248: /* BasicTypeId: TOK_NULL  */
#line 2552 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 5169 "asn1p_y.c"
    break;

  case 250: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2558 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 5175 "asn1p_y.c"
    break;

  case 251: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2559 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 5181 "asn1p_y.c"
    break;

  case 252: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2560 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 5187 "asn1p_y.c"
    break;

  case 253: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2561 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 5193 "asn1p_y.c"
    break;

  case 254: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2562 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 5199 "asn1p_y.c"
    break;

  case 255: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2563 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 5205 "asn1p_y.c"
    break;

  case 256: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2564 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 5211 "asn1p_y.c"
    break;

  case 257: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2565 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 5217 "asn1p_y.c"
    break;

  case 258: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2566 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 5223 "asn1p_y.c"
    break;

  case 259: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2567 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 5229 "asn1p_y.c"
    break;

  case 260: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2568 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 5235 "asn1p_y.c"
    break;

  case 261: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2569 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 5241 "asn1p_y.c"
    break;

  case 262: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2570 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 5247 "asn1p_y.c"
    break;

  case 263: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2571 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 5253 "asn1p_y.c"
    break;

  case 264: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2572 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 5259 "asn1p_y.c"
    break;

  case 267: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2581 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 5265 "asn1p_y.c"
    break;

  case 268: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2582 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 5271 "asn1p_y.c"
    break;

  case 269: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2583 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 5277 "asn1p_y.c"
    break;

  case 270: /* BuiltinType: BasicTypeId  */
#line 2587 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 5288 "asn1p_y.c"
    break;

  case 272: /* NamedBuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2597 "asn1p_y.y"
                                        {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5298 "asn1p_y.c"
    break;

  case 273: /* NamedBuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2602 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5308 "asn1p_y.c"
    break;

  case 274: /* NamedBuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2607 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5318 "asn1p_y.c"
    break;

  case 275: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2612 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5328 "asn1p_y.c"
    break;

  case 276: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2617 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5339 "asn1p_y.c"
    break;

  case 277: /* BasicString: TOK_BMPString  */
#line 2626 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 5345 "asn1p_y.c"
    break;

  case 278: /* BasicString: TOK_GeneralString  */
#line 2627 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 5354 "asn1p_y.c"
    break;

  case 279: /* BasicString: TOK_GraphicString  */
#line 2631 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 5363 "asn1p_y.c"
    break;

  case 280: /* BasicString: TOK_IA5String  */
#line 2635 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 5369 "asn1p_y.c"
    break;

  case 281: /* BasicString: TOK_ISO646String  */
#line 2636 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 5375 "asn1p_y.c"
    break;

  case 282: /* BasicString: TOK_NumericString  */
#line 2637 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5381 "asn1p_y.c"
    break;

  case 283: /* BasicString: TOK_PrintableString  */
#line 2638 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5387 "asn1p_y.c"
    break;

  case 284: /* BasicString: TOK_T61String  */
#line 2639 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5396 "asn1p_y.c"
    break;

  case 285: /* BasicString: TOK_TeletexString  */
#line 2643 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5402 "asn1p_y.c"
    break;

  case 286: /* BasicString: TOK_UniversalString  */
#line 2644 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5408 "asn1p_y.c"
    break;

  case 287: /* BasicString: TOK_UTF8String  */
#line 2645 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5414 "asn1p_y.c"
    break;

  case 288: /* BasicString: TOK_VideotexString  */
#line 2646 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5423 "asn1p_y.c"
    break;

  case 289: /* BasicString: TOK_VisibleString  */
#line 2650 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5429 "asn1p_y.c"
    break;

  case 290: /* BasicString: TOK_ObjectDescriptor  */
#line 2651 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5435 "asn1p_y.c"
    break;

  case 295: /* optConstraint: %empty  */
#line 2663 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5441 "asn1p_y.c"
    break;

  case 297: /* optManyConstraints: %empty  */
#line 2668 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5447 "asn1p_y.c"
    break;

  case 299: /* optSizeOrConstraint: %empty  */
#line 2673 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5453 "asn1p_y.c"
    break;

  case 301: /* optSizeOrConstraint: SizeConstraint  */
#line 2675 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5461 "asn1p_y.c"
    break;

  case 302: /* Constraint: '(' ConstraintSpec ')'  */
#line 2681 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5469 "asn1p_y.c"
    break;

  case 303: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2685 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
		asn1p_value_free((yyvsp[-1].a_value));
    }
#line 5480 "asn1p_y.c"
    break;

  case 305: /* ManyConstraints: ManyConstraints Constraint  */
#line 2695 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5492 "asn1p_y.c"
    break;

  case 309: /* ElementSetSpecs: "..."  */
#line 2709 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5501 "asn1p_y.c"
    break;

  case 311: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2714 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5512 "asn1p_y.c"
    break;

  case 312: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2720 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5525 "asn1p_y.c"
    break;

  case 314: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2732 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5533 "asn1p_y.c"
    break;

  case 316: /* Unions: Unions UnionMark Intersections  */
#line 2739 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5541 "asn1p_y.c"
    break;

  case 318: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2746 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5549 "asn1p_y.c"
    break;

  case 320: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2754 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5557 "asn1p_y.c"
    break;

  case 322: /* Elements: '(' ElementSetSpec ')'  */
#line 2761 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5570 "asn1p_y.c"
    break;

  case 323: /* SubtypeElements: SingleValue  */
#line 2772 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5581 "asn1p_y.c"
    break;

  case 324: /* SubtypeElements: ContainedSubtype  */
#line 2778 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5592 "asn1p_y.c"
    break;

  case 327: /* SubtypeElements: DefinedUntaggedType ':' TypedValue  */
#line 2791 "asn1p_y.y"
                                             {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5601 "asn1p_y.c"
    break;

  case 328: /* SubtypeElements: OpenTypeValueType ':' TypedValue  */
#line 2795 "asn1p_y.y"
                                           {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5610 "asn1p_y.c"
    break;

  case 329: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2803 "asn1p_y.y"
                                                         {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->reference = named_field_ref((yyvsp[-2].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(t->reference);
		t->expr_type = A1TC_REFERENCE;
		t->meta_type = AMT_TYPEREF;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = asn1p_value_fromtype(t);
		checkmem((yyval.a_constr)->containedSubtype);
		asn1p_expr_free(t);
	}
#line 5629 "asn1p_y.c"
    break;

  case 333: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2821 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5641 "asn1p_y.c"
    break;

  case 334: /* VSElementSetSpecs: "..."  */
#line 2831 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5650 "asn1p_y.c"
    break;

  case 336: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2836 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5661 "asn1p_y.c"
    break;

  case 337: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2842 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5674 "asn1p_y.c"
    break;

  case 338: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2851 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5685 "asn1p_y.c"
    break;

  case 340: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2861 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5693 "asn1p_y.c"
    break;

  case 342: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2868 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5701 "asn1p_y.c"
    break;

  case 344: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2875 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5709 "asn1p_y.c"
    break;

  case 346: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2882 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5717 "asn1p_y.c"
    break;

  case 348: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2889 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5730 "asn1p_y.c"
    break;

  case 350: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2901 "asn1p_y.y"
                               {
		asn1p_value_t *v = asn1p_value_fromint(0);
		checkmem(v);
		v->type = ATV_CONTAINING;
		v->value.v_value = (yyvsp[0].a_value);
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = v;
	}
#line 5745 "asn1p_y.c"
    break;

  case 351: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2915 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5753 "asn1p_y.c"
    break;

  case 352: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2920 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5761 "asn1p_y.c"
    break;

  case 353: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2925 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5771 "asn1p_y.c"
    break;

  case 354: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2930 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5785 "asn1p_y.c"
    break;

  case 355: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2942 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5797 "asn1p_y.c"
    break;

  case 357: /* LowerEndValue: TOK_MIN  */
#line 2952 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5806 "asn1p_y.c"
    break;

  case 359: /* UpperEndValue: TOK_MAX  */
#line 2959 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5815 "asn1p_y.c"
    break;

  case 362: /* TypedValue: DefinedUntaggedType ':' TypedValue  */
#line 2969 "asn1p_y.y"
                                             {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 5824 "asn1p_y.c"
    break;

  case 363: /* TypedValue: OpenTypeValueType ':' TypedValue  */
#line 2973 "asn1p_y.y"
                                           {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 5833 "asn1p_y.c"
    break;

  case 364: /* OpenTypeValueType: BasicTypeIdNotNull optManyConstraints  */
#line 2981 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[-1].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 5845 "asn1p_y.c"
    break;

  case 366: /* OpenTypeValueType: TOK_NULL  */
#line 2989 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_BASIC_NULL;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 5856 "asn1p_y.c"
    break;

  case 367: /* WrittenType: NamedBuiltinType optManyConstraints  */
#line 3002 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 5865 "asn1p_y.c"
    break;

  case 368: /* WrittenType: ConstructedType optManyConstraints  */
#line 3006 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		if((yyval.a_expr)->constraints)
			asn1p_constraint_free((yyvsp[0].a_constr));
		else
			(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 5877 "asn1p_y.c"
    break;

  case 369: /* WrittenType: Tag optTag UntaggedType  */
#line 3013 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 5889 "asn1p_y.c"
    break;

  case 370: /* BitStringValue: TOK_bstring  */
#line 3023 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5899 "asn1p_y.c"
    break;

  case 371: /* BitStringValue: TOK_hstring  */
#line 3028 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5909 "asn1p_y.c"
    break;

  case 372: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 3036 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5919 "asn1p_y.c"
    break;

  case 373: /* ContainedSubtype: DefinedUntaggedType  */
#line 3042 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5929 "asn1p_y.c"
    break;

  case 374: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 3048 "asn1p_y.y"
                                            {
		asn1p_expr_t *t = NEW_EXPR();
		checkmem(t);
		t->expr_type = (yyvsp[-1].a_type);
		t->meta_type = AMT_TYPE;
		t->constraints = (yyvsp[0].a_constr);
		(yyval.a_value) = asn1p_value_fromtype(t);
		checkmem((yyval.a_value));
		asn1p_expr_free(t);
    }
#line 5944 "asn1p_y.c"
    break;

  case 375: /* ContainedSubtype: WrittenType  */
#line 3058 "asn1p_y.y"
                  {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5954 "asn1p_y.c"
    break;

  case 376: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 3070 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5962 "asn1p_y.c"
    break;

  case 377: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 3073 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5972 "asn1p_y.c"
    break;

  case 381: /* FullSpecification: '{' TypeConstraints '}'  */
#line 3081 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5978 "asn1p_y.c"
    break;

  case 382: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 3083 "asn1p_y.y"
                                              {
        assert((yyvsp[-1].a_constr)->type == ACT_CA_CSV);
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
		asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		ct->type = ACT_EL_EXT;
        asn1p_constraint_insert((yyval.a_constr), ct);
        for(unsigned i = 0; i < (yyvsp[-1].a_constr)->el_count; i++) {
            asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr)->elements[i]);
        }
    }
#line 5995 "asn1p_y.c"
    break;

  case 383: /* TypeConstraints: NamedConstraint  */
#line 3096 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 6005 "asn1p_y.c"
    break;

  case 384: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 3101 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 6014 "asn1p_y.c"
    break;

  case 385: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 3107 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 6027 "asn1p_y.c"
    break;

  case 386: /* optPresenceConstraint: %empty  */
#line 3121 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 6033 "asn1p_y.c"
    break;

  case 387: /* optPresenceConstraint: PresenceConstraint  */
#line 3122 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 6039 "asn1p_y.c"
    break;

  case 388: /* PresenceConstraint: TOK_PRESENT  */
#line 3126 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 6047 "asn1p_y.c"
    break;

  case 389: /* PresenceConstraint: TOK_ABSENT  */
#line 3129 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 6055 "asn1p_y.c"
    break;

  case 390: /* PresenceConstraint: TOK_OPTIONAL  */
#line 3132 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 6063 "asn1p_y.c"
    break;

  case 394: /* $@6: %empty  */
#line 3147 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 6069 "asn1p_y.c"
    break;

  case 395: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@6 Opaque  */
#line 3147 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 6082 "asn1p_y.c"
    break;

  case 396: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 3158 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 6095 "asn1p_y.c"
    break;

  case 397: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 3166 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6106 "asn1p_y.c"
    break;

  case 398: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 3172 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6120 "asn1p_y.c"
    break;

  case 399: /* ConstraintRangeSpec: ".."  */
#line 3184 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 6126 "asn1p_y.c"
    break;

  case 400: /* ConstraintRangeSpec: ".." '<'  */
#line 3185 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 6132 "asn1p_y.c"
    break;

  case 401: /* ConstraintRangeSpec: '<' ".."  */
#line 3186 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 6138 "asn1p_y.c"
    break;

  case 402: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 3187 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 6144 "asn1p_y.c"
    break;

  case 403: /* TableConstraint: SimpleTableConstraint  */
#line 3190 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6152 "asn1p_y.c"
    break;

  case 404: /* TableConstraint: ComponentRelationConstraint  */
#line 3193 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6160 "asn1p_y.c"
    break;

  case 405: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 3202 "asn1p_y.y"
                            {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, (yyvsp[-1].tv_str), 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, 0);
		free((yyvsp[-1].tv_str));
	}
#line 6178 "asn1p_y.c"
    break;

  case 406: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 3216 "asn1p_y.y"
                                              {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_constraint_t *ct;
		int ret;
		ret = asn1p_ref_add_component(ref, (yyvsp[-3].tv_str), 0);
		checkmem(ret == 0);
		ret = asn1p_ref_add_component(ref, (yyvsp[-1].tv_str), 0);
		checkmem(ret == 0);
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref(ref, 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, 0);
		free((yyvsp[-3].tv_str));
		free((yyvsp[-1].tv_str));
	}
#line 6199 "asn1p_y.c"
    break;

  case 407: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 3235 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 6207 "asn1p_y.c"
    break;

  case 408: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 3243 "asn1p_y.y"
                                                       {
		if(!parameterized_set_text((yyvsp[-3].a_constr))) {
			fprintf(stderr,
				"ASN.1 grammar error: a component relation "
				"constraint takes a defined object set, not "
				"an object set expression: "
				"ComponentRelationConstraint ::= \"{\" "
				"DefinedObjectSet \"}\" \"{\" AtNotation "
				"\",\" + \"}\" (X.682 10.3)\n");
			asn1p_constraint_free((yyvsp[-3].a_constr));
			asn1p_constraint_free((yyvsp[-1].a_constr));
			YYABORT;
		}
		{
			asn1p_constraint_t *ct;
			ct = asn1p_constraint_new(yylineno, currentModule);
			checkmem(ct);
			ct->type = ACT_CA_CRC;
			checkmem(!asn1p_constraint_insert(ct, (yyvsp[-3].a_constr)));
			CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, ct, (yyvsp[-1].a_constr));
		}
	}
#line 6234 "asn1p_y.c"
    break;

  case 409: /* AtNotationList: AtNotationElement  */
#line 3268 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 6245 "asn1p_y.c"
    break;

  case 410: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 3274 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 6258 "asn1p_y.c"
    break;

  case 411: /* AtNotationElement: '@' ComponentIdList  */
#line 3288 "asn1p_y.y"
                            {
		char *p = malloc(strlen((yyvsp[0].tv_str)) + 2);
		int ret;
		*p = '@';
		strcpy(p + 1, (yyvsp[0].tv_str));
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_ref), p, 0);
		checkmem(ret == 0);
		free(p);
		free((yyvsp[0].tv_str));
	}
#line 6274 "asn1p_y.c"
    break;

  case 412: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3299 "asn1p_y.y"
                                  {
		char *p = malloc(strlen((yyvsp[0].tv_str)) + 3);
		int ret;
		p[0] = '@';
		p[1] = '.';
		strcpy(p + 2, (yyvsp[0].tv_str));
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		ret = asn1p_ref_add_component((yyval.a_ref), p, 0);
		checkmem(ret == 0);
		free(p);
		free((yyvsp[0].tv_str));
	}
#line 6291 "asn1p_y.c"
    break;

  case 413: /* ComponentIdList: Identifier  */
#line 3315 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6299 "asn1p_y.c"
    break;

  case 414: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3318 "asn1p_y.y"
                                         {
		int l1 = strlen((yyvsp[-2].tv_str));
		int l3 = strlen((yyvsp[0].tv_str));
		(yyval.tv_str) = malloc(l1 + 1 + l3 + 1);
		memcpy((yyval.tv_str), (yyvsp[-2].tv_str), l1);
		(yyval.tv_str)[l1] = '.';
		memcpy((yyval.tv_str) + l1 + 1, (yyvsp[0].tv_str), l3);
		(yyval.tv_str)[l1 + 1 + l3] = '\0';
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
	}
#line 6315 "asn1p_y.c"
    break;

  case 415: /* optMarker: %empty  */
#line 3338 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 6324 "asn1p_y.c"
    break;

  case 416: /* optMarker: Marker  */
#line 3342 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 6330 "asn1p_y.c"
    break;

  case 417: /* Marker: TOK_OPTIONAL  */
#line 3346 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 6339 "asn1p_y.c"
    break;

  case 418: /* Marker: TOK_DEFAULT Value  */
#line 3350 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 6348 "asn1p_y.c"
    break;

  case 419: /* Marker: TOK_DEFAULT DefinedUntaggedType ':' TypedValue  */
#line 3358 "asn1p_y.y"
                                                         {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6359 "asn1p_y.c"
    break;

  case 420: /* Marker: TOK_DEFAULT OpenTypeValueType ':' TypedValue  */
#line 3364 "asn1p_y.y"
                                                       {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6370 "asn1p_y.c"
    break;

  case 421: /* IdentifierList: IdentifierElement  */
#line 3373 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6380 "asn1p_y.c"
    break;

  case 422: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3378 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6389 "asn1p_y.c"
    break;

  case 423: /* IdentifierElement: Identifier  */
#line 3384 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 6401 "asn1p_y.c"
    break;

  case 424: /* NamedNumberList: NamedNumber  */
#line 3393 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6411 "asn1p_y.c"
    break;

  case 425: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3398 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6420 "asn1p_y.c"
    break;

  case 426: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3405 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6433 "asn1p_y.c"
    break;

  case 427: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3413 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6446 "asn1p_y.c"
    break;

  case 428: /* NamedBitList: NamedBit  */
#line 3423 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6456 "asn1p_y.c"
    break;

  case 429: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3428 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6465 "asn1p_y.c"
    break;

  case 430: /* NamedBit: Identifier '(' "number" ')'  */
#line 3435 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 6478 "asn1p_y.c"
    break;

  case 431: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3443 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6491 "asn1p_y.c"
    break;

  case 432: /* Enumerations: UniverationList  */
#line 3453 "asn1p_y.y"
                    {
		(yyval.a_expr) = (yyvsp[0].a_expr);
        asn1p_expr_t *first_memb = TQ_FIRST(&((yyval.a_expr)->members));
        if(first_memb) {
            if(first_memb->expr_type == A1TC_EXTENSIBLE) {
                return asn1p_report(
                    "The ENUMERATION cannot start with extension (...).");
            }
        } else {
            return asn1p_report(
                "The ENUMERATION list cannot be empty.");
        }
    }
#line 6509 "asn1p_y.c"
    break;

  case 433: /* UniverationList: UniverationElement  */
#line 3468 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6519 "asn1p_y.c"
    break;

  case 434: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3473 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6528 "asn1p_y.c"
    break;

  case 435: /* UniverationElement: Identifier  */
#line 3480 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6540 "asn1p_y.c"
    break;

  case 436: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3487 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6553 "asn1p_y.c"
    break;

  case 437: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3495 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6566 "asn1p_y.c"
    break;

  case 438: /* UniverationElement: SignedNumber  */
#line 3503 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6578 "asn1p_y.c"
    break;

  case 439: /* UniverationElement: "..."  */
#line 3510 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6591 "asn1p_y.c"
    break;

  case 440: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3519 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		asn1p_value_free((yyvsp[0].a_value));
	}
#line 6605 "asn1p_y.c"
    break;

  case 441: /* SignedNumber: "number"  */
#line 3531 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6614 "asn1p_y.c"
    break;

  case 442: /* SignedNumber: "negative number"  */
#line 3535 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6623 "asn1p_y.c"
    break;

  case 443: /* RealValue: TOK_realnumber  */
#line 3542 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6632 "asn1p_y.c"
    break;

  case 444: /* optTag: %empty  */
#line 3573 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6638 "asn1p_y.c"
    break;

  case 445: /* optTag: Tag optTag  */
#line 3574 "asn1p_y.y"
                 {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        if(tag_around(&(yyval.a_prefix).tag, &(yyvsp[-1].a_tag))) YYABORT;
    }
#line 6647 "asn1p_y.c"
    break;

  case 446: /* optTag: TOK_jer_base64 optTag  */
#line 3578 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6657 "asn1p_y.c"
    break;

  case 447: /* optTag: TOK_jer_instruction optTag  */
#line 3583 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6667 "asn1p_y.c"
    break;

  case 448: /* Tag: TagTypeValue TagPlicit  */
#line 3591 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6676 "asn1p_y.c"
    break;

  case 449: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3598 "asn1p_y.y"
                                    {
		memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag)));
		(yyval.a_tag).tag_class = (yyvsp[-2].a_tag).tag_class;
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6686 "asn1p_y.c"
    break;

  case 450: /* TagClass: %empty  */
#line 3605 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6692 "asn1p_y.c"
    break;

  case 451: /* TagClass: TOK_UNIVERSAL  */
#line 3606 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6698 "asn1p_y.c"
    break;

  case 452: /* TagClass: TOK_APPLICATION  */
#line 3607 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6704 "asn1p_y.c"
    break;

  case 453: /* TagClass: TOK_PRIVATE  */
#line 3608 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6710 "asn1p_y.c"
    break;

  case 454: /* TagPlicit: %empty  */
#line 3612 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6716 "asn1p_y.c"
    break;

  case 455: /* TagPlicit: TOK_IMPLICIT  */
#line 3613 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6722 "asn1p_y.c"
    break;

  case 456: /* TagPlicit: TOK_EXPLICIT  */
#line 3614 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6728 "asn1p_y.c"
    break;

  case 457: /* TypeRefName: TOK_typereference  */
#line 3618 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6737 "asn1p_y.c"
    break;

  case 458: /* TypeRefName: TOK_capitalreference  */
#line 3622 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6746 "asn1p_y.c"
    break;

  case 459: /* optIdentifier: %empty  */
#line 3630 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6752 "asn1p_y.c"
    break;

  case 460: /* optIdentifier: Identifier  */
#line 3631 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6760 "asn1p_y.c"
    break;

  case 461: /* Identifier: "identifier"  */
#line 3637 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6769 "asn1p_y.c"
    break;

  case 462: /* IdentifierAsReference: Identifier  */
#line 3644 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6779 "asn1p_y.c"
    break;

  case 463: /* IdentifierAsValue: IdentifierAsReference  */
#line 3651 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6787 "asn1p_y.c"
    break;


#line 6791 "asn1p_y.c"

      default: break;
    }
  /* User semantic actions sometimes alter yychar, and that requires
     that yytoken be updated with the new translation.  We take the
     approach of translating immediately before every use of yytoken.
     One alternative is translating here after every semantic action,
     but that translation would be missed if the semantic action invokes
     YYABORT, YYACCEPT, or YYERROR immediately after altering yychar or
     if it invokes YYBACKUP.  In the case of YYABORT or YYACCEPT, an
     incorrect destructor might then be invoked immediately.  In the
     case of YYERROR or YYBACKUP, subsequent parser actions might lead
     to an incorrect destructor call or verbose syntax error message
     before the lookahead is translated.  */
  YY_SYMBOL_PRINT ("-> $$ =", YY_CAST (yysymbol_kind_t, yyr1[yyn]), &yyval, &yyloc);

  YYPOPSTACK (yylen);
  yylen = 0;

  *++yyvsp = yyval;

  /* Now 'shift' the result of the reduction.  Determine what state
     that goes to, based on the state we popped back to and the rule
     number reduced by.  */
  {
    const int yylhs = yyr1[yyn] - YYNTOKENS;
    const int yyi = yypgoto[yylhs] + *yyssp;
    yystate = (0 <= yyi && yyi <= YYLAST && yycheck[yyi] == *yyssp
               ? yytable[yyi]
               : yydefgoto[yylhs]);
  }

  goto yynewstate;


/*--------------------------------------.
| yyerrlab -- here on detecting error.  |
`--------------------------------------*/
yyerrlab:
  /* Make sure we have latest lookahead translation.  See comments at
     user semantic actions for why this is necessary.  */
  yytoken = yychar == YYEMPTY ? YYSYMBOL_YYEMPTY : YYTRANSLATE (yychar);
  /* If not already recovering from an error, report this error.  */
  if (!yyerrstatus)
    {
      ++yynerrs;
      yyerror (param, YY_("syntax error"));
    }

  if (yyerrstatus == 3)
    {
      /* If just tried and failed to reuse lookahead token after an
         error, discard it.  */

      if (yychar <= YYEOF)
        {
          /* Return failure if at end of input.  */
          if (yychar == YYEOF)
            YYABORT;
        }
      else
        {
          yydestruct ("Error: discarding",
                      yytoken, &yylval, param);
          yychar = YYEMPTY;
        }
    }

  /* Else will try to reuse lookahead token after shifting the error
     token.  */
  goto yyerrlab1;


/*---------------------------------------------------.
| yyerrorlab -- error raised explicitly by YYERROR.  |
`---------------------------------------------------*/
yyerrorlab:
  /* Pacify compilers when the user code never invokes YYERROR and the
     label yyerrorlab therefore never appears in user code.  */
  if (0)
    YYERROR;
  ++yynerrs;

  /* Do not reclaim the symbols of the rule whose action triggered
     this YYERROR.  */
  YYPOPSTACK (yylen);
  yylen = 0;
  YY_STACK_PRINT (yyss, yyssp);
  yystate = *yyssp;
  goto yyerrlab1;


/*-------------------------------------------------------------.
| yyerrlab1 -- common code for both syntax error and YYERROR.  |
`-------------------------------------------------------------*/
yyerrlab1:
  yyerrstatus = 3;      /* Each real token shifted decrements this.  */

  /* Pop stack until we find a state that shifts the error token.  */
  for (;;)
    {
      yyn = yypact[yystate];
      if (!yypact_value_is_default (yyn))
        {
          yyn += YYSYMBOL_YYerror;
          if (0 <= yyn && yyn <= YYLAST && yycheck[yyn] == YYSYMBOL_YYerror)
            {
              yyn = yytable[yyn];
              if (0 < yyn)
                break;
            }
        }

      /* Pop the current state because it cannot handle the error token.  */
      if (yyssp == yyss)
        YYABORT;


      yydestruct ("Error: popping",
                  YY_ACCESSING_SYMBOL (yystate), yyvsp, param);
      YYPOPSTACK (1);
      yystate = *yyssp;
      YY_STACK_PRINT (yyss, yyssp);
    }

  YY_IGNORE_MAYBE_UNINITIALIZED_BEGIN
  *++yyvsp = yylval;
  YY_IGNORE_MAYBE_UNINITIALIZED_END


  /* Shift the error token.  */
  YY_SYMBOL_PRINT ("Shifting", YY_ACCESSING_SYMBOL (yyn), yyvsp, yylsp);

  yystate = yyn;
  goto yynewstate;


/*-------------------------------------.
| yyacceptlab -- YYACCEPT comes here.  |
`-------------------------------------*/
yyacceptlab:
  yyresult = 0;
  goto yyreturnlab;


/*-----------------------------------.
| yyabortlab -- YYABORT comes here.  |
`-----------------------------------*/
yyabortlab:
  yyresult = 1;
  goto yyreturnlab;


/*-----------------------------------------------------------.
| yyexhaustedlab -- YYNOMEM (memory exhaustion) comes here.  |
`-----------------------------------------------------------*/
yyexhaustedlab:
  yyerror (param, YY_("memory exhausted"));
  yyresult = 2;
  goto yyreturnlab;


/*----------------------------------------------------------.
| yyreturnlab -- parsing is finished, clean up and return.  |
`----------------------------------------------------------*/
yyreturnlab:
  if (yychar != YYEMPTY)
    {
      /* Make sure we have latest lookahead translation.  See comments at
         user semantic actions for why this is necessary.  */
      yytoken = YYTRANSLATE (yychar);
      yydestruct ("Cleanup: discarding lookahead",
                  yytoken, &yylval, param);
    }
  /* Do not reclaim the symbols of the rule whose action triggered
     this YYABORT or YYACCEPT.  */
  YYPOPSTACK (yylen);
  YY_STACK_PRINT (yyss, yyssp);
  while (yyssp != yyss)
    {
      yydestruct ("Cleanup: popping",
                  YY_ACCESSING_SYMBOL (+*yyssp), yyvsp, param);
      YYPOPSTACK (1);
    }
#ifndef yyoverflow
  if (yyss != yyssa)
    YYSTACK_FREE (yyss);
#endif

  return yyresult;
}

#line 3655 "asn1p_y.y"



/* M.p{ actuals }: takes over mod, name and the list */
static asn1p_value_t *
external_pvalue(int line, asn1p_module_t *module, char *mod, char *name,
		asn1p_expr_t *actuals) {
	asn1p_ref_t *ref = asn1p_ref_new(line, module);
	asn1p_value_t *v;
	if(!ref || asn1p_ref_add_component(ref, mod, RLT_UNKNOWN)
	   || asn1p_ref_add_component(ref, name, RLT_lowercase))
		return NULL;
	v = asn1p_value_fromref(ref, 0);
	if(!v) return NULL;
	v->pspecs = actuals;
	free(mod);
	free(name);
	return v;
}

/*
 * M.CL.&f1.&f2: the reference CL.&f1.&f2 of the class of the module M.
 * Takes over mod, cls and fields.
 */
static asn1p_ref_t *
qualified_class_field(char *mod, char *cls, asn1p_ref_t *ref) {
	int ret;
	struct asn1p_ref_component_s tmp_comp;
	ret = asn1p_ref_add_component(ref, cls, RLT_CAPITALS);
	if(ret) return NULL;
	/* Move the last element in front, as ComplexTypeReference does */
	tmp_comp = ref->components[ref->comp_count-1];
	memmove(&ref->components[1], &ref->components[0],
		sizeof(ref->components[0]) * (ref->comp_count - 1));
	ref->components[0] = tmp_comp;
	ref->via_module = mod;
	free(cls);
	return ref;
}

/*
 * The reference "name.&field...": name is put in front of the fields.
 * Takes over name and fields.
 */
static asn1p_ref_t *
named_field_ref(char *name, enum asn1p_ref_lex_type_e lex, asn1p_ref_t *ref) {
	struct asn1p_ref_component_s tmp_comp;
	if(!ref || asn1p_ref_add_component(ref, name, lex)) return NULL;
	tmp_comp = ref->components[ref->comp_count-1];
	memmove(&ref->components[1], &ref->components[0],
		sizeof(ref->components[0]) * (ref->comp_count - 1));
	ref->components[0] = tmp_comp;
	free(name);
	return ref;
}

/*
 * Convert Xstring ('0101'B or '5'H) to the binary vector.
 */
/* Type ":" Value (X.681 14.6) */
static asn1p_value_t *
open_type_value(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_value_t *v = asn1p_value_fromint(0);

	if(!v) return NULL;
	v->type = ATV_OPEN_TYPE;
	memset(&v->value, 0, sizeof(v->value));
	v->value.open_type.type = asn1p_value_fromtype(type);
	v->value.open_type.value = value;
	asn1p_expr_free(type);
	return v->value.open_type.type ? v : NULL;
}

/* The same as a single value of a constraint */
static asn1p_constraint_t *
open_type_value_element(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);

	if(!ct) return NULL;
	ct->type = ACT_EL_VALUE;
	ct->value = open_type_value(type, value);
	return ct->value ? ct : NULL;
}

static asn1p_value_t *
_convert_bitstring2binary(char *str, int base) {
	asn1p_value_t *val;
	int slen;
	int memlen;
	int baselen;
	int bits;
	uint8_t *binary_vector;
	uint8_t *bv_ptr;
	uint8_t cur_val;

	assert(str);
	assert(str[0] == '\'');

	switch(base) {
	case 'B':
		baselen = 1;
		break;
	case 'H':
		baselen = 4;
		break;
	default:
		assert(base == 'B' || base == 'H');
		errno = EINVAL;
		return NULL;
	}

	slen = strlen(str);
	assert(str[slen - 1] == base);
	assert(str[slen - 2] == '\'');

	memlen = slen / (8 / baselen);	/* Conservative estimate */

	bv_ptr = binary_vector = malloc(memlen + 1);
	if(bv_ptr == NULL)
		/* ENOMEM */
		return NULL;

	cur_val = 0;
	bits = 0;
	while(*(++str) != '\'') {
		switch(baselen) {
		case 1:
			switch(*str) {
			case '1':
				cur_val |= 1 << (7 - (bits % 8));
			case '0':
				break;
			default:
				assert(!"_y UNREACH1");
			case ' ': case '\t': case '\r': case '\v': case '\f': case '\n':
				continue;
			}
			break;
		case 4:
			switch(*str) {
			case '0': case '1': case '2': case '3': case '4':
			case '5': case '6': case '7': case '8': case '9':
				cur_val |= (*str - '0') << (4 - (bits % 8));
				break;
			case 'A': case 'B': case 'C':
			case 'D': case 'E': case 'F':
				cur_val |= ((*str - 'A') + 10)
					<< (4 - (bits % 8));
				break;
			default:
				assert(!"_y UNREACH2");
			case ' ': case '\t': case '\r': case '\v': case '\f': case '\n':
				continue;
			}
			break;
		}

		bits += baselen;
		if((bits % 8) == 0) {
			*bv_ptr++ = cur_val;
			cur_val = 0;
		}
	}

	*bv_ptr = cur_val;
	assert((bv_ptr - binary_vector) <= memlen);

	val = asn1p_value_frombits(binary_vector, bits, 0);
	if(val == NULL) {
		free(binary_vector);
	}

	return val;
}

/*
 * For unnamed types (used in old X.208 compliant modules)
 * generate some sort of interim names, to not to force human being to fix
 * the specification's compliance to modern ASN.1 standards.
 */
/* An unnamed selection type keeps the identifier selected (X.680 30.4) */
/* "a < b < T" is kept as "a b"; takes over the name */
static char *
_add_selection(asn1p_expr_t *expr, char *name) {
	if(expr->selection) {
		size_t n = strlen(name) + strlen(expr->selection) + 2;
		char *both = malloc(n);
		if(both)
			snprintf(both, n, "%s %s", name, expr->selection);
		free(name);
		free(expr->selection);
		expr->selection = both;
	} else {
		expr->selection = name;
	}
	return expr->selection;
}

static void
_name_selection(asn1p_expr_t *expr) {
	assert(expr->Identifier == 0);
	expr->Identifier = strdup(expr->selection);
	if(expr->Identifier)
		expr->Identifier[strcspn(expr->Identifier, " ")] = '\0';
}

static void
_fixup_anonymous_identifier(asn1p_expr_t *expr) {
	char *p;
	assert(expr->Identifier == 0);

	/*
	 * Try to figure out the type name
	 * without going too much into details
	 */
	expr->Identifier = ASN_EXPR_TYPE2STR(expr->expr_type);
	if(expr->reference && expr->reference->comp_count > 0)
		expr->Identifier = expr->reference->components[0].name;

	fprintf(stderr,
		"WARNING: Line %d: expected lower-case member identifier, "
		"found an unnamed %s.\n"
		"WARNING: Obsolete X.208 syntax detected, "
		"please give the member a name.\n",
		yylineno, expr->Identifier ? expr->Identifier : "type");

	if(!expr->Identifier)
		expr->Identifier = "unnamed";
	expr->Identifier = strdup(expr->Identifier);
	assert(expr->Identifier);
	/* Make a lowercase identifier from the type name */
	for(p = expr->Identifier; *p; p++) {
		switch(*p) {
		case 'A' ... 'Z': *p += 32; break;
		case ' ': *p = '_'; break;
		case '-': *p = '_'; break;
		}
	}
	fprintf(stderr, "NOTE: Assigning temporary identifier \"%s\". "
			"Name clash may occur later.\n",
		expr->Identifier);
}

/* The last member of a list, or NULL, without a walk through it */
static const asn1p_expr_t *
last_member(const asn1p_expr_t *list) {
	if(!TQ_FIRST(&(list->members))) return NULL;
	/* tq_tail is the address of the tq_next of the last one */
	return (const asn1p_expr_t *)((const char *)list->members.tq_tail
		- offsetof(asn1p_expr_t, next.tq_next));
}

/*
 * A component or alternative is about to be added to `list`, a [[ ]] group
 * with the version number `number`, or (-1) without one. The number is at
 * least two and greater than the one before, and the additions of a list
 * that uses numbers are all numbered groups (X.680 25.16). All members were
 * checked when they were added, so that the last one tells it for all; do not
 * walk the list here, it may have 100000 members.
 */
static int
check_version_number(const asn1p_expr_t *list, asn1c_integer_t number) {
	const asn1p_expr_t *last = last_member(list);
	const char *error = NULL;

	if(list->ext_markers != 1) {
		if(number >= 0)
			error = "a version number outside the extension "
				"additions";
	} else if(number >= 0 && number < 2) {
		error = "a version number is less than 2";
	} else if(!last || last->expr_type == A1TC_EXTENSIBLE) {
		/* the first of the extension additions */
	} else if(number < 0) {
		if(last->ext_version > 0)
			error = "an extension addition without a version number "
				"follows one with a version number";
	} else if(last->ext_version <= 0) {
		error = "a version number follows an extension addition "
			"without one";
	} else if(last->ext_version >= number) {
		error = "the version number is not greater than the one "
			"before";
	}
	if(!error) return 0;
	fprintf(stderr, "ERROR: %s at line %d (X.680 25.16)\n", error,
		asn1p_lineno);
	return -1;
}

static int
yyerror(void **param, const char *msg) {
	extern char *asn1p_text;
	(void)param;
	if(asn1p_quiet) return -1;
	/*
	 * The words of the time types are reserved (X.680 12.38): a
	 * module written before, which defines a type of that name, is
	 * told why it does not parse.
	 */
	if(asn1p_text && (!strcmp(asn1p_text, "TIME")
	   || !strcmp(asn1p_text, "DATE")
	   || !strcmp(asn1p_text, "TIME-OF-DAY")
	   || !strcmp(asn1p_text, "DATE-TIME")
	   || !strcmp(asn1p_text, "DURATION")
	   || !strcmp(asn1p_text, "SETTINGS"))) {
		fprintf(stderr,
			"%s is a reserved word (X.680 12.38) and cannot be the "
			"name of a type, class, module or other reference "
			"(X.680 12.2.2)\n", asn1p_text);
	}
	return asn1p_report(msg);
}

/* The words which X.681 10.6 bars from the "Literal"s of a defined syntax */
static int
wsyntx_reserved_word(const char *word) {
	static const char *const reserved[] = {
		"ABSTRACT-SYNTAX", "BIT", "BOOLEAN", "CHARACTER", "CHOICE",
		"CONTAINING", "DATE", "DATE-TIME", "DURATION", "EMBEDDED",
		"END", "ENUMERATED", "EXTERNAL", "FALSE", "INSTANCE",
		"INTEGER", "MINUS-INFINITY", "NOT-A-NUMBER", "NULL",
		"OBJECT", "OCTET", "OID-IRI", "PLUS-INFINITY", "REAL",
		"RELATIVE-OID", "RELATIVE-OID-IRI", "SEQUENCE", "SET",
		"TIME", "TIME-OF-DAY", "TRUE", "TYPE-IDENTIFIER"
	};
	size_t i;
	for(i = 0; i < sizeof(reserved) / sizeof(reserved[0]); i++)
		if(strcmp(word, reserved[i]) == 0) return 1;
	return 0;
}

static int
asn1p_report(const char *msg) {
	extern char *asn1p_text;
	const char *text = asn1p_text;
	int line = yylineno;
	/* the scanner may be one token past the one in error */
	const char *peeked = asn1p_lex_wrap_peeked(&line);
	if(asn1p_quiet) return -1;
	if(peeked) text = peeked;
	fprintf(stderr,
		"ASN.1 grammar parse error "
		"near %s:%d (token \"%s\"): %s\n",
		ASN_FILENAME, line, text, msg);
	return -1;
}

/*
 * The reference of "obj.&object.&Type" (X.681 15.1), "M.obj.&Type" with
 * modname: the object, then the field names. text and modname are freed.
 */
static asn1p_ref_t *
object_field_ref(int line, asn1p_module_t *module, char *modname,
		char *text) {
	asn1p_ref_t *ref = asn1p_ref_new(line, module);
	const char *p = text;
	int first = 1;
	int ret = 0;

	if(!ref) goto done;
	if(modname)
		ret = asn1p_ref_add_component(ref, modname, RLT_UNKNOWN);
	while(!ret && *p) {
		size_t len = strcspn(p, ". \t\r\v\f\n");
		if(len) {
			char *name = strndup(p, len);
			ret = !name || asn1p_ref_add_component(ref, name,
				first ? RLT_lowercase
				: isupper((unsigned char)name[1])
					? RLT_AmpUppercase : RLT_Amplowercase);
			free(name);
			first = 0;
			p += len;
		} else {
			p++;
		}
	}
	if(ret) {
		asn1p_ref_free(ref);
		ref = NULL;
	}
done:
	free(modname);
	free(text);
	return ref;
}

/*
 * X.680 49.6: without an extension marker, an ExceptionSpec of a
 * constraint is allowed only if the ConstraintSpec has a DummyReference
 * (X.683 8.3) or is a UserDefinedConstraint (X.682 9).
 */
#define	FIND_DUMMY	0	/* a DummyReference */
#define	FIND_EXTENSION	1	/* an extension marker */
#define	FIND_WRONG	2	/* an ExceptionSpec which is not allowed */

static int find_in_expr(const asn1p_expr_t *, int,
	const asn1p_paramlist_t *, int *);
static int find_in_constraint(const asn1p_constraint_t *, int,
	const asn1p_paramlist_t *, int *);

static int
is_dummy(const char *name, size_t len, const asn1p_paramlist_t *params) {
	int i;

	for(i = 0; params && i < params->params_count; i++)
		if(strlen(params->params[i].argument) == len
		   && !memcmp(params->params[i].argument, name, len))
			return 1;
	return 0;
}

static int
find_in_ref(const asn1p_ref_t *ref, int what,
		const asn1p_paramlist_t *params) {
	return what == FIND_DUMMY && ref && ref->comp_count
		&& is_dummy(ref->components[0].name,
			strlen(ref->components[0].name), params);
}

static int
find_in_value(const asn1p_value_t *v, int what,
		const asn1p_paramlist_t *params, int *line) {
	const char *p, *end, *word;

	if(!v) return 0;
	switch(v->type) {
	case ATV_REFERENCED:
		return find_in_ref(v->value.reference, what, params)
			|| find_in_expr(v->pspecs, what, params, line);
	case ATV_TYPE:
		return find_in_expr(v->value.v_type, what, params, line);
	case ATV_VALUESET:
		return find_in_constraint(v->value.constraint,
			what, params, line);
	case ATV_CHOICE_IDENTIFIER:
		return find_in_value(v->value.choice_identifier.value,
			what, params, line);
	case ATV_CONTAINING:
		return find_in_value(v->value.v_value, what, params, line);
	case ATV_UNPARSED:
		/* "{ ... }" not read yet: look for the names in it. */
		if(what != FIND_DUMMY) return 0;
		p = (const char *)v->value.string.buf;
		end = p + v->value.string.size;
		while(p < end) {
			for(word = p; p < end
				&& (isalnum((unsigned char)*p) || *p == '-'); p++);
			if(p == word) p++;
			else if(is_dummy(word, p - word, params)) return 1;
		}
		return 0;
	default:
		return 0;
	}
}

static int
find_in_constraint(const asn1p_constraint_t *ct, int what,
		const asn1p_paramlist_t *params, int *line) {
	unsigned int i;

	if(!ct) return 0;
	/* The "..." of WITH COMPONENTS is not an extension marker. */
	if(what == FIND_EXTENSION && ct->type == ACT_CT_WCOMPS) return 0;
	if(what == FIND_EXTENSION && ct->type == ACT_EL_EXT) return 1;
	if(what == FIND_WRONG && ct->_exception
	   /* "{P{a}}" comes as a CONSTRAINED BY text: it is not one. */
	   && !(ct->type == ACT_CT_CTDBY && !parameterized_set_text(ct))
	   && !find_in_constraint(ct, FIND_EXTENSION, params, line)
	   && !find_in_constraint(ct, FIND_DUMMY, params, line)) {
		*line = ct->_lineno;
		return 1;
	}
	if(find_in_value(ct->containedSubtype, what, params, line)
	   || find_in_value(ct->value, what, params, line)
	   || find_in_value(ct->encoding, what, params, line)
	   || find_in_value(ct->range_start, what, params, line)
	   || find_in_value(ct->range_stop, what, params, line))
		return 1;
	for(i = 0; i < ct->el_count; i++)
		if(find_in_constraint(ct->elements[i], what, params, line))
			return 1;
	return 0;
}

static int
find_in_expr(const asn1p_expr_t *expr, int what,
		const asn1p_paramlist_t *params, int *line) {
	const asn1p_expr_t *memb;
	int i;

	if(!expr) return 0;
	if(find_in_ref(expr->reference, what, params)
	   || find_in_constraint(expr->constraints, what, params, line)
	   || find_in_value(expr->value, what, params, line)
	   || find_in_expr(expr->rhs_pspecs, what, params, line))
		return 1;
	for(i = 0; what == FIND_WRONG && expr->lhs_params
			&& i < expr->lhs_params->params_count; i++)
		if(find_in_expr(expr->lhs_params->params[i].governor_expr,
				what, params, line))
			return 1;
	TQ_FOR(memb, &expr->members, next)
		if(find_in_expr(memb, what, params, line))
			return 1;
	return 0;
}

static int
exception_specs_allowed(const asn1p_expr_t *assignment) {
	int line = 0;

	if(!find_in_expr(assignment, FIND_WRONG, assignment->lhs_params, &line))
		return 1;
	fprintf(stderr,
		"ASN.1 grammar error: an exception specification at line %d: "
		"a constraint may end with one only if it has an extension "
		"marker or a dummy reference, or is a CONSTRAINED BY "
		"(X.680 49.6)\n", line);
	return 0;
}

/*
 * Is this the hand-over of "{Name{...}}" or "{M.Name{...}}", one
 * parameterized object set and nothing else (asn1p_lex_wrap.c)?
 */
static int
parameterized_set_text(const asn1p_constraint_t *ct) {
	const char *p, *end;
	int depth = 0;

	if(!ct->value || !ct->value->value.string.buf
	   || ct->value->value.string.size <= 14
	   || strncmp((const char *)ct->value->value.string.buf + 1,
			" --OBJSET-- ", 12) != 0)
		return 0;
	p = (const char *)ct->value->value.string.buf + 13;
	end = (const char *)ct->value->value.string.buf
		+ ct->value->value.string.size - 1;	/* the last "}" */
	while(p < end && isspace((unsigned char)*p)) p++;
	if(p == end || !isupper((unsigned char)*p)) return 0;
	while(p < end && (isalnum((unsigned char)*p) || *p == '-' || *p == '.'
			|| isspace((unsigned char)*p)))
		p++;
	if(p == end || *p != '{') return 0;
	for(; p < end; p++) {
		if(*p == '"') {
			for(p++; p < end && *p != '"'; p++);
		} else if(*p == '{') {
			depth++;
		} else if(*p == '}' && !--depth) {
			break;
		}
	}
	if(p >= end) return 0;
	for(p++; p < end; p++)
		if(!isspace((unsigned char)*p)) return 0;
	return 1;
}

/*
 * Puts the tag "outer", written before "tag", around it. A tag before a tag
 * (X.680 31.2.1): the Type of the outer one is a tagged type, so it takes the
 * default of the module (31.2.7).
 */
static int
tag_around(struct asn1p_type_tag_s *tag, struct asn1p_type_tag_s *outer) {
	if(tag->tag_class != TC_NOCLASS && outer->tag_mode == TM_DEFAULT) {
		outer->tag_mode = (currentModule->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
			? TM_IMPLICIT : TM_EXPLICIT;
	}
	if(asn1p_tag_wrap(tag, outer)) {
		fprintf(stderr, "FATAL: %s:%d: more than %d tags on one type "
			"are not supported\n", ASN_FILENAME, yylineno,
			ASN1P_INNER_TAGS_MAX + 1);
		return -1;
	}
	return 0;
}

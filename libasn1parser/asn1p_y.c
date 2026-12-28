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

/*
 * This temporary variable is used to solve the shortcomings of 1-lookahead
 * parser.
 */
static struct AssignedIdentifier *saved_aid;

static asn1p_value_t *_convert_bitstring2binary(char *str, int base);
static int check_version_number(const asn1p_expr_t *list,
				asn1c_integer_t number);
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);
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


#line 238 "asn1p_y.c"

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
  YYSYMBOL_TOK_jer_base64 = 120,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 121,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 122,          /* TOK_jer_control  */
  YYSYMBOL_123_concrete_TypeDeclaration_ = 123, /* "concrete TypeDeclaration"  */
  YYSYMBOL_124_ = 124,                     /* '{'  */
  YYSYMBOL_125_ = 125,                     /* '}'  */
  YYSYMBOL_126_ = 126,                     /* '('  */
  YYSYMBOL_127_ = 127,                     /* ')'  */
  YYSYMBOL_128_ = 128,                     /* ';'  */
  YYSYMBOL_129_ = 129,                     /* ','  */
  YYSYMBOL_130_ = 130,                     /* ':'  */
  YYSYMBOL_131_ = 131,                     /* '.'  */
  YYSYMBOL_132_ = 132,                     /* '['  */
  YYSYMBOL_133_ = 133,                     /* ']'  */
  YYSYMBOL_134_ = 134,                     /* '!'  */
  YYSYMBOL_135_ = 135,                     /* '<'  */
  YYSYMBOL_136_ = 136,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 137,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 138,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 139,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 140,         /* ModuleDefinition  */
  YYSYMBOL_141_1 = 141,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 142,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 143,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 144,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 145,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 146, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 147,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 148,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 149,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 150,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 151,           /* AssignmentList  */
  YYSYMBOL_Assignment = 152,               /* Assignment  */
  YYSYMBOL_optImports = 153,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 154,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 155,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 156,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 157,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 158,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 159,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 160,           /* ImportsElement  */
  YYSYMBOL_optExports = 161,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 162,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 163,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 164,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 165,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 166,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 167,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 168,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 169,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 170,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 171,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 172,          /* ActualParameter  */
  YYSYMBOL_173_2 = 173,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 174,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 175,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 176,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 177,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 178,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 179,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 180,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 181,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 182,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 183,                /* FieldSpec  */
  YYSYMBOL_ClassField = 184,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 185,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 186,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 187,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 188,               /* WithSyntax  */
  YYSYMBOL_189_3 = 189,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 190,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 191,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 192,    /* ExtensionAndException  */
  YYSYMBOL_ExceptionIdentification = 193,  /* ExceptionIdentification  */
  YYSYMBOL_Type = 194,                     /* Type  */
  YYSYMBOL_TaggedType = 195,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 196,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 197,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 198,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 199,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 200, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 201,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 202,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 203,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 204, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 205, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 206,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 207,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 208,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 209,          /* ValueAssignment  */
  YYSYMBOL_Value = 210,                    /* Value  */
  YYSYMBOL_NonContainingValue = 211,       /* NonContainingValue  */
  YYSYMBOL_212_4 = 212,                    /* $@4  */
  YYSYMBOL_SimpleValue = 213,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 214,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 215, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 216,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 217,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 218,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 219,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 220, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 221,              /* BuiltinType  */
  YYSYMBOL_BasicString = 222,              /* BasicString  */
  YYSYMBOL_UnionMark = 223,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 224,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 225,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 226,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 227,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 228,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 229,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 230,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 231,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 232,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 233,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 234,                   /* Unions  */
  YYSYMBOL_Intersections = 235,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 236,     /* IntersectionElements  */
  YYSYMBOL_Elements = 237,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 238,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 239,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 240,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 241,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 242,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 243,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 244,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 245,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 246,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 247,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 248,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 249,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 250,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 251,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 252,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 253,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 254,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 255,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 256,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 257,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 258,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 259,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 260,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 261,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 262,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 263,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 264,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 265,    /* UserDefinedConstraint  */
  YYSYMBOL_266_5 = 266,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 267,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 268,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 269,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 270,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 271, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 272,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 273,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 274,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 275,                /* optMarker  */
  YYSYMBOL_Marker = 276,                   /* Marker  */
  YYSYMBOL_IdentifierList = 277,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 278,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 279,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 280,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 281,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 282,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 283,             /* Enumerations  */
  YYSYMBOL_UniverationList = 284,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 285,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 286,             /* SignedNumber  */
  YYSYMBOL_RealValue = 287,                /* RealValue  */
  YYSYMBOL_optTag = 288,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 289,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 290,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 291,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 292,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 293,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 294,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 295,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 296,            /* optIdentifier  */
  YYSYMBOL_Identifier = 297,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 298,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 299         /* IdentifierAsValue  */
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
#define YYLAST   1925

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  137
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  163
/* YYNRULES -- Number of rules.  */
#define YYNRULES  428
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  695

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   376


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
       2,     2,     2,   134,     2,     2,     2,     2,     2,     2,
     126,   127,     2,     2,   129,     2,   131,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   130,   128,
     135,     2,     2,     2,   136,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   132,     2,   133,   114,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   124,   116,   125,     2,     2,     2,     2,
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
     117,   118,   119,   120,   121,   122,   123
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   505,   505,   508,   514,   519,   536,   536,   566,   567,
     571,   574,   580,   586,   595,   599,   603,   613,   614,   623,
     626,   635,   638,   641,   644,   648,   671,   672,   681,   694,
     697,   714,   722,   737,   745,   751,   763,   776,   777,   780,
     790,   796,   797,   800,   805,   812,   813,   824,   835,   840,
     847,   853,   859,   869,   870,   882,   885,   888,   896,   901,
     908,   914,   920,   929,   932,   940,   970,   980,   988,  1014,
    1047,  1054,  1071,  1078,  1087,  1098,  1111,  1116,  1121,  1126,
    1132,  1141,  1146,  1153,  1154,  1160,  1163,  1171,  1179,  1193,
    1193,  1222,  1223,  1226,  1231,  1238,  1252,  1253,  1257,  1265,
    1271,  1279,  1285,  1290,  1301,  1321,  1332,  1344,  1350,  1353,
    1360,  1370,  1371,  1375,  1382,  1392,  1402,  1413,  1426,  1442,
    1468,  1497,  1510,  1521,  1533,  1544,  1556,  1579,  1591,  1604,
    1605,  1612,  1632,  1640,  1657,  1658,  1665,  1664,  1673,  1677,
    1684,  1688,  1697,  1701,  1707,  1715,  1731,  1732,  1734,  1741,
    1744,  1753,  1775,  1797,  1822,  1829,  1848,  1849,  1852,  1853,
    1859,  1865,  1871,  1885,  1899,  1905,  1917,  1932,  1940,  1948,
    1959,  1974,  1978,  1983,  1988,  2013,  2017,  2025,  2029,  2033,
    2040,  2048,  2057,  2061,  2066,  2075,  2080,  2085,  2093,  2099,
    2114,  2123,  2135,  2136,  2145,  2146,  2147,  2155,  2155,  2164,
    2169,  2174,  2179,  2180,  2181,  2182,  2186,  2188,  2195,  2203,
    2209,  2227,  2251,  2265,  2283,  2287,  2295,  2300,  2305,  2312,
    2323,  2337,  2338,  2344,  2345,  2350,  2351,  2352,  2353,  2354,
    2355,  2356,  2357,  2358,  2359,  2360,  2361,  2362,  2363,  2364,
    2365,  2366,  2373,  2374,  2375,  2379,  2385,  2390,  2395,  2400,
    2405,  2414,  2415,  2419,  2423,  2424,  2425,  2426,  2427,  2431,
    2432,  2433,  2434,  2438,  2439,  2446,  2446,  2447,  2447,  2451,
    2452,  2456,  2457,  2461,  2462,  2463,  2469,  2473,  2482,  2483,
    2492,  2492,  2494,  2497,  2501,  2502,  2508,  2519,  2520,  2526,
    2527,  2533,  2534,  2541,  2542,  2548,  2549,  2560,  2566,  2572,
    2573,  2579,  2593,  2594,  2595,  2597,  2607,  2611,  2612,  2618,
    2627,  2636,  2637,  2643,  2644,  2650,  2651,  2657,  2658,  2664,
    2665,  2676,  2677,  2691,  2696,  2701,  2706,  2718,  2727,  2728,
    2734,  2735,  2740,  2743,  2748,  2756,  2762,  2768,  2785,  2788,
    2794,  2795,  2795,  2796,  2798,  2811,  2816,  2822,  2836,  2837,
    2841,  2844,  2847,  2855,  2856,  2857,  2862,  2861,  2873,  2881,
    2887,  2899,  2900,  2901,  2902,  2905,  2908,  2917,  2931,  2950,
    2958,  2983,  2989,  3003,  3014,  3030,  3033,  3053,  3057,  3061,
    3065,  3072,  3077,  3083,  3092,  3097,  3104,  3112,  3122,  3127,
    3134,  3142,  3152,  3167,  3172,  3179,  3186,  3194,  3202,  3209,
    3218,  3230,  3234,  3241,  3272,  3273,  3277,  3281,  3286,  3294,
    3295,  3300,  3312,  3324,  3331,  3337,  3338,  3339,  3340,  3344,
    3345,  3346,  3350,  3354,  3362,  3363,  3369,  3376,  3383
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
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_jer_base64",
  "TOK_jer_instruction", "TOK_jer_control", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'.'", "'['", "']'",
  "'!'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
  "ModuleDefinition", "$@1", "optObjectIdentifier", "ObjectIdentifier",
  "ObjectIdentifierBody", "ObjectIdentifierElement",
  "optModuleDefinitionFlags", "ModuleDefinitionFlags",
  "ModuleDefinitionFlag", "optModuleBody", "ModuleBody", "AssignmentList",
  "Assignment", "optImports", "ImportsDefinition", "optImportsBundleSet",
  "ImportsBundleSet", "AssignedIdentifier", "ImportsBundle", "ImportsList",
  "ImportsElement", "optExports", "ExportsDefinition", "ExportsBody",
  "ExportsElement", "ValueSet", "ValueSetTypeAssignment", "DefinedType",
  "DataTypeReference", "ParameterArgumentList", "ParameterArgumentName",
  "ActualParameterList", "ActualParameter", "$@2", "optComponentTypeLists",
  "ComponentTypeLists", "optVersionNumber", "ComponentType",
  "AlternativeTypeLists", "AlternativeGroupTypes", "AlternativeType",
  "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField",
  "ClassFieldTypeRef", "ClassFieldTypeRef0", "optWithSyntax", "WithSyntax",
  "$@3", "WithSyntaxList", "WithSyntaxToken", "ExtensionAndException",
  "ExceptionIdentification", "Type", "TaggedType", "DefinedUntaggedType",
  "UntaggedType", "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "NonContainingValue", "$@4", "SimpleValue",
  "DefinedValue", "RestrictedCharacterStringValue", "Opaque",
  "OpaqueFirstToken", "BasicTypeId", "BasicTypeIdNotNull",
  "BasicTypeId_UniverationCompatible", "BuiltinType", "BasicString",
  "UnionMark", "IntersectionMark", "optConstraint", "optManyConstraints",
  "optSizeOrConstraint", "Constraint", "ManyConstraints", "ConstraintSpec",
  "SubtypeConstraint", "ElementSetSpecs", "ElementSetSpec", "Unions",
  "Intersections", "IntersectionElements", "Elements", "SubtypeElements",
  "VSElementSetSpecs", "VSElementSetSpec", "VSUnions", "VSIntersections",
  "VSIntersectionElements", "VSElements", "VSSubtypeElements",
  "PermittedAlphabet", "SizeConstraint", "PatternConstraint", "ValueRange",
  "LowerEndValue", "UpperEndValue", "SingleValue", "BitStringValue",
  "ContainedSubtype", "InnerTypeConstraints", "SingleTypeConstraint",
  "MultipleTypeConstraints", "FullSpecification", "PartialSpecification",
  "TypeConstraints", "NamedConstraint", "optPresenceConstraint",
  "PresenceConstraint", "GeneralConstraint", "UserDefinedConstraint",
  "$@5", "ContentsConstraint", "ConstraintRangeSpec", "TableConstraint",
  "SimpleTableConstraint", "ComponentRelationConstraint", "AtNotationList",
  "AtNotationElement", "ComponentIdList", "optMarker", "Marker",
  "IdentifierList", "IdentifierElement", "NamedNumberList", "NamedNumber",
  "NamedBitList", "NamedBit", "Enumerations", "UniverationList",
  "UniverationElement", "SignedNumber", "RealValue", "optTag",
  "optJerInstructions", "TagBeforeTag", "Tag", "TagTypeValue", "TagClass",
  "TagPlicit", "TypeRefName", "optIdentifier", "Identifier",
  "IdentifierAsReference", "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-495)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-424)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      99,  -495,  -495,    58,    45,    58,  -495,  -495,    58,  -495,
    -495,   -66,    39,    52,  -495,  -495,  -495,  -495,    57,  -495,
      -1,   330,  -495,  -495,   143,    98,    88,   148,   196,   175,
     290,   330,  -495,   179,  -495,  -495,  -495,  -495,  -495,   283,
    -495,  -495,   168,    43,   289,  -495,   292,  -495,   237,  -495,
     203,  -495,   252,  -495,  -495,   337,  1732,  -495,  -495,  -495,
     194,   254,  -495,   272,   194,  -495,    10,  -495,   285,  -495,
    -495,   422,  -495,  -495,  -495,  -495,  -495,  -495,  -495,  -495,
    -495,  -495,  -495,  -495,  -495,  1732,  -495,  -495,  -495,  -495,
    -495,    22,   234,  -495,  -495,  -495,  -495,    58,   194,   323,
     334,  -495,   243,   241,   241,   711,    56,   459,  -495,  1815,
    -495,   299,    87,   711,   462,   -66,  -495,  -495,  -495,   348,
    -495,  -495,  -495,  -495,  -495,   209,   262,   365,   455,   399,
    -495,   411,   384,  -495,  -495,  -495,   433,   387,  -495,  -495,
     439,   402,  -495,   468,   449,  -495,  -495,   162,   173,  -495,
    -495,  -495,  -495,   278,  -495,   419,   430,  -495,    66,  -495,
    -495,  -495,  -495,  -495,  1815,  -495,  -495,  -495,  -495,   549,
     437,   456,   470,  -495,   299,   299,   476,  -495,  -495,  -495,
     349,   520,  -495,  -495,   405,   578,   593,    28,   576,   500,
    -495,   145,  -495,   117,   219,   614,  -495,  -495,   430,   155,
     906,   562,  -495,  -495,   155,   577,    30,   711,   194,  -495,
    -495,   430,  -495,  -495,   618,   529,   527,  1025,  -495,  -495,
    -495,  -495,   241,  -495,  -495,  -495,  -495,  -495,  -495,  -495,
    -495,  -495,   531,   535,   520,  -495,  -495,  -495,  -495,  -495,
    -495,  -495,  -495,  -495,  -495,  -495,  -495,   538,    83,  -495,
     425,   432,   380,  -495,  -495,   539,   541,  -495,  -495,   542,
    -495,  -495,  -495,  -495,   543,   546,   542,  -495,  -495,   418,
    -495,  -495,   614,   614,   548,   426,  -495,  -495,  -495,  -495,
     241,   550,   544,   556,  -495,  -495,   560,  -495,   445,  -495,
     565,  -495,   607,   567,   564,  -495,  -495,    51,   241,   568,
     569,   570,   589,   608,   669,   241,   671,  -495,   430,   241,
    -495,  -495,   281,   702,   394,  -495,    58,  1263,   430,  -495,
    -495,   430,   -25,  -495,  -495,   583,   375,   427,  -495,   600,
    -495,  -495,  -495,  -495,  -495,   -46,   -15,  -495,  -495,  -495,
     590,  -495,  -495,   592,  -495,   614,   597,   614,   243,   718,
    -495,  -495,  -495,  -495,   603,  -495,   446,  -495,  -495,  -495,
    -495,  -495,   299,   602,   194,  -495,   620,   520,   605,  1144,
    -495,   611,   609,   375,   427,  -495,   624,  -495,   737,   469,
     614,  -495,   448,   520,  -495,  -495,   618,   357,  -495,   241,
    -495,    51,   430,    51,    95,    51,   353,   637,   637,    95,
      51,   635,   405,   573,   573,   573,   573,   573,  -495,   614,
    -495,   447,  -495,   623,  1670,  -495,   123,  1815,   430,  -495,
    1670,  -495,   117,   482,  -495,   614,   482,   241,  -495,    53,
     520,  -495,  -495,  -495,    51,   573,   547,   503,  1501,  -495,
     627,   703,   520,  -495,  -495,  -495,  -495,  -495,   430,   628,
      75,   632,  -495,  -495,  -495,  1670,   636,  -495,  -495,  1501,
    -495,  -495,  1501,  1501,   626,   644,  1620,   629,   629,   241,
    -495,  -495,   241,  -495,  -495,   437,   448,  -495,   618,   803,
     520,  -495,  -495,  1382,  -495,  1144,   639,  -495,   648,  1382,
    1382,  1382,   520,  -495,   630,   645,  -495,   756,  -495,  -495,
    -495,   452,   618,   619,   133,  -495,  -495,   430,  -495,   596,
    -495,  -495,    51,   -14,  -495,    51,    51,  -495,  -495,   674,
    -495,  -495,  -495,   542,   542,  -495,   542,   542,  -495,  -495,
     614,   417,  -495,   646,  -495,  -495,  -495,   761,  -495,  -495,
    -495,  -495,  -495,   650,   651,  -495,   652,   654,  -495,   761,
    -495,  -495,  -495,   542,  -495,  -495,   749,  -495,  -495,  -495,
      40,  -495,  -495,  -495,  -495,    58,  -495,   658,   657,   427,
    -495,  -495,  -495,   659,  -495,  -495,  -495,    24,   454,  -495,
     457,  -495,  -495,  -495,   756,  -495,  -495,  -495,  -495,  -495,
    -495,   663,   427,  -495,  -495,  -495,   618,   618,  -495,  -495,
     464,   662,   542,  -495,  -495,  -495,  -495,    51,  -495,  -495,
     672,  -495,   668,   670,   520,   675,   145,  -495,  -495,  -495,
    -495,   366,   448,   520,   677,   477,  -495,  -495,   430,   679,
    -495,  1263,  -495,   614,   676,  -495,  -495,   629,  -495,  -495,
    -495,  1144,   478,   491,  -495,   573,  -495,  -495,  -495,  -495,
    -495,  -495,    29,  -495,    31,   756,  -495,   614,  -495,   614,
     111,  -495,  -495,  -495,   676,   614,  -495,  -495,  -495,  -495,
     542,    59,  -495,   145,  -495,   494,  -495,  -495,  -495,  -495,
    -495,  -495,  -495,  -495,  -495,    59,    92,  -495,  -495,  -495,
    -495,   101,  -495,  -495,  -495
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   422,   423,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   426,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     251,     0,   252,   253,   254,   255,   256,   264,   257,   258,
     259,   260,   261,   262,   263,    28,    29,    33,    31,    32,
      36,   404,   404,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   404,   404,   404,     0,   415,     0,   149,     0,
     406,   409,   419,     0,     0,    45,    49,    51,    34,     0,
      71,    70,   407,   408,   177,   167,   168,     0,   164,     0,
     225,     0,     0,   236,   238,   239,     0,   243,   230,   234,
       0,   242,   223,     0,     0,   226,   229,   273,   273,   235,
     237,   233,   157,     0,    74,     0,   271,   156,    66,   245,
     224,   241,   158,   240,     0,    76,   417,   418,   416,     0,
       0,   167,   168,   150,   409,   409,   405,   421,   420,   413,
       0,     0,    46,    47,     0,     0,     0,     0,     0,   244,
     232,   404,   231,     0,     0,     0,   228,   227,     0,   404,
       0,     0,   274,   275,   404,     0,   404,     0,     0,   152,
     278,   272,    68,    69,     0,     0,     0,     0,    64,   410,
     411,   412,   404,   333,   216,   334,   207,   401,   402,   403,
     217,   218,     0,     0,     0,   200,   199,   201,   197,   190,
     192,   194,   195,   204,   205,   202,   203,   427,   428,   206,
     404,   404,     0,   113,   178,   422,   423,   183,   184,   171,
     180,   182,   169,   179,   422,   423,   174,   170,   250,     0,
     381,   383,     0,     0,   144,     0,   102,   108,   109,   154,
     404,   399,     0,   392,   393,   398,   395,   166,     0,   384,
       0,   324,     0,     0,    92,    93,   101,   377,   404,   426,
     167,   168,     0,     0,     0,   404,     0,   243,     0,   404,
     242,   329,     0,     0,     0,   283,   197,     0,   271,   336,
     332,   271,     0,   280,   282,   284,   287,   289,   291,   293,
     295,   299,   300,   303,   304,     0,   297,   298,   302,   281,
     353,   355,   354,   365,   366,   424,     0,   424,   404,     0,
      75,    78,    77,   279,   199,    89,     0,    81,    83,    86,
      87,    85,   409,   427,     0,   414,     0,     0,   306,     0,
     321,     0,   307,   311,   313,   315,   317,   319,     0,     0,
       0,   193,     0,     0,   210,   211,     0,   188,   185,   404,
     116,   377,   129,   377,   377,   377,   188,   111,   111,   377,
     377,   134,     0,     0,     0,     0,     0,     0,   249,     0,
     165,     0,   388,     0,     0,   159,   404,     0,   271,   107,
       0,   247,     0,     0,   246,     0,     0,   404,   160,   404,
       0,   379,    99,   378,   377,     0,     0,     0,     0,   244,
       0,   358,     0,   323,   335,   325,   326,   305,     0,     0,
       0,     0,   151,   337,   276,     0,     0,   265,   266,     0,
     267,   268,     0,     0,   361,     0,     0,     0,     0,   404,
     425,   161,   404,    73,    72,     0,     0,    67,     0,     0,
       0,    80,    79,     0,   322,     0,     0,    63,     0,     0,
       0,     0,     0,   208,   212,   213,   221,   198,   219,   222,
     196,     0,     0,     0,   377,   117,   127,   130,   125,     0,
     124,   128,   377,   111,   112,   377,   377,   122,   123,     0,
     110,   135,   114,   173,   175,   181,   172,   176,   382,   248,
       0,     0,   145,     0,   146,   147,   427,    96,   103,   155,
     153,   400,   394,     0,     0,   385,     0,     0,   100,    96,
      94,   380,    98,   301,   288,   356,     0,   359,   340,   338,
       0,   339,   341,   342,   367,     0,   296,     0,   285,   290,
     292,   294,   362,   363,   331,   327,   330,     0,     0,   371,
       0,   154,   154,    65,    90,    82,    84,    88,   312,   310,
     320,   308,   314,   316,   318,   191,     0,     0,   220,   209,
       0,   189,   131,   126,   186,   187,   119,   377,   121,   118,
       0,   389,     0,     0,     0,     0,   404,   397,   396,   387,
     386,   404,     0,     0,     0,     0,   345,   428,   269,     0,
     277,     0,   364,     0,   373,   375,   370,     0,   369,   162,
     163,     0,     0,     0,   133,     0,   120,   136,   390,   391,
     148,    97,     0,   105,     0,   357,   360,     0,   343,     0,
     348,   270,   368,   286,   374,     0,   372,   309,   214,   215,
     132,     0,   104,   404,    95,     0,   346,   351,   352,   350,
     347,   349,   376,   140,   141,     0,     0,   138,   142,   106,
     344,     0,   137,   139,   143
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -495,  -495,   796,   240,  -495,  -495,   694,  -495,   795,  -495,
    -495,   783,  -495,  -495,  -495,   731,  -495,  -495,  -495,  -495,
    -495,   760,  -495,   727,  -495,  -495,  -495,   766,   354,  -495,
    -180,  -495,   715,   625,  -367,   352,  -495,   634,   212,   293,
     412,  -495,  -495,  -389,   486,  -368,  -495,   442,   594,  -495,
    -495,  -495,  -495,   161,  -301,  -189,  -379,     3,  -495,  -495,
     -67,  -192,  -495,    67,   434,  -495,   653,  -185,   450,  -270,
     606,   610,  -495,  -173,  -179,  -495,  -174,   -84,  -495,  -455,
    -495,  -495,  -168,  -495,  -495,    36,   480,  -360,  -495,  -210,
     706,  -124,    62,  -495,  -495,  -495,  -306,  -495,   400,   396,
    -260,  -191,  -495,  -356,  -495,   373,   377,  -242,  -495,  -495,
     509,  -495,  -495,  -495,  -495,   403,  -495,  -495,  -495,  -495,
    -495,  -495,  -495,   211,   214,  -495,  -495,  -495,  -495,  -495,
    -495,  -495,  -495,  -495,  -495,   408,   233,   238,    76,  -495,
    -495,   475,  -495,   453,  -495,   347,  -495,  -495,   463,   -77,
    -495,  -100,  -146,  -158,   -97,  -495,  -495,  -495,   -38,   540,
     -12,  -494,  -361
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     183,    65,    66,    67,    46,    47,    50,    51,   218,    87,
     152,    88,   153,   154,   356,   357,   476,   293,   294,   616,
     295,   275,   652,   276,   120,   515,   252,   253,   391,   392,
     520,   521,   671,   686,   687,   277,   532,   107,   108,   319,
     358,   278,   417,   418,   156,   157,   158,   259,   260,   261,
     394,   395,    89,   239,   320,   382,   241,   242,   243,   497,
     498,   159,   160,   161,   162,   163,   459,   462,   660,   209,
     201,   210,   211,   322,   323,   324,   325,   326,   327,   328,
     329,   370,   371,   372,   373,   374,   375,   376,   377,   331,
     332,   333,   334,   335,   575,   336,   244,   337,   338,   559,
     561,   562,   563,   625,   626,   680,   681,   339,   340,   622,
     341,   466,   342,   343,   344,   578,   579,   634,   432,   433,
     269,   270,   288,   289,   411,   412,   282,   283,   284,   245,
     246,   109,   176,   110,   111,   112,   169,   179,     7,   469,
     247,   248,   249
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   266,   240,   122,   123,    52,    20,   297,   164,   330,
     296,   451,   297,   486,   490,   296,   164,    68,    91,   501,
     318,   584,    52,   202,   202,   102,    68,   538,   219,   220,
     516,    53,   321,   348,   672,    15,   674,   318,   155,    15,
     359,   541,   173,    69,    92,     9,   155,    91,    53,   321,
      15,    15,    69,    16,    15,   240,   361,   549,    12,   115,
      68,   381,     1,     2,    15,   683,   627,   165,    15,    97,
      48,    16,   464,    92,   291,   165,   567,     1,     2,   221,
     257,   258,   684,   212,   213,   166,    69,   353,   419,   465,
     514,   279,    90,   292,   430,   114,    21,   215,   683,   279,
     384,   385,   454,  -328,   279,   121,   434,   683,   452,   455,
     164,   453,   200,   257,   258,   684,   285,   362,     1,     2,
    -328,    90,   257,   258,   684,    24,   330,   537,    15,   589,
     360,   227,   228,   431,    15,   600,   677,   318,   430,    98,
     155,   177,   103,   104,   167,   607,   105,   262,   267,   321,
     103,   104,   178,   268,   106,   633,    15,    33,   673,   624,
     429,   168,   106,   627,    17,   627,    15,   655,    34,   165,
     351,    49,   274,   103,   104,   271,   430,   431,   554,   280,
     279,   286,    22,   290,   443,   106,    35,   298,   240,   318,
     214,   685,   298,   678,   484,   292,   352,   679,   279,   628,
     564,   321,   363,   571,   240,    15,   565,   386,   540,   349,
     500,     3,   359,     1,     2,   431,   479,   692,   523,   524,
     -26,   526,   527,    43,   685,   378,   509,   653,   361,   642,
     643,   124,   490,   685,   694,   548,   281,   297,   171,   172,
     296,   588,   274,   103,   104,    10,    36,   330,    10,   594,
     553,   240,   266,   393,   398,   106,   198,   551,   318,   200,
     410,   413,    37,   240,   274,   103,   104,   198,   330,   557,
     321,   330,   330,    38,   274,   103,   104,   106,   450,   318,
     -91,   119,   318,   318,   689,   667,   199,   106,   200,   362,
     445,   321,    15,    39,   321,   321,   628,   204,   628,   200,
     446,   240,   360,   318,   359,   318,    41,   587,   441,   318,
     318,   318,   444,   240,    42,   321,   279,   321,   602,   595,
     361,   321,   321,   321,   558,   663,   481,   279,   359,   279,
     534,    59,    60,   470,  -422,   470,   534,   535,  -422,   543,
     185,    54,   546,   535,   361,   285,   544,   533,    15,   547,
      25,   474,   482,   533,   103,   104,     1,     2,   113,    55,
      26,   103,   104,   103,   104,    58,   106,   494,   495,   581,
     499,   534,   582,   106,   363,   106,    61,    15,   535,    94,
     353,   362,   221,   353,    27,   693,    28,  -423,   533,   353,
     693,  -423,   505,   186,   360,    29,    62,   271,   262,   267,
      95,   688,   536,   206,   280,   362,   292,   207,   536,    99,
     286,   536,   586,   290,   536,   688,   688,   298,   360,   174,
     175,   688,   359,   359,   494,   495,   250,   251,    15,   297,
     226,   612,   296,   448,   449,   240,   232,   233,   361,   361,
     330,   650,   100,   536,   240,   387,   388,   613,   117,   504,
     656,   318,   396,   388,   507,   496,   118,   512,   513,    15,
     670,   318,   170,   321,   499,   181,   363,   506,   389,   508,
     510,   511,   184,   321,   222,   517,   518,   502,   207,   200,
      15,   502,   493,   200,   503,   274,   103,   104,   503,   187,
     363,   457,   458,    15,   189,   226,   227,   228,   106,   362,
     362,   232,   233,   188,   661,   401,   190,   390,   191,   402,
     552,   193,   360,   360,    15,   263,   279,   192,   413,   536,
     194,   279,   264,   265,   257,   258,   195,   629,   223,   224,
     225,    15,   196,   226,   227,   228,   229,   230,   231,   232,
     233,   460,   461,   408,   197,   103,   104,   409,   536,   208,
    -115,   415,   103,   104,  -115,   416,   200,   106,    15,   254,
     493,   217,   234,   216,   106,   635,   255,   256,   257,   258,
     424,   477,   529,   279,   425,   478,   530,   599,   235,   636,
     603,   478,   638,   637,   363,   363,   637,   185,   606,   644,
     254,   608,   609,   478,   257,   258,   236,   255,   256,   257,
     258,   186,   658,   668,   280,   263,   659,   478,   106,   298,
     499,   272,   264,   265,   257,   258,   669,   604,   605,   690,
     478,   635,   237,   659,   273,    15,   223,   224,   225,    15,
     124,   226,   227,   228,   229,   230,   231,   300,   301,   601,
     257,   258,   127,   345,   238,   536,   128,   536,   639,   640,
     129,    70,   130,   682,   131,   132,   203,   203,   347,   364,
     365,   280,   379,   133,   134,   135,   380,   136,   383,   421,
     403,   137,   404,   405,   406,   138,   235,   407,   139,    72,
      73,    74,   414,   646,   420,   422,   423,   140,   427,   141,
      75,   426,   428,   429,   354,    76,   143,    77,   144,   435,
     436,   437,   438,   439,   440,    78,   442,   145,   146,   147,
     148,   447,   456,   463,   467,    79,   468,    80,   149,   150,
     237,   475,   471,   124,    81,   151,    82,    83,    84,  -223,
     125,   126,   480,   483,   485,   127,   487,   491,   488,   128,
     492,   514,   355,   129,    70,   130,   519,   131,   132,   531,
     106,   555,   560,   556,   596,   568,   133,   134,   135,   566,
     136,   572,   573,   598,   137,   577,   590,   591,   138,   597,
     610,   139,    72,    73,    74,   615,   614,   617,   618,   619,
     140,   620,   141,    75,   623,   630,   631,   142,    76,   143,
      77,   144,   641,   645,   632,   648,   647,   649,    78,     8,
     145,   146,   147,   148,   662,   651,   657,   665,    79,   182,
      80,   149,   150,    23,    40,   124,   101,    81,   151,    82,
      83,    84,   171,   172,    96,   116,    93,   127,   180,   583,
     585,   128,   350,   654,   473,   129,    70,   130,   346,   131,
     132,   550,   621,   106,   522,   397,   691,   287,   133,   134,
     135,   539,   136,   489,   205,   525,   137,   399,   570,   569,
     138,   400,   592,   139,    72,    73,    74,   593,   675,   576,
     666,   664,   140,   676,   141,    75,   580,   611,   545,   142,
      76,   143,    77,   144,   528,   542,     0,   472,     0,     0,
      78,     0,   145,   146,   147,   148,     0,     0,     0,     0,
      79,     0,    80,   149,   150,     0,     0,     0,     0,    81,
     151,    82,    83,    84,   223,   224,   225,   299,   124,   226,
     227,   228,   229,   230,   231,   300,   301,     0,     0,     0,
       0,     0,     0,   302,     0,   106,     0,     0,   303,    70,
     130,     0,   131,     0,     0,     0,     0,   304,   305,     0,
       0,   133,   134,   135,     0,   136,   306,     0,     0,   307,
       0,     0,     0,   138,   235,   308,   139,    72,    73,    74,
       0,     0,     0,     0,   309,     0,     0,   310,    75,     0,
     311,     0,   236,    76,   143,    77,   144,     0,     0,   312,
       0,     0,     0,    78,     0,   145,   146,     0,     0,   313,
     198,     0,     0,    79,     0,    80,   149,   150,   237,     0,
       0,     0,    81,   151,    82,    83,    84,   314,     0,     0,
       0,     0,     0,     0,     0,   315,     0,     0,     0,     0,
     316,     0,   317,   223,   224,   225,   299,   124,   226,   227,
     228,   229,   230,   231,   300,   301,     0,     0,     0,     0,
       0,     0,   366,     0,     0,     0,     0,   303,    70,   130,
       0,   131,     0,     0,     0,     0,     0,   367,     0,     0,
     133,   134,   135,     0,   136,     0,     0,     0,   307,     0,
       0,     0,   138,   235,   308,   139,    72,    73,    74,     0,
       0,     0,     0,   309,     0,     0,   310,    75,     0,   311,
       0,   236,    76,   143,    77,   144,     0,     0,   312,     0,
       0,     0,    78,     0,   145,   146,     0,     0,   313,   198,
       0,     0,    79,     0,    80,   149,   150,   237,     0,     0,
       0,    81,   151,    82,    83,    84,   314,     0,     0,     0,
       0,     0,     0,     0,   368,     0,     0,     0,     0,   238,
       0,   369,   223,   224,   225,   299,   124,   226,   227,   228,
     229,   230,   231,   300,   301,     0,     0,     0,     0,     0,
       0,   366,     0,     0,     0,     0,   303,    70,   130,     0,
     131,     0,     0,     0,     0,     0,   367,     0,     0,   133,
     134,   135,     0,   136,     0,     0,     0,   307,     0,     0,
       0,   138,   235,   308,   139,    72,    73,    74,     0,     0,
       0,     0,   309,     0,     0,   310,    75,     0,   311,     0,
     236,    76,   143,    77,   144,     0,     0,   312,     0,     0,
       0,    78,     0,   145,   146,     0,     0,   313,   198,     0,
       0,    79,     0,    80,   149,   150,   237,     0,     0,     0,
      81,   151,    82,    83,    84,   314,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   238,     0,
     369,   223,   224,   225,   299,   124,   226,   227,   228,   229,
     230,   231,   300,   301,     0,     0,     0,     0,     0,     0,
     302,     0,     0,     0,     0,   303,    70,   130,     0,   131,
       0,     0,     0,     0,     0,     0,     0,     0,   133,   134,
     135,     0,   136,     0,     0,     0,   307,     0,     0,     0,
     138,   235,   308,   139,    72,    73,    74,     0,     0,     0,
       0,   309,     0,     0,   310,    75,     0,   311,     0,   236,
      76,   143,    77,   144,     0,     0,   312,     0,     0,     0,
      78,     0,   145,   146,     0,     0,   313,   198,     0,     0,
      79,     0,    80,   149,   150,   237,     0,     0,     0,    81,
     151,    82,    83,    84,   314,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   238,     0,   317,
     223,   224,   225,   299,   124,   226,   227,   228,   229,   230,
     231,   300,   301,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   303,    70,   130,     0,   131,     0,
       0,     0,     0,     0,   367,     0,     0,   133,   134,   135,
       0,   136,     0,     0,     0,   307,     0,     0,     0,   138,
     235,   308,   139,    72,    73,    74,     0,     0,     0,     0,
     309,     0,     0,   310,    75,     0,   311,     0,   236,    76,
     143,    77,   144,     0,     0,   312,     0,     0,     0,    78,
       0,   145,   146,     0,     0,   313,   198,     0,     0,    79,
       0,    80,   149,   150,   237,     0,     0,     0,    81,   151,
      82,    83,    84,   314,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   238,     0,   369,   223,
     224,   225,   299,   124,   226,   227,   228,   229,   230,   231,
     300,   301,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   303,    70,   130,     0,   131,     0,     0,
       0,     0,     0,     0,     0,     0,   133,   134,   135,     0,
     136,     0,     0,     0,   307,     0,     0,     0,   138,   235,
     308,   139,    72,    73,    74,     0,     0,     0,     0,   309,
       0,     0,   310,    75,     0,   311,     0,   236,    76,   143,
      77,   144,     0,     0,   312,     0,     0,     0,    78,     0,
     145,   146,     0,     0,   313,   198,     0,     0,    79,     0,
      80,   149,   150,   237,     0,     0,     0,    81,   151,    82,
      83,    84,   314,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   238,     0,   317,   223,   224,
     225,    15,     0,   226,   227,   228,   229,   230,   231,   232,
     233,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   235,     0,
       0,    15,   124,   226,   227,   228,     0,     0,     0,   300,
     301,     0,     0,   574,   127,     0,   236,     0,   128,     0,
       0,     0,   129,    70,   130,     0,   131,   132,     0,     0,
       0,     0,     0,     0,     0,   133,   134,   135,     0,   136,
       0,     0,   237,   137,     0,     0,     0,   138,     0,     0,
     139,    72,    73,    74,     0,     0,     0,     0,     0,   140,
       0,   141,    75,    15,   238,     0,   142,    76,   143,    77,
     144,     1,     2,     0,     0,     0,     0,    78,     0,   145,
     146,   147,   148,     0,     0,    70,     0,    79,     0,    80,
     149,   150,     0,     0,     0,     0,    81,   151,    82,    83,
      84,     0,     0,    71,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    72,    73,    74,     0,     0,     0,     0,
       0,     0,     0,     0,    75,     0,     0,     0,     0,    76,
       0,    77,     0,     0,     0,     0,     0,     0,     0,    78,
       0,     0,     0,     0,     0,     0,     0,   124,     0,    79,
       0,    80,     0,     0,   171,   172,     0,     0,    81,   127,
      82,    83,    84,   128,     0,     0,     0,   129,    70,   130,
       0,   131,   132,     0,     0,     0,     0,     0,     0,     0,
     133,   134,   135,     0,   136,     0,     0,     0,   137,     0,
       0,     0,   138,     0,     0,   139,    72,    73,    74,     0,
       0,     0,     0,     0,   140,     0,   141,    75,     0,     0,
       0,   142,    76,   143,    77,   144,     0,     0,     0,     0,
       0,     0,    78,     0,   145,   146,   147,   148,     0,     0,
       0,     0,    79,     0,    80,   149,   150,     0,     0,     0,
       0,    81,   151,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   186,   181,   103,   104,    43,    18,   199,   105,   200,
     199,   317,   204,   369,   374,   204,   113,    55,    56,   386,
     200,   476,    60,   147,   148,     3,    64,   416,   174,   175,
     398,    43,   200,     3,     5,    11,     5,   217,   105,    11,
     214,   420,   109,    55,    56,     0,   113,    85,    60,   217,
      11,    11,    64,    14,    11,   234,   214,     4,   124,    97,
      98,   234,    19,    20,    11,     6,   560,   105,    11,    59,
      27,    14,   118,    85,   198,   113,   455,    19,    20,   176,
      21,    22,    23,    17,    18,    29,    98,   211,   280,   135,
     104,   191,    56,    40,    43,    92,    44,   164,     6,   199,
      17,    18,   127,   118,   204,   102,   298,     6,   318,   134,
     207,   321,   126,    21,    22,    23,   193,   214,    19,    20,
     135,    85,    21,    22,    23,   126,   317,     4,    11,   485,
     214,    14,    15,    82,    11,   502,    25,   317,    43,   129,
     207,    54,   120,   121,    88,   513,   124,   185,   186,   317,
     120,   121,    65,   125,   132,   131,    11,    14,   129,   119,
     129,   105,   132,   657,   125,   659,    11,   622,    70,   207,
     208,   128,   119,   120,   121,   187,    43,    82,   438,   191,
     280,   193,   125,   195,   308,   132,    98,   199,   367,   369,
     124,   132,   204,    82,   367,    40,   208,    86,   298,   560,
     125,   369,   214,   463,   383,    11,   131,   124,   418,   206,
     383,   112,   386,    19,    20,    82,   362,   125,   403,   404,
      52,   406,   407,    55,   132,   222,   131,   616,   386,   596,
     597,    12,   592,   132,   133,   427,   119,   429,    19,    20,
     429,   483,   119,   120,   121,     5,    98,   438,     8,   491,
     435,   430,   437,   250,   251,   132,    94,   430,   438,   126,
     272,   273,    66,   442,   119,   120,   121,    94,   459,   442,
     438,   462,   463,    98,   119,   120,   121,   132,   316,   459,
     125,    38,   462,   463,   673,   641,   124,   132,   126,   386,
       9,   459,    11,     3,   462,   463,   657,   124,   659,   126,
     312,   480,   386,   483,   478,   485,   127,   480,   305,   489,
     490,   491,   309,   492,    31,   483,   416,   485,   503,   492,
     478,   489,   490,   491,   448,   631,   364,   427,   502,   429,
     414,   128,   129,   345,   125,   347,   420,   414,   129,   423,
     131,    52,   426,   420,   502,   422,   423,   414,    11,   426,
      20,   348,   364,   420,   120,   121,    19,    20,   124,    67,
      30,   120,   121,   120,   121,   128,   132,   379,   380,   469,
     382,   455,   472,   132,   386,   132,   124,    11,   455,   125,
     504,   478,   479,   507,    54,   686,    56,   125,   455,   513,
     691,   129,   389,   131,   478,    65,    59,   409,   436,   437,
     128,   671,   414,   125,   416,   502,    40,   129,   420,   124,
     422,   423,   479,   425,   426,   685,   686,   429,   502,   120,
     121,   691,   596,   597,   436,   437,    21,    22,    11,   621,
      13,    14,   621,    39,    40,   614,    19,    20,   596,   597,
     631,   614,    20,   455,   623,    20,    21,   531,   125,   387,
     623,   631,    20,    21,   392,     7,   122,   104,   396,    11,
     645,   641,     3,   631,   476,     3,   478,   391,    43,   393,
     394,   395,   124,   641,   125,   399,   400,   124,   129,   126,
      11,   124,    13,   126,   131,   119,   120,   121,   131,   124,
     502,   116,   117,    11,    95,    13,    14,    15,   132,   596,
     597,    19,    20,    48,   628,   125,    95,    82,   124,   129,
     434,   124,   596,   597,    11,    12,   616,    84,   530,   531,
      81,   621,    19,    20,    21,    22,   124,   565,     8,     9,
      10,    11,    64,    13,    14,    15,    16,    17,    18,    19,
      20,   114,   115,   125,    95,   120,   121,   129,   560,   130,
     125,   125,   120,   121,   129,   129,   126,   132,    11,    12,
      13,   124,    42,    14,   132,   577,    19,    20,    21,    22,
     125,   125,   125,   673,   129,   129,   129,   125,    58,   125,
     504,   129,   125,   129,   596,   597,   129,   131,   512,   125,
      12,   515,   516,   129,    21,    22,    76,    19,    20,    21,
      22,   131,   125,   125,   616,    12,   129,   129,   132,   621,
     622,    35,    19,    20,    21,    22,   125,    21,    22,   125,
     129,   633,   102,   129,   124,    11,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    20,
      21,    22,    24,    81,   124,   657,    28,   659,   581,   582,
      32,    33,    34,   665,    36,    37,   147,   148,    81,   130,
     133,   673,   131,    45,    46,    47,   131,    49,   130,   125,
     131,    53,   131,   131,   131,    57,    58,   131,    60,    61,
      62,    63,   134,   607,   134,   129,   126,    69,    81,    71,
      72,   126,   125,   129,    76,    77,    78,    79,    80,   131,
     131,   131,   113,    95,    35,    87,    35,    89,    90,    91,
      92,     9,   129,   113,   124,    97,   124,    99,   100,   101,
     102,     3,   125,    12,   106,   107,   108,   109,   110,   126,
      19,    20,   130,   113,   129,    24,   125,   113,   129,    28,
       3,   104,   124,    32,    33,    34,   111,    36,    37,   126,
     132,   124,   124,    50,   124,   119,    45,    46,    47,   127,
      49,   135,   118,     7,    53,   136,   127,   119,    57,   124,
      96,    60,    61,    62,    63,    14,   130,   127,   127,   127,
      69,   127,    71,    72,    35,   127,   129,    76,    77,    78,
      79,    80,   129,   131,   135,   127,   124,   127,    87,     3,
      89,    90,    91,    92,   125,   130,   129,   131,    97,   115,
      99,   100,   101,    18,    31,    12,    85,   106,   107,   108,
     109,   110,    19,    20,    64,    98,    60,    24,   113,   475,
     478,    28,   207,   621,   348,    32,    33,    34,   204,    36,
      37,   429,   549,   132,   402,   251,   685,   194,    45,    46,
      47,   417,    49,   373,   148,   405,    53,   251,   462,   459,
      57,   251,   489,    60,    61,    62,    63,   490,   657,   466,
     637,   633,    69,   659,    71,    72,   468,   530,   425,    76,
      77,    78,    79,    80,   409,   422,    -1,   347,    -1,    -1,
      87,    -1,    89,    90,    91,    92,    -1,    -1,    -1,    -1,
      97,    -1,    99,   100,   101,    -1,    -1,    -1,    -1,   106,
     107,   108,   109,   110,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    -1,    -1,    -1,
      -1,    -1,    -1,    27,    -1,   132,    -1,    -1,    32,    33,
      34,    -1,    36,    -1,    -1,    -1,    -1,    41,    42,    -1,
      -1,    45,    46,    47,    -1,    49,    50,    -1,    -1,    53,
      -1,    -1,    -1,    57,    58,    59,    60,    61,    62,    63,
      -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,
      94,    -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,
      -1,    -1,   106,   107,   108,   109,   110,   111,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,    -1,
     124,    -1,   126,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,
      -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    -1,    -1,    -1,    -1,    -1,    42,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    58,    59,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    -1,
      -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,
      -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,    -1,   124,
      -1,   126,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,
      -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,
      36,    -1,    -1,    -1,    -1,    -1,    42,    -1,    -1,    45,
      46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,
      -1,    57,    58,    59,    60,    61,    62,    63,    -1,    -1,
      -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,
      -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,
      -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,
     106,   107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,
     126,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,    -1,
      27,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,
      57,    58,    59,    60,    61,    62,    63,    -1,    -1,    -1,
      -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,
      87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,
      97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,   126,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,
      -1,    -1,    -1,    -1,    42,    -1,    -1,    45,    46,    47,
      -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,
      58,    59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,
      68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,
      78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,
      -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,
      -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,   107,
     108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,   126,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    68,
      -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,    -1,
      89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   124,    -1,   126,     8,     9,
      10,    11,    -1,    13,    14,    15,    16,    17,    18,    19,
      20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    58,    -1,
      -1,    11,    12,    13,    14,    15,    -1,    -1,    -1,    19,
      20,    -1,    -1,    73,    24,    -1,    76,    -1,    28,    -1,
      -1,    -1,    32,    33,    34,    -1,    36,    37,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    45,    46,    47,    -1,    49,
      -1,    -1,   102,    53,    -1,    -1,    -1,    57,    -1,    -1,
      60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,    69,
      -1,    71,    72,    11,   124,    -1,    76,    77,    78,    79,
      80,    19,    20,    -1,    -1,    -1,    -1,    87,    -1,    89,
      90,    91,    92,    -1,    -1,    33,    -1,    97,    -1,    99,
     100,   101,    -1,    -1,    -1,    -1,   106,   107,   108,   109,
     110,    -1,    -1,    51,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    61,    62,    63,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    72,    -1,    -1,    -1,    -1,    77,
      -1,    79,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    87,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    12,    -1,    97,
      -1,    99,    -1,    -1,    19,    20,    -1,    -1,   106,    24,
     108,   109,   110,    28,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    -1,    -1,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    -1,    69,    -1,    71,    72,    -1,    -1,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,
      -1,    -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,
      -1,   106,   107,   108,   109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   138,   139,   140,   295,   139,     0,
     140,   141,   124,   142,   143,    11,    14,   125,   144,   145,
     297,    44,   125,   145,   126,    20,    30,    54,    56,    65,
     146,   147,   148,    14,    70,    98,    98,    66,    98,     3,
     148,   127,    31,    55,   149,   150,   161,   162,    27,   128,
     163,   164,   295,   297,    52,    67,   153,   154,   128,   128,
     129,   124,    59,   155,   156,   158,   159,   160,   295,   297,
      33,    51,    61,    62,    63,    72,    77,    79,    87,    97,
      99,   106,   108,   109,   110,   151,   152,   166,   168,   209,
     222,   295,   297,   164,   125,   128,   158,    59,   129,   124,
      20,   152,     3,   120,   121,   124,   132,   194,   195,   288,
     290,   291,   292,   124,   194,   295,   160,   125,   122,    38,
     181,   194,   288,   288,    12,    19,    20,    24,    28,    32,
      34,    36,    37,    45,    46,    47,    49,    53,    57,    60,
      69,    71,    76,    78,    80,    89,    90,    91,    92,   100,
     101,   107,   167,   169,   170,   197,   201,   202,   203,   218,
     219,   220,   221,   222,   291,   295,    29,    88,   105,   293,
       3,    19,    20,   197,   120,   121,   289,    54,    65,   294,
     169,     3,   143,   157,   124,   131,   131,   124,    48,    95,
      95,   124,    84,   124,    81,   124,    64,    95,    94,   124,
     126,   227,   228,   247,   124,   227,   125,   129,   130,   226,
     228,   229,    17,    18,   124,   197,    14,   124,   165,   289,
     289,   291,   125,     8,     9,    10,    13,    14,    15,    16,
      17,    18,    19,    20,    42,    58,    76,   102,   124,   210,
     211,   213,   214,   215,   253,   286,   287,   297,   298,   299,
      21,    22,   183,   184,    12,    19,    20,    21,    22,   204,
     205,   206,   295,    12,    19,    20,   204,   295,   125,   277,
     278,   297,    35,   124,   119,   178,   180,   192,   198,   288,
     297,   119,   283,   284,   285,   286,   297,   203,   279,   280,
     297,   228,    40,   174,   175,   177,   192,   198,   297,    11,
      19,    20,    27,    32,    41,    42,    50,    53,    59,    68,
      71,    74,    83,    93,   111,   119,   124,   126,   167,   196,
     211,   219,   230,   231,   232,   233,   234,   235,   236,   237,
     238,   246,   247,   248,   249,   250,   252,   254,   255,   264,
     265,   267,   269,   270,   271,    81,   174,    81,     3,   194,
     170,   295,   297,   228,    76,   124,   171,   172,   197,   213,
     214,   290,   291,   297,   130,   133,    27,    42,   119,   126,
     238,   239,   240,   241,   242,   243,   244,   245,   194,   131,
     131,   210,   212,   130,    17,    18,   124,    20,    21,    43,
      82,   185,   186,   194,   207,   208,    20,   185,   194,   207,
     208,   125,   129,   131,   131,   131,   131,   131,   125,   129,
     297,   281,   282,   297,   134,   125,   129,   199,   200,   198,
     134,   125,   129,   126,   125,   129,   126,    81,   125,   129,
      43,    82,   275,   276,   198,   131,   131,   131,   113,    95,
      35,   194,    35,   228,   194,     9,   297,     9,    39,    40,
     295,   233,   226,   226,   127,   134,   129,   116,   117,   223,
     114,   115,   224,   113,   118,   135,   268,   124,   124,   296,
     297,   125,   296,   181,   194,     3,   173,   125,   129,   289,
     130,   295,   297,   113,   210,   129,   240,   125,   129,   223,
     224,   113,     3,    13,   297,   297,     7,   216,   217,   297,
     210,   171,   124,   131,   229,   194,   275,   229,   275,   131,
     275,   275,   104,   229,   104,   182,   182,   275,   275,   111,
     187,   188,   184,   204,   204,   205,   204,   204,   278,   125,
     129,   126,   193,   197,   214,   286,   297,     4,   180,   201,
     226,   193,   285,   214,   286,   280,   214,   286,   198,     4,
     177,   210,   275,   204,   237,   124,    50,   210,   228,   256,
     124,   257,   258,   259,   125,   131,   127,   193,   119,   235,
     236,   237,   135,   118,    73,   251,   252,   136,   272,   273,
     272,   288,   288,   165,   216,   172,   197,   210,   244,   240,
     127,   119,   242,   243,   244,   210,   124,   124,     7,   125,
     171,    20,   204,   275,    21,    22,   275,   182,   275,   275,
      96,   282,    14,   214,   130,    14,   176,   127,   127,   127,
     127,   176,   266,    35,   119,   260,   261,   298,   299,   295,
     127,   129,   135,   131,   274,   297,   125,   129,   125,   200,
     200,   129,   171,   171,   125,   131,   275,   124,   127,   127,
     210,   130,   179,   180,   175,   216,   210,   129,   125,   129,
     225,   228,   125,   233,   274,   131,   273,   240,   125,   125,
     204,   189,     5,   129,     5,   260,   261,    25,    82,    86,
     262,   263,   297,     6,    23,   132,   190,   191,   206,   180,
     125,   190,   125,   191,   133
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   137,   138,   138,   139,   139,   141,   140,   142,   142,
     143,   143,   144,   144,   145,   145,   145,   146,   146,   147,
     147,   148,   148,   148,   148,   148,   149,   149,   150,   151,
     151,   152,   152,   152,   152,   152,   152,   153,   153,   154,
     154,   155,   155,   156,   156,   157,   157,   158,   159,   159,
     160,   160,   160,   161,   161,   162,   162,   162,   163,   163,
     164,   164,   164,   165,   166,   166,   167,   167,   167,   167,
     168,   168,   168,   168,   169,   169,   170,   170,   170,   170,
     170,   171,   171,   172,   172,   172,   172,   172,   172,   173,
     172,   174,   174,   175,   175,   175,   176,   176,   177,   177,
     177,   177,   178,   178,   178,   179,   179,   180,   180,   180,
     181,   182,   182,   183,   183,   184,   184,   184,   184,   184,
     184,   184,   184,   184,   184,   184,   184,   184,   184,   185,
     185,   186,   186,   186,   187,   187,   189,   188,   190,   190,
     191,   191,   191,   191,   192,   192,   193,   193,   193,   194,
     195,   196,   197,   198,   199,   200,   201,   201,   202,   202,
     202,   202,   202,   202,   202,   202,   202,   203,   203,   203,
     203,   203,   203,   203,   203,   203,   203,   203,   203,   203,
     204,   204,   205,   206,   206,   207,   207,   207,   208,   208,
     209,   209,   210,   210,   211,   211,   211,   212,   211,   213,
     213,   213,   213,   213,   213,   213,   214,   214,   214,   214,
     214,   214,   214,   214,   214,   214,   215,   215,   215,   216,
     216,   217,   217,   218,   218,   219,   219,   219,   219,   219,
     219,   219,   219,   219,   219,   219,   219,   219,   219,   219,
     219,   219,   220,   220,   220,   221,   221,   221,   221,   221,
     221,   222,   222,   222,   222,   222,   222,   222,   222,   222,
     222,   222,   222,   222,   222,   223,   223,   224,   224,   225,
     225,   226,   226,   227,   227,   227,   228,   228,   229,   229,
     230,   230,   231,   232,   232,   232,   232,   233,   233,   234,
     234,   235,   235,   236,   236,   237,   237,   238,   238,   238,
     238,   238,   238,   238,   238,   238,   239,   239,   239,   239,
     239,   240,   240,   241,   241,   242,   242,   243,   243,   244,
     244,   245,   245,   246,   247,   248,   248,   249,   250,   250,
     251,   251,   252,   253,   253,   254,   254,   254,   255,   255,
     256,   257,   257,   258,   259,   260,   260,   261,   262,   262,
     263,   263,   263,   264,   264,   264,   266,   265,   267,   267,
     267,   268,   268,   268,   268,   269,   269,   270,   270,   271,
     271,   272,   272,   273,   273,   274,   274,   275,   275,   276,
     276,   277,   277,   278,   279,   279,   280,   280,   281,   281,
     282,   282,   283,   284,   284,   285,   285,   285,   285,   285,
     285,   286,   286,   287,   288,   288,   288,   288,   288,   289,
     289,   289,   290,   291,   292,   293,   293,   293,   293,   294,
     294,   294,   295,   295,   296,   296,   297,   298,   299
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     9,     0,     1,
       3,     2,     1,     2,     1,     4,     1,     0,     1,     1,
       2,     2,     2,     2,     2,     2,     0,     1,     3,     1,
       2,     1,     1,     1,     3,     2,     1,     0,     1,     3,
       2,     0,     1,     1,     2,     0,     1,     4,     1,     3,
       1,     3,     1,     0,     1,     3,     3,     2,     1,     3,
       1,     3,     1,     3,     4,     7,     1,     4,     2,     2,
       3,     3,     6,     6,     1,     3,     1,     3,     3,     4,
       4,     1,     3,     1,     3,     1,     1,     1,     3,     0,
       3,     0,     1,     1,     3,     6,     0,     2,     3,     2,
       3,     1,     1,     3,     6,     1,     3,     2,     1,     1,
       5,     0,     1,     1,     3,     1,     2,     3,     4,     4,
       5,     4,     3,     3,     3,     3,     4,     3,     3,     1,
       2,     3,     5,     4,     0,     1,     0,     6,     1,     2,
       1,     1,     1,     3,     1,     3,     1,     1,     3,     1,
       2,     2,     2,     3,     0,     2,     1,     1,     1,     4,
       4,     4,     6,     6,     1,     4,     3,     1,     1,     3,
       3,     3,     5,     5,     3,     5,     5,     1,     3,     3,
       1,     3,     1,     1,     1,     1,     3,     3,     1,     3,
       4,     7,     1,     2,     1,     1,     3,     0,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     3,     4,
       2,     2,     3,     3,     6,     6,     1,     1,     1,     1,
       2,     1,     1,     1,     1,     1,     1,     2,     2,     1,
       1,     2,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     2,     1,     4,     4,     5,     4,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     0,
       1,     0,     1,     0,     1,     1,     3,     5,     1,     2,
       1,     1,     1,     1,     1,     3,     5,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     1,     1,
       1,     3,     1,     1,     1,     2,     1,     1,     3,     5,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     2,     2,     2,     2,     2,     3,     1,     1,
       1,     1,     1,     1,     1,     2,     1,     2,     3,     3,
       1,     1,     1,     3,     5,     1,     3,     3,     0,     1,
       1,     1,     1,     1,     1,     1,     0,     5,     2,     3,
       5,     1,     2,     2,     3,     1,     1,     3,     5,     4,
       4,     1,     3,     2,     3,     1,     3,     0,     1,     1,
       2,     1,     3,     1,     1,     3,     4,     4,     1,     3,
       4,     4,     1,     1,     3,     1,     4,     4,     1,     1,
       3,     1,     1,     1,     0,     2,     1,     2,     2,     0,
       2,     2,     3,     2,     4,     0,     1,     1,     1,     0,
       1,     1,     1,     1,     0,     1,     1,     1,     1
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
#line 342 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2091 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 345 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2097 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 343 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2103 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 343 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2109 "asn1p_y.c"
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
#line 505 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2381 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 508 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2389 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 514 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2399 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 519 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2408 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 536 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2414 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 541 "asn1p_y.y"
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

		(yyval.a_module)->ModuleName = (yyvsp[-8].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-6].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-4].a_module_flags);
	}
#line 2437 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 566 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2443 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 567 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2449 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 571 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2457 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 574 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2465 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 580 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2476 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 586 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2487 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 595 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2496 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 599 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2505 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 603 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2514 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 613 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2520 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 614 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2528 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 623 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2536 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 626 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2544 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 635 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2552 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 638 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2560 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 641 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2568 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 644 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2576 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 648 "asn1p_y.y"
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
#line 2598 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 671 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2604 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 672 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2612 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 681 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2627 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 694 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2635 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 697 "asn1p_y.y"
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
#line 2650 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 714 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2663 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 722 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2676 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 737 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2689 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 745 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2700 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 751 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2713 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 763 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2723 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 776 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2729 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 780 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2741 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 790 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2749 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 796 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2755 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 800 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2765 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 805 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2774 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 812 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2780 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 813 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2793 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 824 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2806 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 835 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2816 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 840 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2825 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 847 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2836 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 853 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2847 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 859 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2858 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 869 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2864 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 870 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2878 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 882 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2886 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 885 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2894 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 888 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2904 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 896 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2914 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 901 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2923 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 908 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2934 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 914 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2945 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 920 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2956 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 929 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2962 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 932 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 2975 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 940 "asn1p_y.y"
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
#line 2997 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 970 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3009 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 980 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3022 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 988 "asn1p_y.y"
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
#line 3053 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1014 "asn1p_y.y"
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
#line 3079 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1047 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3091 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1054 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3103 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1071 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3114 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1078 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3125 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1087 "asn1p_y.y"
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
#line 3141 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1098 "asn1p_y.y"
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
#line 3156 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1111 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3166 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1116 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3176 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1121 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3186 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1126 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3197 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1132 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3208 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1141 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3218 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1146 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3227 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1154 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3238 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: TagBeforeTag  */
#line 1160 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3246 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: SimpleValue  */
#line 1163 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3259 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: DefinedValue  */
#line 1171 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3272 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: Identifier ':' Value  */
#line 1179 "asn1p_y.y"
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
#line 3291 "asn1p_y.c"
    break;

  case 89: /* $@2: %empty  */
#line 1193 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3297 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: '{' $@2 Opaque  */
#line 1193 "asn1p_y.y"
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
#line 3314 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: %empty  */
#line 1222 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3320 "asn1p_y.c"
    break;

  case 92: /* optComponentTypeLists: ComponentTypeLists  */
#line 1223 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3326 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentType  */
#line 1226 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3336 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1231 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3348 "asn1p_y.c"
    break;

  case 95: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1238 "asn1p_y.y"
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
#line 3363 "asn1p_y.c"
    break;

  case 96: /* optVersionNumber: %empty  */
#line 1252 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3369 "asn1p_y.c"
    break;

  case 97: /* optVersionNumber: "number" ':'  */
#line 1253 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3375 "asn1p_y.c"
    break;

  case 98: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1257 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3388 "asn1p_y.c"
    break;

  case 99: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1265 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3399 "asn1p_y.c"
    break;

  case 100: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1271 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3412 "asn1p_y.c"
    break;

  case 101: /* ComponentType: ExtensionAndException  */
#line 1279 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3420 "asn1p_y.c"
    break;

  case 102: /* AlternativeTypeLists: AlternativeType  */
#line 1285 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3430 "asn1p_y.c"
    break;

  case 103: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1290 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3442 "asn1p_y.c"
    break;

  case 104: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1301 "asn1p_y.y"
                                                                                                             {
		asn1p_expr_t *m;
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
			asn1p_expr_add((yyval.a_expr), m);
		}
		asn1p_expr_free((yyvsp[-1].a_expr));
	}
#line 3464 "asn1p_y.c"
    break;

  case 105: /* AlternativeGroupTypes: AlternativeType  */
#line 1321 "asn1p_y.y"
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
#line 3480 "asn1p_y.c"
    break;

  case 106: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1332 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3494 "asn1p_y.c"
    break;

  case 107: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1344 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3505 "asn1p_y.c"
    break;

  case 108: /* AlternativeType: ExtensionAndException  */
#line 1350 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3513 "asn1p_y.c"
    break;

  case 109: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1353 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3522 "asn1p_y.c"
    break;

  case 110: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1360 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3534 "asn1p_y.c"
    break;

  case 111: /* optUNIQUE: %empty  */
#line 1370 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3540 "asn1p_y.c"
    break;

  case 112: /* optUNIQUE: TOK_UNIQUE  */
#line 1371 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3546 "asn1p_y.c"
    break;

  case 113: /* FieldSpec: ClassField  */
#line 1375 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3558 "asn1p_y.c"
    break;

  case 114: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1382 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3567 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference  */
#line 1392 "asn1p_y.y"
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
#line 3582 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1402 "asn1p_y.y"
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
#line 3597 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1413 "asn1p_y.y"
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
#line 3613 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1426 "asn1p_y.y"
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
#line 3628 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1442 "asn1p_y.y"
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
#line 3654 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1468 "asn1p_y.y"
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
#line 3681 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1497 "asn1p_y.y"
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
#line 3697 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1510 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3711 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1521 "asn1p_y.y"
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
#line 3726 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1533 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3740 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1544 "asn1p_y.y"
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
#line 3755 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1556 "asn1p_y.y"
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
#line 3781 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1579 "asn1p_y.y"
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
#line 3796 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1591 "asn1p_y.y"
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
#line 3811 "asn1p_y.c"
    break;

  case 130: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1605 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3820 "asn1p_y.c"
    break;

  case 131: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1612 "asn1p_y.y"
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
#line 3845 "asn1p_y.c"
    break;

  case 132: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1632 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3858 "asn1p_y.c"
    break;

  case 133: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1640 "asn1p_y.y"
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
#line 3877 "asn1p_y.c"
    break;

  case 134: /* optWithSyntax: %empty  */
#line 1657 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3883 "asn1p_y.c"
    break;

  case 135: /* optWithSyntax: WithSyntax  */
#line 1658 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3891 "asn1p_y.c"
    break;

  case 136: /* $@3: %empty  */
#line 1665 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3897 "asn1p_y.c"
    break;

  case 137: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1667 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3905 "asn1p_y.c"
    break;

  case 138: /* WithSyntaxList: WithSyntaxToken  */
#line 1673 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3914 "asn1p_y.c"
    break;

  case 139: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1677 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3923 "asn1p_y.c"
    break;

  case 140: /* WithSyntaxToken: TOK_whitespace  */
#line 1684 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3932 "asn1p_y.c"
    break;

  case 141: /* WithSyntaxToken: TOK_Literal  */
#line 1688 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3946 "asn1p_y.c"
    break;

  case 142: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1697 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3955 "asn1p_y.c"
    break;

  case 143: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1701 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3963 "asn1p_y.c"
    break;

  case 144: /* ExtensionAndException: "..."  */
#line 1707 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3976 "asn1p_y.c"
    break;

  case 145: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1715 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3990 "asn1p_y.c"
    break;

  case 148: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1734 "asn1p_y.y"
                                 {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4000 "asn1p_y.c"
    break;

  case 150: /* TaggedType: optTag UntaggedType  */
#line 1744 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4011 "asn1p_y.c"
    break;

  case 151: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1753 "asn1p_y.y"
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
#line 4035 "asn1p_y.c"
    break;

  case 152: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1775 "asn1p_y.y"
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
#line 4059 "asn1p_y.c"
    break;

  case 153: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1797 "asn1p_y.y"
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
#line 4086 "asn1p_y.c"
    break;

  case 154: /* NSTD_IndirectMarker: %empty  */
#line 1822 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4095 "asn1p_y.c"
    break;

  case 155: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1829 "asn1p_y.y"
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
#line 4116 "asn1p_y.c"
    break;

  case 159: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1853 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4127 "asn1p_y.c"
    break;

  case 160: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1859 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4138 "asn1p_y.c"
    break;

  case 161: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1865 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4149 "asn1p_y.c"
    break;

  case 162: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1871 "asn1p_y.y"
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
#line 4168 "asn1p_y.c"
    break;

  case 163: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1885 "asn1p_y.y"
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
#line 4187 "asn1p_y.c"
    break;

  case 164: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1899 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4198 "asn1p_y.c"
    break;

  case 165: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1905 "asn1p_y.y"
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
#line 4215 "asn1p_y.c"
    break;

  case 166: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1917 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4227 "asn1p_y.c"
    break;

  case 167: /* ComplexTypeReference: TOK_typereference  */
#line 1932 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4240 "asn1p_y.c"
    break;

  case 168: /* ComplexTypeReference: TOK_capitalreference  */
#line 1940 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4253 "asn1p_y.c"
    break;

  case 169: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1948 "asn1p_y.y"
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
#line 4269 "asn1p_y.c"
    break;

  case 170: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1959 "asn1p_y.y"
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
#line 4285 "asn1p_y.c"
    break;

  case 171: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1974 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4294 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1978 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4304 "asn1p_y.c"
    break;

  case 173: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 1983 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4314 "asn1p_y.c"
    break;

  case 174: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1988 "asn1p_y.y"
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
#line 4338 "asn1p_y.c"
    break;

  case 175: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2013 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4347 "asn1p_y.c"
    break;

  case 176: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2017 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4356 "asn1p_y.c"
    break;

  case 177: /* ComplexTypeReference: TOK_typefromobject  */
#line 2025 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4365 "asn1p_y.c"
    break;

  case 178: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2029 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4374 "asn1p_y.c"
    break;

  case 179: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2033 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4383 "asn1p_y.c"
    break;

  case 180: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2040 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4396 "asn1p_y.c"
    break;

  case 181: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2048 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4408 "asn1p_y.c"
    break;

  case 183: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2061 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4417 "asn1p_y.c"
    break;

  case 184: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2066 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4426 "asn1p_y.c"
    break;

  case 185: /* FieldName: TOK_typefieldreference  */
#line 2075 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4436 "asn1p_y.c"
    break;

  case 186: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2080 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4446 "asn1p_y.c"
    break;

  case 187: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2085 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4456 "asn1p_y.c"
    break;

  case 188: /* DefinedObjectClass: TOK_capitalreference  */
#line 2093 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4466 "asn1p_y.c"
    break;

  case 189: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2099 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4477 "asn1p_y.c"
    break;

  case 190: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2114 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4490 "asn1p_y.c"
    break;

  case 191: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2123 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4504 "asn1p_y.c"
    break;

  case 193: /* Value: TOK_CONTAINING Value  */
#line 2136 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4515 "asn1p_y.c"
    break;

  case 196: /* NonContainingValue: Identifier ':' Value  */
#line 2147 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4528 "asn1p_y.c"
    break;

  case 197: /* $@4: %empty  */
#line 2155 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4534 "asn1p_y.c"
    break;

  case 198: /* NonContainingValue: '{' $@4 Opaque  */
#line 2155 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4545 "asn1p_y.c"
    break;

  case 199: /* SimpleValue: TOK_NULL  */
#line 2164 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4555 "asn1p_y.c"
    break;

  case 200: /* SimpleValue: TOK_FALSE  */
#line 2169 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4565 "asn1p_y.c"
    break;

  case 201: /* SimpleValue: TOK_TRUE  */
#line 2174 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4575 "asn1p_y.c"
    break;

  case 207: /* DefinedValue: TOK_valuefromobject  */
#line 2188 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4587 "asn1p_y.c"
    break;

  case 208: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2195 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4599 "asn1p_y.c"
    break;

  case 209: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2203 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4609 "asn1p_y.c"
    break;

  case 210: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2209 "asn1p_y.y"
                                          {
		asn1p_expr_t *list = NEW_EXPR();
		int i;
		checkmem(list);
		for(i = 1; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(i ? (((yyvsp[0].a_int) >> 4) & 0x7) : ((yyvsp[0].a_int) & 0xf));
			checkmem(p->value);
			asn1p_expr_add(list, p);
		}
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = list;
	}
#line 4632 "asn1p_y.c"
    break;

  case 211: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2227 "asn1p_y.y"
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
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = list;
	}
#line 4655 "asn1p_y.c"
    break;

  case 212: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2251 "asn1p_y.y"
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
#line 4674 "asn1p_y.c"
    break;

  case 213: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2265 "asn1p_y.y"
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
#line 4693 "asn1p_y.c"
    break;

  case 214: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2283 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4702 "asn1p_y.c"
    break;

  case 215: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2287 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4711 "asn1p_y.c"
    break;

  case 216: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2295 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4721 "asn1p_y.c"
    break;

  case 217: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2300 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4731 "asn1p_y.c"
    break;

  case 218: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2305 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4741 "asn1p_y.c"
    break;

  case 219: /* Opaque: OpaqueFirstToken  */
#line 2312 "asn1p_y.y"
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
#line 4757 "asn1p_y.c"
    break;

  case 220: /* Opaque: Opaque TOK_opaque  */
#line 2323 "asn1p_y.y"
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
#line 4774 "asn1p_y.c"
    break;

  case 222: /* OpaqueFirstToken: Identifier  */
#line 2338 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4783 "asn1p_y.c"
    break;

  case 223: /* BasicTypeId: TOK_NULL  */
#line 2344 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4789 "asn1p_y.c"
    break;

  case 225: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2350 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4795 "asn1p_y.c"
    break;

  case 226: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2351 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4801 "asn1p_y.c"
    break;

  case 227: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2352 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4807 "asn1p_y.c"
    break;

  case 228: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2353 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4813 "asn1p_y.c"
    break;

  case 229: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2354 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4819 "asn1p_y.c"
    break;

  case 230: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2355 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4825 "asn1p_y.c"
    break;

  case 231: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2356 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4831 "asn1p_y.c"
    break;

  case 232: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2357 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4837 "asn1p_y.c"
    break;

  case 233: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2358 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4843 "asn1p_y.c"
    break;

  case 234: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2359 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4849 "asn1p_y.c"
    break;

  case 235: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2360 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4855 "asn1p_y.c"
    break;

  case 236: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2361 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4861 "asn1p_y.c"
    break;

  case 237: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2362 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4867 "asn1p_y.c"
    break;

  case 238: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2363 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4873 "asn1p_y.c"
    break;

  case 239: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2364 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4879 "asn1p_y.c"
    break;

  case 242: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2373 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4885 "asn1p_y.c"
    break;

  case 243: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2374 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4891 "asn1p_y.c"
    break;

  case 244: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2375 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4897 "asn1p_y.c"
    break;

  case 245: /* BuiltinType: BasicTypeId  */
#line 2379 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4908 "asn1p_y.c"
    break;

  case 246: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2385 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4918 "asn1p_y.c"
    break;

  case 247: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2390 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4928 "asn1p_y.c"
    break;

  case 248: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2395 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4938 "asn1p_y.c"
    break;

  case 249: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2400 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4948 "asn1p_y.c"
    break;

  case 250: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2405 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4959 "asn1p_y.c"
    break;

  case 251: /* BasicString: TOK_BMPString  */
#line 2414 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4965 "asn1p_y.c"
    break;

  case 252: /* BasicString: TOK_GeneralString  */
#line 2415 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4974 "asn1p_y.c"
    break;

  case 253: /* BasicString: TOK_GraphicString  */
#line 2419 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4983 "asn1p_y.c"
    break;

  case 254: /* BasicString: TOK_IA5String  */
#line 2423 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4989 "asn1p_y.c"
    break;

  case 255: /* BasicString: TOK_ISO646String  */
#line 2424 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4995 "asn1p_y.c"
    break;

  case 256: /* BasicString: TOK_NumericString  */
#line 2425 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5001 "asn1p_y.c"
    break;

  case 257: /* BasicString: TOK_PrintableString  */
#line 2426 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5007 "asn1p_y.c"
    break;

  case 258: /* BasicString: TOK_T61String  */
#line 2427 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5016 "asn1p_y.c"
    break;

  case 259: /* BasicString: TOK_TeletexString  */
#line 2431 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5022 "asn1p_y.c"
    break;

  case 260: /* BasicString: TOK_UniversalString  */
#line 2432 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5028 "asn1p_y.c"
    break;

  case 261: /* BasicString: TOK_UTF8String  */
#line 2433 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5034 "asn1p_y.c"
    break;

  case 262: /* BasicString: TOK_VideotexString  */
#line 2434 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5043 "asn1p_y.c"
    break;

  case 263: /* BasicString: TOK_VisibleString  */
#line 2438 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5049 "asn1p_y.c"
    break;

  case 264: /* BasicString: TOK_ObjectDescriptor  */
#line 2439 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5055 "asn1p_y.c"
    break;

  case 269: /* optConstraint: %empty  */
#line 2451 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5061 "asn1p_y.c"
    break;

  case 271: /* optManyConstraints: %empty  */
#line 2456 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5067 "asn1p_y.c"
    break;

  case 273: /* optSizeOrConstraint: %empty  */
#line 2461 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5073 "asn1p_y.c"
    break;

  case 275: /* optSizeOrConstraint: SizeConstraint  */
#line 2463 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5081 "asn1p_y.c"
    break;

  case 276: /* Constraint: '(' ConstraintSpec ')'  */
#line 2469 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5089 "asn1p_y.c"
    break;

  case 277: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2473 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
		asn1p_value_free((yyvsp[-1].a_value));
    }
#line 5100 "asn1p_y.c"
    break;

  case 279: /* ManyConstraints: ManyConstraints Constraint  */
#line 2483 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5112 "asn1p_y.c"
    break;

  case 283: /* ElementSetSpecs: "..."  */
#line 2497 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5121 "asn1p_y.c"
    break;

  case 285: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2502 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5132 "asn1p_y.c"
    break;

  case 286: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2508 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5145 "asn1p_y.c"
    break;

  case 288: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2520 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5153 "asn1p_y.c"
    break;

  case 290: /* Unions: Unions UnionMark Intersections  */
#line 2527 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5161 "asn1p_y.c"
    break;

  case 292: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2534 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5169 "asn1p_y.c"
    break;

  case 294: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2542 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5177 "asn1p_y.c"
    break;

  case 296: /* Elements: '(' ElementSetSpec ')'  */
#line 2549 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5190 "asn1p_y.c"
    break;

  case 297: /* SubtypeElements: SingleValue  */
#line 2560 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5201 "asn1p_y.c"
    break;

  case 298: /* SubtypeElements: ContainedSubtype  */
#line 2566 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5212 "asn1p_y.c"
    break;

  case 301: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2579 "asn1p_y.y"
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
#line 5231 "asn1p_y.c"
    break;

  case 305: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2597 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5243 "asn1p_y.c"
    break;

  case 306: /* VSElementSetSpecs: "..."  */
#line 2607 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5252 "asn1p_y.c"
    break;

  case 308: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2612 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5263 "asn1p_y.c"
    break;

  case 309: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2618 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5276 "asn1p_y.c"
    break;

  case 310: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2627 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5287 "asn1p_y.c"
    break;

  case 312: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2637 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5295 "asn1p_y.c"
    break;

  case 314: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2644 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5303 "asn1p_y.c"
    break;

  case 316: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2651 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5311 "asn1p_y.c"
    break;

  case 318: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2658 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5319 "asn1p_y.c"
    break;

  case 320: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2665 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5332 "asn1p_y.c"
    break;

  case 322: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2677 "asn1p_y.y"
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
#line 5347 "asn1p_y.c"
    break;

  case 323: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2691 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5355 "asn1p_y.c"
    break;

  case 324: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2696 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5363 "asn1p_y.c"
    break;

  case 325: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2701 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5373 "asn1p_y.c"
    break;

  case 326: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2706 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5387 "asn1p_y.c"
    break;

  case 327: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2718 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5399 "asn1p_y.c"
    break;

  case 329: /* LowerEndValue: TOK_MIN  */
#line 2728 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5408 "asn1p_y.c"
    break;

  case 331: /* UpperEndValue: TOK_MAX  */
#line 2735 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5417 "asn1p_y.c"
    break;

  case 333: /* BitStringValue: TOK_bstring  */
#line 2743 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5427 "asn1p_y.c"
    break;

  case 334: /* BitStringValue: TOK_hstring  */
#line 2748 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5437 "asn1p_y.c"
    break;

  case 335: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2756 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5447 "asn1p_y.c"
    break;

  case 336: /* ContainedSubtype: DefinedUntaggedType  */
#line 2762 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5457 "asn1p_y.c"
    break;

  case 337: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2768 "asn1p_y.y"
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
#line 5472 "asn1p_y.c"
    break;

  case 338: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2785 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5480 "asn1p_y.c"
    break;

  case 339: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2788 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5490 "asn1p_y.c"
    break;

  case 343: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2796 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5496 "asn1p_y.c"
    break;

  case 344: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2798 "asn1p_y.y"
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
#line 5513 "asn1p_y.c"
    break;

  case 345: /* TypeConstraints: NamedConstraint  */
#line 2811 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5523 "asn1p_y.c"
    break;

  case 346: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2816 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5532 "asn1p_y.c"
    break;

  case 347: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2822 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5545 "asn1p_y.c"
    break;

  case 348: /* optPresenceConstraint: %empty  */
#line 2836 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5551 "asn1p_y.c"
    break;

  case 349: /* optPresenceConstraint: PresenceConstraint  */
#line 2837 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5557 "asn1p_y.c"
    break;

  case 350: /* PresenceConstraint: TOK_PRESENT  */
#line 2841 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5565 "asn1p_y.c"
    break;

  case 351: /* PresenceConstraint: TOK_ABSENT  */
#line 2844 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5573 "asn1p_y.c"
    break;

  case 352: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2847 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5581 "asn1p_y.c"
    break;

  case 356: /* $@5: %empty  */
#line 2862 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5587 "asn1p_y.c"
    break;

  case 357: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2862 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5600 "asn1p_y.c"
    break;

  case 358: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2873 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5613 "asn1p_y.c"
    break;

  case 359: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2881 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5624 "asn1p_y.c"
    break;

  case 360: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2887 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5638 "asn1p_y.c"
    break;

  case 361: /* ConstraintRangeSpec: ".."  */
#line 2899 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5644 "asn1p_y.c"
    break;

  case 362: /* ConstraintRangeSpec: ".." '<'  */
#line 2900 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5650 "asn1p_y.c"
    break;

  case 363: /* ConstraintRangeSpec: '<' ".."  */
#line 2901 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5656 "asn1p_y.c"
    break;

  case 364: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2902 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5662 "asn1p_y.c"
    break;

  case 365: /* TableConstraint: SimpleTableConstraint  */
#line 2905 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5670 "asn1p_y.c"
    break;

  case 366: /* TableConstraint: ComponentRelationConstraint  */
#line 2908 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5678 "asn1p_y.c"
    break;

  case 367: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2917 "asn1p_y.y"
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
#line 5696 "asn1p_y.c"
    break;

  case 368: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2931 "asn1p_y.y"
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
#line 5717 "asn1p_y.c"
    break;

  case 369: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2950 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5725 "asn1p_y.c"
    break;

  case 370: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 2958 "asn1p_y.y"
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
#line 5752 "asn1p_y.c"
    break;

  case 371: /* AtNotationList: AtNotationElement  */
#line 2983 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5763 "asn1p_y.c"
    break;

  case 372: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2989 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5776 "asn1p_y.c"
    break;

  case 373: /* AtNotationElement: '@' ComponentIdList  */
#line 3003 "asn1p_y.y"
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
#line 5792 "asn1p_y.c"
    break;

  case 374: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3014 "asn1p_y.y"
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
#line 5809 "asn1p_y.c"
    break;

  case 375: /* ComponentIdList: Identifier  */
#line 3030 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5817 "asn1p_y.c"
    break;

  case 376: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3033 "asn1p_y.y"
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
#line 5833 "asn1p_y.c"
    break;

  case 377: /* optMarker: %empty  */
#line 3053 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5842 "asn1p_y.c"
    break;

  case 378: /* optMarker: Marker  */
#line 3057 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5848 "asn1p_y.c"
    break;

  case 379: /* Marker: TOK_OPTIONAL  */
#line 3061 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5857 "asn1p_y.c"
    break;

  case 380: /* Marker: TOK_DEFAULT Value  */
#line 3065 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5866 "asn1p_y.c"
    break;

  case 381: /* IdentifierList: IdentifierElement  */
#line 3072 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5876 "asn1p_y.c"
    break;

  case 382: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3077 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5885 "asn1p_y.c"
    break;

  case 383: /* IdentifierElement: Identifier  */
#line 3083 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5897 "asn1p_y.c"
    break;

  case 384: /* NamedNumberList: NamedNumber  */
#line 3092 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5907 "asn1p_y.c"
    break;

  case 385: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3097 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5916 "asn1p_y.c"
    break;

  case 386: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3104 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5929 "asn1p_y.c"
    break;

  case 387: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3112 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5942 "asn1p_y.c"
    break;

  case 388: /* NamedBitList: NamedBit  */
#line 3122 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5952 "asn1p_y.c"
    break;

  case 389: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3127 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5961 "asn1p_y.c"
    break;

  case 390: /* NamedBit: Identifier '(' "number" ')'  */
#line 3134 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5974 "asn1p_y.c"
    break;

  case 391: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3142 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5987 "asn1p_y.c"
    break;

  case 392: /* Enumerations: UniverationList  */
#line 3152 "asn1p_y.y"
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
#line 6005 "asn1p_y.c"
    break;

  case 393: /* UniverationList: UniverationElement  */
#line 3167 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6015 "asn1p_y.c"
    break;

  case 394: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3172 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6024 "asn1p_y.c"
    break;

  case 395: /* UniverationElement: Identifier  */
#line 3179 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6036 "asn1p_y.c"
    break;

  case 396: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3186 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6049 "asn1p_y.c"
    break;

  case 397: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3194 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6062 "asn1p_y.c"
    break;

  case 398: /* UniverationElement: SignedNumber  */
#line 3202 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6074 "asn1p_y.c"
    break;

  case 399: /* UniverationElement: "..."  */
#line 3209 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6087 "asn1p_y.c"
    break;

  case 400: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3218 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		asn1p_value_free((yyvsp[0].a_value));
	}
#line 6101 "asn1p_y.c"
    break;

  case 401: /* SignedNumber: "number"  */
#line 3230 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6110 "asn1p_y.c"
    break;

  case 402: /* SignedNumber: "negative number"  */
#line 3234 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6119 "asn1p_y.c"
    break;

  case 403: /* RealValue: TOK_realnumber  */
#line 3241 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6128 "asn1p_y.c"
    break;

  case 404: /* optTag: %empty  */
#line 3272 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6134 "asn1p_y.c"
    break;

  case 405: /* optTag: Tag optJerInstructions  */
#line 3273 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 6143 "asn1p_y.c"
    break;

  case 406: /* optTag: TagBeforeTag  */
#line 3277 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 6152 "asn1p_y.c"
    break;

  case 407: /* optTag: TOK_jer_base64 optTag  */
#line 3281 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6162 "asn1p_y.c"
    break;

  case 408: /* optTag: TOK_jer_instruction optTag  */
#line 3286 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6172 "asn1p_y.c"
    break;

  case 409: /* optJerInstructions: %empty  */
#line 3294 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6178 "asn1p_y.c"
    break;

  case 410: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3295 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6188 "asn1p_y.c"
    break;

  case 411: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3300 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6198 "asn1p_y.c"
    break;

  case 412: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3312 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 6212 "asn1p_y.c"
    break;

  case 413: /* Tag: TagTypeValue TagPlicit  */
#line 3324 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6221 "asn1p_y.c"
    break;

  case 414: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3331 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6230 "asn1p_y.c"
    break;

  case 415: /* TagClass: %empty  */
#line 3337 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6236 "asn1p_y.c"
    break;

  case 416: /* TagClass: TOK_UNIVERSAL  */
#line 3338 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6242 "asn1p_y.c"
    break;

  case 417: /* TagClass: TOK_APPLICATION  */
#line 3339 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6248 "asn1p_y.c"
    break;

  case 418: /* TagClass: TOK_PRIVATE  */
#line 3340 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6254 "asn1p_y.c"
    break;

  case 419: /* TagPlicit: %empty  */
#line 3344 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6260 "asn1p_y.c"
    break;

  case 420: /* TagPlicit: TOK_IMPLICIT  */
#line 3345 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6266 "asn1p_y.c"
    break;

  case 421: /* TagPlicit: TOK_EXPLICIT  */
#line 3346 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6272 "asn1p_y.c"
    break;

  case 422: /* TypeRefName: TOK_typereference  */
#line 3350 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6281 "asn1p_y.c"
    break;

  case 423: /* TypeRefName: TOK_capitalreference  */
#line 3354 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6290 "asn1p_y.c"
    break;

  case 424: /* optIdentifier: %empty  */
#line 3362 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6296 "asn1p_y.c"
    break;

  case 425: /* optIdentifier: Identifier  */
#line 3363 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6304 "asn1p_y.c"
    break;

  case 426: /* Identifier: "identifier"  */
#line 3369 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6313 "asn1p_y.c"
    break;

  case 427: /* IdentifierAsReference: Identifier  */
#line 3376 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6323 "asn1p_y.c"
    break;

  case 428: /* IdentifierAsValue: IdentifierAsReference  */
#line 3383 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6331 "asn1p_y.c"
    break;


#line 6335 "asn1p_y.c"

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

#line 3387 "asn1p_y.y"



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

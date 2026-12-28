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


#line 233 "asn1p_y.c"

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
  YYSYMBOL_optObjectIdentifier = 143,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 144,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 145,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 146,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 147, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 148,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 149,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 150,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 151,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 152,           /* AssignmentList  */
  YYSYMBOL_Assignment = 153,               /* Assignment  */
  YYSYMBOL_optImports = 154,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 155,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 156,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 157,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 158,       /* AssignedIdentifier  */
  YYSYMBOL_SelectionOption = 159,          /* SelectionOption  */
  YYSYMBOL_ImportsBundle = 160,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 161,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 162,           /* ImportsElement  */
  YYSYMBOL_optExports = 163,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 164,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 165,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 166,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 167,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 168,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 169,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 170,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 171,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 172,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 173,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 174,          /* ActualParameter  */
  YYSYMBOL_175_2 = 175,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 176,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 177,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 178,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 179,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 180,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 181,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 182,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 183,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 184,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 185,                /* FieldSpec  */
  YYSYMBOL_ClassField = 186,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 187,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 188,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 189,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 190,               /* WithSyntax  */
  YYSYMBOL_191_3 = 191,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 192,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 193,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 194,    /* ExtensionAndException  */
  YYSYMBOL_ExceptionIdentification = 195,  /* ExceptionIdentification  */
  YYSYMBOL_Type = 196,                     /* Type  */
  YYSYMBOL_TaggedType = 197,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 198,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 199,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 200,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 201,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 202, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 203,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 204,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 205,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 206, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 207, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 208,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 209,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 210,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 211,          /* ValueAssignment  */
  YYSYMBOL_Value = 212,                    /* Value  */
  YYSYMBOL_NonContainingValue = 213,       /* NonContainingValue  */
  YYSYMBOL_214_4 = 214,                    /* $@4  */
  YYSYMBOL_SimpleValue = 215,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 216,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 217, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 218,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 219,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 220,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 221,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 222, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 223,              /* BuiltinType  */
  YYSYMBOL_BasicString = 224,              /* BasicString  */
  YYSYMBOL_UnionMark = 225,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 226,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 227,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 228,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 229,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 230,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 231,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 232,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 233,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 234,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 235,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 236,                   /* Unions  */
  YYSYMBOL_Intersections = 237,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 238,     /* IntersectionElements  */
  YYSYMBOL_Elements = 239,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 240,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 241,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 242,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 243,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 244,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 245,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 246,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 247,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 248,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 249,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 250,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 251,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 252,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 253,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 254,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 255,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 256,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 257,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 258,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 259,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 260,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 261,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 262,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 263,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 264,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 265,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 266,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 267,    /* UserDefinedConstraint  */
  YYSYMBOL_268_5 = 268,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 269,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 270,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 271,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 272,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 273, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 274,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 275,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 276,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 277,                /* optMarker  */
  YYSYMBOL_Marker = 278,                   /* Marker  */
  YYSYMBOL_IdentifierList = 279,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 280,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 281,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 282,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 283,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 284,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 285,             /* Enumerations  */
  YYSYMBOL_UniverationList = 286,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 287,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 288,             /* SignedNumber  */
  YYSYMBOL_RealValue = 289,                /* RealValue  */
  YYSYMBOL_optTag = 290,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 291,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 292,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 293,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 294,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 295,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 296,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 297,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 298,            /* optIdentifier  */
  YYSYMBOL_Identifier = 299,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 300,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 301         /* IdentifierAsValue  */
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
#define YYLAST   1870

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  138
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  164
/* YYNRULES -- Number of rules.  */
#define YYNRULES  433
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  703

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
       0,   502,   502,   505,   511,   516,   533,   533,   563,   564,
     568,   571,   577,   583,   592,   596,   600,   610,   611,   620,
     623,   632,   635,   638,   641,   645,   668,   669,   678,   691,
     694,   711,   719,   734,   742,   748,   760,   773,   774,   777,
     783,   789,   790,   793,   798,   805,   806,   819,   836,   837,
     850,   865,   870,   877,   883,   889,   895,   905,   906,   918,
     921,   924,   932,   937,   944,   950,   956,   962,   971,   974,
     982,  1012,  1022,  1030,  1056,  1089,  1096,  1113,  1120,  1129,
    1140,  1153,  1158,  1163,  1168,  1174,  1183,  1188,  1195,  1196,
    1202,  1205,  1213,  1221,  1235,  1235,  1264,  1265,  1268,  1273,
    1280,  1294,  1295,  1299,  1307,  1313,  1321,  1327,  1332,  1343,
    1363,  1374,  1386,  1392,  1395,  1402,  1412,  1413,  1417,  1424,
    1434,  1444,  1455,  1468,  1484,  1510,  1539,  1552,  1563,  1575,
    1586,  1598,  1621,  1633,  1646,  1647,  1654,  1674,  1682,  1699,
    1700,  1707,  1706,  1715,  1719,  1726,  1730,  1739,  1743,  1749,
    1757,  1773,  1774,  1776,  1783,  1786,  1795,  1817,  1839,  1864,
    1871,  1890,  1891,  1894,  1895,  1901,  1907,  1913,  1927,  1941,
    1947,  1959,  1974,  1982,  1990,  2001,  2016,  2020,  2025,  2030,
    2055,  2059,  2067,  2071,  2075,  2082,  2090,  2099,  2103,  2108,
    2117,  2122,  2127,  2135,  2141,  2156,  2165,  2177,  2178,  2187,
    2188,  2189,  2197,  2197,  2206,  2211,  2216,  2221,  2222,  2223,
    2224,  2228,  2230,  2237,  2245,  2251,  2269,  2293,  2307,  2325,
    2329,  2337,  2342,  2347,  2354,  2365,  2379,  2380,  2386,  2387,
    2392,  2393,  2394,  2395,  2396,  2397,  2398,  2399,  2400,  2401,
    2402,  2403,  2404,  2405,  2406,  2407,  2408,  2415,  2416,  2417,
    2421,  2427,  2432,  2437,  2442,  2447,  2456,  2457,  2461,  2465,
    2466,  2467,  2468,  2469,  2473,  2474,  2475,  2476,  2480,  2481,
    2488,  2488,  2489,  2489,  2493,  2494,  2498,  2499,  2503,  2504,
    2505,  2511,  2515,  2524,  2525,  2534,  2534,  2536,  2539,  2543,
    2544,  2550,  2561,  2562,  2568,  2569,  2575,  2576,  2583,  2584,
    2590,  2591,  2602,  2608,  2614,  2615,  2621,  2635,  2636,  2637,
    2639,  2649,  2653,  2654,  2660,  2669,  2678,  2679,  2685,  2686,
    2692,  2693,  2699,  2700,  2706,  2707,  2718,  2719,  2733,  2738,
    2743,  2748,  2760,  2769,  2770,  2776,  2777,  2782,  2785,  2790,
    2798,  2804,  2810,  2827,  2830,  2836,  2837,  2837,  2838,  2840,
    2853,  2858,  2864,  2878,  2879,  2883,  2886,  2889,  2897,  2898,
    2899,  2904,  2903,  2915,  2923,  2929,  2941,  2942,  2943,  2944,
    2947,  2950,  2959,  2973,  2992,  3000,  3025,  3031,  3045,  3056,
    3072,  3075,  3095,  3099,  3103,  3107,  3114,  3119,  3125,  3134,
    3139,  3146,  3154,  3164,  3169,  3176,  3184,  3194,  3209,  3214,
    3221,  3228,  3236,  3244,  3251,  3260,  3272,  3276,  3283,  3314,
    3315,  3319,  3323,  3328,  3336,  3337,  3342,  3354,  3366,  3373,
    3379,  3380,  3381,  3382,  3386,  3387,  3388,  3392,  3396,  3404,
    3405,  3411,  3418,  3425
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
  "ParsedGrammar", "ModuleList", "ModuleDefinition", "$@1",
  "optObjectIdentifier", "ObjectIdentifier", "ObjectIdentifierBody",
  "ObjectIdentifierElement", "optModuleDefinitionFlags",
  "ModuleDefinitionFlags", "ModuleDefinitionFlag", "optModuleBody",
  "ModuleBody", "AssignmentList", "Assignment", "optImports",
  "ImportsDefinition", "optImportsBundleSet", "ImportsBundleSet",
  "AssignedIdentifier", "SelectionOption", "ImportsBundle", "ImportsList",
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

#define YYPACT_NINF (-463)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-429)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      86,  -463,  -463,   184,    71,   184,  -463,  -463,   184,  -463,
    -463,   -78,    35,    73,  -463,  -463,  -463,  -463,    68,  -463,
      -2,   459,  -463,  -463,   127,   100,   119,   131,   179,   190,
     306,   459,  -463,   172,  -463,  -463,  -463,  -463,  -463,   318,
    -463,  -463,   365,    67,   319,  -463,   293,  -463,   236,  -463,
     297,  -463,   259,   264,  -463,   237,  1677,  -463,  -463,  -463,
     343,   323,   334,  -463,   299,   343,  -463,     0,  -463,   322,
     366,  -463,   484,  -463,  -463,  -463,  -463,  -463,  -463,  -463,
    -463,  -463,  -463,  -463,  -463,  -463,  1677,  -463,  -463,  -463,
    -463,  -463,    24,   170,  -463,  -463,  -463,  -463,  -463,   184,
     343,   342,   370,   394,  -463,    57,    52,    52,   732,   243,
     520,  -463,  1760,  -463,   363,   177,   732,   544,   157,  -463,
    -463,  -463,  -463,   430,  -463,  -463,  -463,  -463,  -463,   225,
     250,   436,   485,   482,  -463,   490,   455,  -463,  -463,  -463,
     504,   496,  -463,  -463,   541,   498,  -463,   560,   531,  -463,
    -463,   101,   125,  -463,  -463,  -463,  -463,   167,  -463,   497,
     503,  -463,    34,  -463,  -463,  -463,  -463,  -463,  1760,  -463,
    -463,  -463,  -463,   613,   506,   501,   502,  -463,   363,   363,
     499,  -463,  -463,  -463,   308,   549,  -463,  -463,   525,   518,
     524,   530,    21,   600,   512,  -463,   180,  -463,   117,   387,
     641,  -463,  -463,   503,   345,   927,   575,  -463,  -463,   345,
     576,    30,   732,   343,  -463,  -463,   503,  -463,  -463,   630,
     528,   526,  1047,  -463,  -463,  -463,  -463,    52,  -463,  -463,
    -463,  -463,  -463,  -463,  -463,  -463,  -463,   533,   536,   549,
    -463,  -463,  -463,  -463,  -463,  -463,  -463,  -463,  -463,  -463,
    -463,  -463,   539,    39,  -463,   651,  -463,   449,   332,   310,
    -463,  -463,   540,   546,  -463,  -463,   548,  -463,  -463,  -463,
    -463,   550,   552,   548,  -463,  -463,   313,  -463,  -463,   641,
     641,   538,   315,  -463,  -463,  -463,  -463,    52,   551,   555,
     564,  -463,  -463,   558,  -463,   357,  -463,   568,  -463,   615,
     571,   573,  -463,  -463,    40,    52,   566,   572,   579,   587,
     610,   677,    52,   678,  -463,   503,    52,  -463,  -463,   260,
     705,   514,  -463,   184,  1271,   503,  -463,  -463,   503,    47,
    -463,  -463,   585,   487,   494,  -463,   603,  -463,  -463,  -463,
    -463,  -463,   -33,    63,  -463,  -463,  -463,   593,  -463,  -463,
     598,  -463,   641,   599,   641,    57,   721,  -463,  -463,  -463,
    -463,   601,  -463,   360,  -463,  -463,  -463,  -463,  -463,   363,
     595,   343,  -463,   620,   549,   604,  1167,  -463,   609,   611,
     487,   494,  -463,   629,  -463,   740,   321,   641,  -463,   486,
     549,  -463,  -463,   630,  -463,   193,  -463,    52,  -463,    40,
     503,    40,    -9,    40,   154,   642,   642,    -9,    40,   634,
     518,   589,   589,   589,   589,   589,  -463,   641,  -463,   388,
    -463,   621,  1615,  -463,    87,  1760,   503,  -463,  1615,  -463,
     117,   488,  -463,   641,   488,    52,  -463,    50,   549,  -463,
    -463,  -463,    40,   589,   382,   500,  1479,  -463,   622,   699,
     549,  -463,  -463,  -463,  -463,  -463,   503,   625,   106,   626,
    -463,  -463,  -463,  1615,   638,  -463,  -463,  1479,  -463,  -463,
    1479,  1479,   617,   640,  1583,   624,   624,    52,  -463,  -463,
      52,  -463,  -463,   506,   486,  -463,   630,   824,   549,  -463,
    -463,  1375,  -463,  1167,   631,  -463,   643,  1375,  1375,  1375,
     549,  -463,   645,   646,  -463,   760,  -463,  -463,  -463,   399,
     630,   302,    83,  -463,  -463,   503,  -463,   592,  -463,  -463,
      40,   -15,  -463,    40,    40,  -463,  -463,   676,  -463,  -463,
    -463,   548,   548,  -463,   548,   548,  -463,  -463,   641,   570,
    -463,   644,  -463,  -463,  -463,   759,  -463,  -463,  -463,  -463,
    -463,   648,   652,  -463,   654,   655,  -463,   759,  -463,  -463,
    -463,   548,  -463,  -463,   739,  -463,  -463,  -463,    19,  -463,
    -463,  -463,  -463,   184,  -463,   656,   657,   494,  -463,  -463,
    -463,   650,  -463,  -463,  -463,    28,   402,  -463,   446,  -463,
    -463,  -463,   760,  -463,  -463,  -463,  -463,  -463,  -463,   658,
     494,  -463,  -463,  -463,   630,   630,  -463,  -463,   448,   659,
     548,  -463,  -463,  -463,  -463,    40,  -463,  -463,   665,  -463,
     668,   669,   549,   667,   180,  -463,  -463,  -463,  -463,   118,
     486,   549,   670,   469,  -463,  -463,   503,   673,  -463,  1271,
    -463,   641,   674,  -463,  -463,   624,  -463,  -463,  -463,  1167,
     470,   475,  -463,   589,  -463,  -463,  -463,  -463,  -463,  -463,
      20,  -463,    23,   760,  -463,   641,  -463,   641,    15,  -463,
    -463,  -463,   674,   641,  -463,  -463,  -463,  -463,   548,    54,
    -463,   180,  -463,   476,  -463,  -463,  -463,  -463,  -463,  -463,
    -463,  -463,  -463,    54,   408,  -463,  -463,  -463,  -463,   113,
    -463,  -463,  -463
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   427,   428,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   431,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    57,     0,     0,    27,    37,    58,     0,    61,
       0,    62,    64,    66,     7,    41,     0,    38,    60,    59,
       0,     0,     0,    40,     0,    42,    43,     0,    51,    53,
      55,   256,     0,   257,   258,   259,   260,   261,   269,   262,
     263,   264,   265,   266,   267,   268,    28,    29,    33,    31,
      32,    36,   409,   409,    63,    65,    67,    39,    44,     0,
       0,     0,     0,    35,    30,   409,   409,   409,     0,   420,
       0,   154,     0,   411,   414,   424,     0,     0,    45,    52,
      54,    56,    34,     0,    76,    75,   412,   413,   182,   172,
     173,     0,   169,     0,   230,     0,     0,   241,   243,   244,
       0,   248,   235,   239,     0,   247,   228,     0,     0,   231,
     234,   278,   278,   240,   242,   238,   162,     0,    79,     0,
     276,   161,    71,   250,   229,   246,   163,   245,     0,    81,
     422,   423,   421,     0,     0,   172,   173,   155,   414,   414,
     410,   426,   425,   418,     0,     0,    47,    46,    48,     0,
       0,     0,     0,     0,   249,   237,   409,   236,     0,     0,
       0,   233,   232,     0,   409,     0,     0,   279,   280,   409,
       0,   409,     0,     0,   157,   283,   277,    73,    74,     0,
       0,     0,     0,    69,   415,   416,   417,   409,   338,   221,
     339,   212,   406,   407,   408,   222,   223,     0,     0,     0,
     205,   204,   206,   202,   195,   197,   199,   200,   209,   210,
     207,   208,   432,   433,   211,     0,    50,   409,   409,     0,
     118,   183,   427,   428,   188,   189,   176,   185,   187,   174,
     184,   427,   428,   179,   175,   255,     0,   386,   388,     0,
       0,   149,     0,   107,   113,   114,   159,   409,   404,     0,
     397,   398,   403,   400,   171,     0,   389,     0,   329,     0,
       0,    97,    98,   106,   382,   409,   431,   172,   173,     0,
       0,     0,   409,     0,   248,     0,   409,   247,   334,     0,
       0,     0,   288,   202,     0,   276,   341,   337,   276,     0,
     285,   287,   289,   292,   294,   296,   298,   300,   304,   305,
     308,   309,     0,   302,   303,   307,   286,   358,   360,   359,
     370,   371,   429,     0,   429,   409,     0,    80,    83,    82,
     284,   204,    94,     0,    86,    88,    91,    92,    90,   414,
     432,     0,   419,     0,     0,   311,     0,   326,     0,   312,
     316,   318,   320,   322,   324,     0,     0,     0,   198,     0,
       0,   215,   216,     0,    49,   193,   190,   409,   121,   382,
     134,   382,   382,   382,   193,   116,   116,   382,   382,   139,
       0,     0,     0,     0,     0,     0,   254,     0,   170,     0,
     393,     0,     0,   164,   409,     0,   276,   112,     0,   252,
       0,     0,   251,     0,     0,   409,   165,   409,     0,   384,
     104,   383,   382,     0,     0,     0,     0,   249,     0,   363,
       0,   328,   340,   330,   331,   310,     0,     0,     0,     0,
     156,   342,   281,     0,     0,   270,   271,     0,   272,   273,
       0,     0,   366,     0,     0,     0,     0,   409,   430,   166,
     409,    78,    77,     0,     0,    72,     0,     0,     0,    85,
      84,     0,   327,     0,     0,    68,     0,     0,     0,     0,
       0,   213,   217,   218,   226,   203,   224,   227,   201,     0,
       0,     0,   382,   122,   132,   135,   130,     0,   129,   133,
     382,   116,   117,   382,   382,   127,   128,     0,   115,   140,
     119,   178,   180,   186,   177,   181,   387,   253,     0,     0,
     150,     0,   151,   152,   432,   101,   108,   160,   158,   405,
     399,     0,     0,   390,     0,     0,   105,   101,    99,   385,
     103,   306,   293,   361,     0,   364,   345,   343,     0,   344,
     346,   347,   372,     0,   301,     0,   290,   295,   297,   299,
     367,   368,   336,   332,   335,     0,     0,   376,     0,   159,
     159,    70,    95,    87,    89,    93,   317,   315,   325,   313,
     319,   321,   323,   196,     0,     0,   225,   214,     0,   194,
     136,   131,   191,   192,   124,   382,   126,   123,     0,   394,
       0,     0,     0,     0,   409,   402,   401,   392,   391,   409,
       0,     0,     0,     0,   350,   433,   274,     0,   282,     0,
     369,     0,   378,   380,   375,     0,   374,   167,   168,     0,
       0,     0,   138,     0,   125,   141,   395,   396,   153,   102,
       0,   110,     0,   362,   365,     0,   348,     0,   353,   275,
     373,   291,   379,     0,   377,   314,   219,   220,   137,     0,
     109,   409,   100,     0,   351,   356,   357,   355,   352,   354,
     381,   145,   146,     0,     0,   143,   147,   111,   349,     0,
     142,   144,   148
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -463,  -463,   799,   453,  -463,  -463,   687,  -463,   789,  -463,
    -463,   782,  -463,  -463,  -463,   728,  -463,  -463,  -463,  -463,
    -463,  -463,   750,  -463,   716,  -463,  -463,  -463,   757,   335,
    -463,  -187,  -463,   704,   614,  -370,   339,  -463,   618,   199,
     273,   397,  -463,  -463,  -419,   480,  -365,  -463,   427,   588,
    -463,  -463,  -463,  -463,   152,  -409,  -183,  -321,     3,  -463,
    -463,   -50,  -194,  -463,    26,   422,  -463,   660,  -190,   437,
    -199,   591,   596,  -463,  -172,  -174,  -463,  -181,   -95,  -463,
    -462,  -463,  -463,  -101,  -463,  -463,    13,   471,  -367,  -463,
    -283,   701,  -148,  -256,  -463,  -463,  -463,  -322,  -463,   395,
     385,  -362,  -197,  -463,  -360,  -463,   367,   368,  -399,  -463,
    -463,   468,  -463,  -463,  -463,  -463,   389,  -463,  -463,  -463,
    -463,  -463,  -463,  -463,   202,   201,  -463,  -463,  -463,  -463,
    -463,  -463,  -463,  -463,  -463,  -463,   396,   229,   234,    74,
    -463,  -463,   461,  -463,   443,  -463,   341,  -463,  -463,   450,
     -84,  -463,   -94,  -142,  -149,   -99,  -463,  -463,  -463,   -36,
     529,   -12,  -452,  -402
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    86,    87,    56,    57,    64,    65,
     188,   256,    66,    67,    68,    46,    47,    50,    51,   223,
      88,   156,    89,   157,   158,   363,   364,   484,   300,   301,
     624,   302,   282,   660,   283,   124,   523,   259,   260,   399,
     400,   528,   529,   679,   694,   695,   284,   540,   110,   111,
     326,   365,   285,   425,   426,   160,   161,   162,   266,   267,
     268,   402,   403,    90,   244,   327,   389,   246,   247,   248,
     505,   506,   163,   164,   165,   166,   167,   467,   470,   668,
     214,   206,   215,   216,   329,   330,   331,   332,   333,   334,
     335,   336,   377,   378,   379,   380,   381,   382,   383,   384,
     338,   339,   340,   341,   342,   583,   343,   249,   344,   345,
     567,   569,   570,   571,   633,   634,   688,   689,   346,   347,
     630,   348,   474,   349,   350,   351,   586,   587,   642,   440,
     441,   276,   277,   295,   296,   419,   420,   289,   290,   291,
     250,   251,   112,   180,   113,   114,   115,   173,   183,     7,
     477,   252,   253,   254
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   273,   459,   207,   207,   546,    20,    52,   337,   168,
     304,   245,   126,   127,   498,   304,   494,   168,   325,    69,
      92,   303,   592,   509,    52,   680,   303,   105,   682,    69,
      15,    53,    15,   355,   438,   325,   224,   225,   366,    15,
     685,   524,   460,    70,    93,   461,    15,    12,    53,    16,
      92,   217,   218,    70,   557,   298,   391,   392,   159,    99,
     691,    15,   177,   118,    69,   245,   159,   388,   360,    91,
     368,     9,   169,   439,    93,   264,   265,   692,    15,    15,
     169,   226,    16,   438,   562,   472,     1,     2,    70,   522,
     299,   545,   596,   427,    48,   123,   117,   686,    15,    91,
     602,   687,   286,   473,   328,     1,     2,   549,   125,   579,
     286,   442,   205,   168,   292,   286,   635,    21,   220,   691,
     369,   328,   439,   517,   367,    24,   438,   337,    15,    15,
     100,   232,   233,   597,   264,   265,   692,   325,   632,   512,
     608,    33,   575,   548,   515,   106,   107,   275,   521,   108,
     681,   106,   107,   437,   269,   274,   615,   109,   299,   219,
     641,    17,   159,   109,   393,   439,   636,   451,   663,   281,
      34,   106,   107,   106,   107,   462,   169,   358,   106,   107,
     278,  -333,   463,   109,   287,   109,   293,   693,   297,   325,
     109,    15,   305,   286,    22,   203,    49,   305,     3,  -333,
     245,   359,   492,     1,     2,   661,   281,   370,   106,   107,
     205,   286,   366,   635,   356,   635,   245,    35,   508,   203,
     109,   531,   532,   328,   534,   535,   204,   487,   205,    36,
     385,   181,   572,   498,   650,   651,   288,   281,   573,   106,
     107,   556,   182,   304,   368,    37,   693,   702,    15,   337,
     209,   109,   205,   561,   303,   273,     1,     2,   520,   325,
     401,   406,   697,   636,   245,   636,   559,   418,   421,   453,
     337,    15,   170,   337,   337,   328,   245,   186,   565,   510,
     325,   205,    12,   325,   325,   701,   511,   458,    38,   675,
     701,   106,   107,   211,   369,   116,    63,   212,   367,   281,
      41,   106,   107,   109,   325,   366,   325,   454,   566,    39,
     325,   325,   325,   109,   245,   449,   595,   671,   510,   452,
     205,   610,   609,   264,   265,   511,   245,   542,   603,   366,
     286,   171,    15,   542,   501,   489,   551,   368,   543,   554,
     478,   286,   478,   286,   543,   328,   292,   552,   172,    42,
     555,  -427,   404,   396,    15,  -427,    15,   190,   482,   490,
      55,   368,     1,     2,   360,    58,   328,   360,   542,   328,
     328,    54,   541,   360,   502,   503,  -428,   507,   541,   543,
    -428,   370,   191,   589,    61,   299,   590,   369,   226,    62,
     328,   367,   328,    15,   261,   501,   328,   328,   328,   128,
     513,   262,   263,   264,   265,   278,   175,   176,   269,   274,
     544,   369,   287,   541,   691,   367,   544,   -26,   293,   544,
      43,   297,   544,   366,   366,   305,    59,    60,    97,   264,
     265,   692,   502,   503,   227,   304,   409,   594,   212,   416,
     410,   423,   337,   417,   621,   424,   303,   101,   245,    95,
     658,   544,   325,   106,   107,   368,   368,   245,    10,   664,
      96,    10,   325,   678,   281,   109,   106,   107,   120,   395,
     396,   -96,   507,   514,   370,   516,   518,   519,   109,    25,
     696,   525,   526,   432,   178,   179,   485,   433,   669,    26,
     486,   102,   397,   504,   696,   696,   121,    15,   370,    15,
     696,   231,   232,   233,   103,   369,   369,   237,   238,   367,
     367,    15,   270,    27,   537,    28,   560,   122,   538,   271,
     272,   264,   265,   174,    29,   607,   421,   544,   644,   486,
     286,   398,   645,   193,   700,   286,   261,   637,   328,   257,
     258,   693,   270,   262,   263,   264,   265,   185,   328,   271,
     272,   264,   265,   456,   457,   189,   544,   228,   229,   230,
      15,   192,   231,   232,   233,   234,   235,   236,   237,   238,
     106,   107,   646,   643,   652,  -120,   645,   194,   486,  -120,
     196,    15,   109,   231,   620,   195,   611,   286,   197,   237,
     238,   239,   370,   370,   614,   666,   676,   616,   617,   667,
     486,   677,   698,   465,   466,   486,   667,   240,   468,   469,
     264,   265,   287,   612,   613,   647,   648,   305,   507,   208,
     208,   198,   199,   200,   201,   241,   202,   221,   213,   643,
     205,   222,   109,   190,   191,   279,   255,   280,   228,   229,
     230,    15,   128,   231,   232,   233,   234,   235,   236,   307,
     308,   242,    15,   544,   131,   544,   352,   354,   132,   371,
     372,   690,   133,    71,   134,   386,   135,   136,   387,   287,
     390,   394,   411,   422,   243,   137,   138,   139,   412,   140,
     413,   429,   414,   141,   415,   431,   428,   142,   240,   654,
     143,    73,    74,    75,   430,   434,   435,   436,   443,   144,
     446,   145,    76,   437,   444,   447,   361,    77,   147,    78,
     148,   445,   448,   450,   455,   464,   471,    79,   475,   149,
     150,   151,   152,   476,   483,   479,   488,    80,  -228,    81,
     153,   154,   242,   491,   493,   495,    82,   155,    83,    84,
      85,   496,   499,   500,   128,   527,   522,   563,   539,   564,
     568,   129,   130,   580,   574,   362,   131,   576,   581,   598,
     132,   585,   599,   109,   133,    71,   134,   606,   135,   136,
     604,   605,   618,   623,   631,   622,   625,   137,   138,   139,
     626,   140,   627,   628,   638,   141,   640,   639,   649,   142,
     655,   653,   143,    73,    74,    75,   656,   657,   659,   670,
     665,   144,     8,   145,    76,   187,   673,    23,   146,    77,
     147,    78,   148,    40,   104,    98,   119,    94,   591,    79,
     184,   149,   150,   151,   152,   593,   357,   353,   662,    80,
     629,    81,   153,   154,   558,   481,   128,   530,    82,   155,
      83,    84,    85,   175,   176,   699,   405,   547,   131,   407,
     533,   497,   132,   210,   408,   578,   133,    71,   134,   294,
     135,   136,   577,   584,   600,   109,   601,   683,   684,   137,
     138,   139,   588,   140,   674,   672,   553,   141,   536,   619,
     550,   142,     0,   480,   143,    73,    74,    75,     0,     0,
       0,     0,     0,   144,     0,   145,    76,     0,     0,     0,
     146,    77,   147,    78,   148,     0,     0,     0,     0,     0,
       0,    79,     0,   149,   150,   151,   152,     0,     0,     0,
       0,    80,     0,    81,   153,   154,     0,     0,     0,     0,
      82,   155,    83,    84,    85,   228,   229,   230,   306,   128,
     231,   232,   233,   234,   235,   236,   307,   308,     0,     0,
       0,     0,     0,     0,   309,     0,     0,   109,     0,   310,
      71,   134,     0,   135,     0,     0,     0,     0,   311,   312,
       0,     0,   137,   138,   139,     0,   140,   313,     0,     0,
     314,     0,     0,     0,   142,   240,   315,   143,    73,    74,
      75,     0,     0,     0,     0,   316,     0,     0,   317,    76,
       0,   318,     0,   241,    77,   147,    78,   148,     0,     0,
     319,     0,     0,     0,    79,     0,   149,   150,     0,     0,
     320,   203,     0,     0,    80,     0,    81,   153,   154,   242,
       0,     0,     0,    82,   155,    83,    84,    85,   321,     0,
       0,     0,     0,     0,     0,     0,   322,     0,     0,     0,
       0,     0,   323,     0,   324,   228,   229,   230,   306,   128,
     231,   232,   233,   234,   235,   236,   307,   308,     0,     0,
       0,     0,     0,     0,   373,     0,     0,     0,     0,   310,
      71,   134,     0,   135,     0,     0,     0,     0,     0,   374,
       0,     0,   137,   138,   139,     0,   140,     0,     0,     0,
     314,     0,     0,     0,   142,   240,   315,   143,    73,    74,
      75,     0,     0,     0,     0,   316,     0,     0,   317,    76,
       0,   318,     0,   241,    77,   147,    78,   148,     0,     0,
     319,     0,     0,     0,    79,     0,   149,   150,     0,     0,
     320,   203,     0,     0,    80,     0,    81,   153,   154,   242,
       0,     0,     0,    82,   155,    83,    84,    85,   321,     0,
       0,     0,     0,     0,     0,     0,   375,     0,     0,     0,
       0,     0,   243,     0,   376,   228,   229,   230,   306,   128,
     231,   232,   233,   234,   235,   236,   307,   308,     0,     0,
       0,     0,     0,     0,   373,     0,     0,     0,     0,   310,
      71,   134,     0,   135,     0,     0,     0,     0,     0,   374,
       0,     0,   137,   138,   139,     0,   140,     0,     0,     0,
     314,     0,     0,     0,   142,   240,   315,   143,    73,    74,
      75,     0,     0,     0,     0,   316,     0,     0,   317,    76,
       0,   318,     0,   241,    77,   147,    78,   148,     0,     0,
     319,     0,     0,     0,    79,     0,   149,   150,     0,     0,
     320,   203,     0,     0,    80,     0,    81,   153,   154,   242,
       0,     0,     0,    82,   155,    83,    84,    85,   321,   228,
     229,   230,   306,   128,   231,   232,   233,   234,   235,   236,
     307,   308,   243,     0,   376,     0,     0,     0,   309,     0,
       0,     0,     0,   310,    71,   134,     0,   135,     0,     0,
       0,     0,     0,     0,     0,     0,   137,   138,   139,     0,
     140,     0,     0,     0,   314,     0,     0,     0,   142,   240,
     315,   143,    73,    74,    75,     0,     0,     0,     0,   316,
       0,     0,   317,    76,     0,   318,     0,   241,    77,   147,
      78,   148,     0,     0,   319,     0,     0,     0,    79,     0,
     149,   150,     0,     0,   320,   203,     0,     0,    80,     0,
      81,   153,   154,   242,     0,     0,     0,    82,   155,    83,
      84,    85,   321,   228,   229,   230,   306,   128,   231,   232,
     233,   234,   235,   236,   307,   308,   243,     0,   324,     0,
       0,     0,     0,     0,     0,     0,     0,   310,    71,   134,
       0,   135,     0,     0,     0,     0,     0,   374,     0,     0,
     137,   138,   139,     0,   140,     0,     0,     0,   314,     0,
       0,     0,   142,   240,   315,   143,    73,    74,    75,     0,
       0,     0,     0,   316,     0,     0,   317,    76,     0,   318,
       0,   241,    77,   147,    78,   148,     0,     0,   319,     0,
       0,     0,    79,     0,   149,   150,     0,     0,   320,   203,
       0,     0,    80,     0,    81,   153,   154,   242,     0,     0,
       0,    82,   155,    83,    84,    85,   321,   228,   229,   230,
     306,   128,   231,   232,   233,   234,   235,   236,   307,   308,
     243,     0,   376,     0,     0,     0,     0,     0,     0,     0,
       0,   310,    71,   134,     0,   135,     0,     0,     0,     0,
       0,     0,     0,     0,   137,   138,   139,     0,   140,     0,
       0,     0,   314,     0,     0,     0,   142,   240,   315,   143,
      73,    74,    75,     0,     0,     0,     0,   316,     0,     0,
     317,    76,     0,   318,     0,   241,    77,   147,    78,   148,
       0,     0,   319,     0,     0,     0,    79,     0,   149,   150,
       0,     0,   320,   203,     0,     0,    80,     0,    81,   153,
     154,   242,     0,     0,     0,    82,   155,    83,    84,    85,
     321,   228,   229,   230,    15,     0,   231,   232,   233,   234,
     235,   236,   237,   238,   243,     0,   324,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    15,   128,   231,   232,
     233,     0,     0,     0,   307,   308,     0,     0,     0,   131,
       0,   240,     0,   132,     0,     0,     0,   133,    71,   134,
       0,   135,   136,     0,     0,     0,   582,     0,     0,   241,
     137,   138,   139,     0,   140,     0,     0,     0,   141,     0,
       0,     0,   142,     0,     0,   143,    73,    74,    75,     0,
       0,     0,     0,     0,   144,   242,   145,    76,    15,     0,
       0,   146,    77,   147,    78,   148,     1,     2,     0,     0,
       0,     0,    79,     0,   149,   150,   151,   152,   243,     0,
      71,     0,    80,     0,    81,   153,   154,     0,     0,     0,
       0,    82,   155,    83,    84,    85,     0,     0,    72,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    73,    74,
      75,     0,     0,     0,     0,     0,     0,     0,     0,    76,
       0,     0,     0,     0,    77,     0,    78,     0,     0,     0,
       0,     0,     0,     0,    79,     0,     0,     0,     0,     0,
       0,     0,   128,     0,    80,     0,    81,     0,     0,   175,
     176,     0,     0,    82,   131,    83,    84,    85,   132,     0,
       0,     0,   133,    71,   134,     0,   135,   136,     0,     0,
       0,     0,     0,     0,     0,   137,   138,   139,     0,   140,
       0,     0,     0,   141,     0,     0,     0,   142,     0,     0,
     143,    73,    74,    75,     0,     0,     0,     0,     0,   144,
       0,   145,    76,     0,     0,     0,   146,    77,   147,    78,
     148,     0,     0,     0,     0,     0,     0,    79,     0,   149,
     150,   151,   152,     0,     0,     0,     0,    80,     0,    81,
     153,   154,     0,     0,     0,     0,    82,   155,    83,    84,
      85
};

static const yytype_int16 yycheck[] =
{
      12,   191,   324,   151,   152,   424,    18,    43,   205,   108,
     204,   185,   106,   107,   381,   209,   376,   116,   205,    55,
      56,   204,   484,   393,    60,     5,   209,     3,     5,    65,
      11,    43,    11,     3,    43,   222,   178,   179,   219,    11,
      25,   406,   325,    55,    56,   328,    11,   125,    60,    14,
      86,    17,    18,    65,     4,   203,    17,    18,   108,    59,
       6,    11,   112,    99,   100,   239,   116,   239,   216,    56,
     219,     0,   108,    82,    86,    21,    22,    23,    11,    11,
     116,   180,    14,    43,   446,   118,    19,    20,   100,   104,
      40,     4,   491,   287,    27,    38,    93,    82,    11,    86,
     499,    86,   196,   136,   205,    19,    20,   428,   105,   471,
     204,   305,   127,   212,   198,   209,   568,    44,   168,     6,
     219,   222,    82,   132,   219,   127,    43,   324,    11,    11,
     130,    14,    15,   493,    21,    22,    23,   324,   119,   395,
     510,    14,   463,   426,   400,   121,   122,   126,   404,   125,
     130,   121,   122,   130,   190,   191,   521,   133,    40,   125,
     132,   126,   212,   133,   125,    82,   568,   315,   630,   119,
      70,   121,   122,   121,   122,   128,   212,   213,   121,   122,
     192,   118,   135,   133,   196,   133,   198,   133,   200,   376,
     133,    11,   204,   287,   126,    94,   129,   209,   112,   136,
     374,   213,   374,    19,    20,   624,   119,   219,   121,   122,
     127,   305,   393,   665,   211,   667,   390,    98,   390,    94,
     133,   411,   412,   324,   414,   415,   125,   369,   127,    98,
     227,    54,   126,   600,   604,   605,   119,   119,   132,   121,
     122,   435,    65,   437,   393,    66,   133,   134,    11,   446,
     125,   133,   127,   443,   437,   445,    19,    20,   104,   446,
     257,   258,   681,   665,   438,   667,   438,   279,   280,     9,
     467,    11,    29,   470,   471,   376,   450,   120,   450,   125,
     467,   127,   125,   470,   471,   694,   132,   323,    98,   649,
     699,   121,   122,   126,   393,   125,    59,   130,   393,   119,
     128,   121,   122,   133,   491,   486,   493,   319,   456,     3,
     497,   498,   499,   133,   488,   312,   488,   639,   125,   316,
     127,   511,    20,    21,    22,   132,   500,   422,   500,   510,
     424,    88,    11,   428,    13,   371,   431,   486,   422,   434,
     352,   435,   354,   437,   428,   446,   430,   431,   105,    31,
     434,   126,    20,    21,    11,   130,    11,   132,   355,   371,
      67,   510,    19,    20,   512,   129,   467,   515,   463,   470,
     471,    52,   422,   521,   386,   387,   126,   389,   428,   463,
     130,   393,   132,   477,   125,    40,   480,   486,   487,   125,
     491,   486,   493,    11,    12,    13,   497,   498,   499,    12,
     397,    19,    20,    21,    22,   417,    19,    20,   444,   445,
     422,   510,   424,   463,     6,   510,   428,    52,   430,   431,
      55,   433,   434,   604,   605,   437,   129,   130,   129,    21,
      22,    23,   444,   445,   126,   629,   126,   487,   130,   126,
     130,   126,   639,   130,   539,   130,   629,   125,   622,   126,
     622,   463,   639,   121,   122,   604,   605,   631,     5,   631,
     126,     8,   649,   653,   119,   133,   121,   122,   126,    20,
      21,   126,   484,   399,   486,   401,   402,   403,   133,    20,
     679,   407,   408,   126,   121,   122,   126,   130,   636,    30,
     130,   125,    43,     7,   693,   694,   126,    11,   510,    11,
     699,    13,    14,    15,    20,   604,   605,    19,    20,   604,
     605,    11,    12,    54,   126,    56,   442,   123,   130,    19,
      20,    21,    22,     3,    65,   126,   538,   539,   126,   130,
     624,    82,   130,    48,   126,   629,    12,   573,   639,    21,
      22,   133,    12,    19,    20,    21,    22,     3,   649,    19,
      20,    21,    22,    39,    40,   125,   568,     8,     9,    10,
      11,   125,    13,    14,    15,    16,    17,    18,    19,    20,
     121,   122,   126,   585,   126,   126,   130,    95,   130,   130,
     125,    11,   133,    13,    14,    95,   512,   681,    84,    19,
      20,    42,   604,   605,   520,   126,   126,   523,   524,   130,
     130,   126,   126,   116,   117,   130,   130,    58,   114,   115,
      21,    22,   624,    21,    22,   589,   590,   629,   630,   151,
     152,   125,    81,   125,    64,    76,    95,    14,   131,   641,
     127,   125,   133,   132,   132,    35,   111,   125,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,   102,    11,   665,    24,   667,    81,    81,    28,   131,
     134,   673,    32,    33,    34,   132,    36,    37,   132,   681,
     131,    20,   132,   135,   125,    45,    46,    47,   132,    49,
     132,   126,   132,    53,   132,   127,   135,    57,    58,   615,
      60,    61,    62,    63,   130,   127,    81,   126,   132,    69,
     113,    71,    72,   130,   132,    95,    76,    77,    78,    79,
      80,   132,    35,    35,     9,   130,   113,    87,   125,    89,
      90,    91,    92,   125,     3,   126,   131,    97,   127,    99,
     100,   101,   102,   113,   130,   126,   106,   107,   108,   109,
     110,   130,   113,     3,    12,   111,   104,   125,   127,    50,
     125,    19,    20,   136,   128,   125,    24,   119,   118,   128,
      28,   137,   119,   133,    32,    33,    34,     7,    36,    37,
     125,   125,    96,    14,    35,   131,   128,    45,    46,    47,
     128,    49,   128,   128,   128,    53,   136,   130,   130,    57,
     125,   132,    60,    61,    62,    63,   128,   128,   131,   126,
     130,    69,     3,    71,    72,   118,   132,    18,    76,    77,
      78,    79,    80,    31,    86,    65,   100,    60,   483,    87,
     116,    89,    90,    91,    92,   486,   212,   209,   629,    97,
     557,    99,   100,   101,   437,   355,    12,   410,   106,   107,
     108,   109,   110,    19,    20,   693,   258,   425,    24,   258,
     413,   380,    28,   152,   258,   470,    32,    33,    34,   199,
      36,    37,   467,   474,   497,   133,   498,   665,   667,    45,
      46,    47,   476,    49,   645,   641,   433,    53,   417,   538,
     430,    57,    -1,   354,    60,    61,    62,    63,    -1,    -1,
      -1,    -1,    -1,    69,    -1,    71,    72,    -1,    -1,    -1,
      76,    77,    78,    79,    80,    -1,    -1,    -1,    -1,    -1,
      -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,    -1,
      -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,    -1,
     106,   107,   108,   109,   110,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    -1,    -1,
      -1,    -1,    -1,    -1,    27,    -1,    -1,   133,    -1,    32,
      33,    34,    -1,    36,    -1,    -1,    -1,    -1,    41,    42,
      -1,    -1,    45,    46,    47,    -1,    49,    50,    -1,    -1,
      53,    -1,    -1,    -1,    57,    58,    59,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,
      -1,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,
      93,    94,    -1,    -1,    97,    -1,    99,   100,   101,   102,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,
      -1,    -1,   125,    -1,   127,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    -1,    -1,
      -1,    -1,    -1,    -1,    27,    -1,    -1,    -1,    -1,    32,
      33,    34,    -1,    36,    -1,    -1,    -1,    -1,    -1,    42,
      -1,    -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,
      53,    -1,    -1,    -1,    57,    58,    59,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,
      -1,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,
      93,    94,    -1,    -1,    97,    -1,    99,   100,   101,   102,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,    -1,
      -1,    -1,   125,    -1,   127,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    -1,    -1,
      -1,    -1,    -1,    -1,    27,    -1,    -1,    -1,    -1,    32,
      33,    34,    -1,    36,    -1,    -1,    -1,    -1,    -1,    42,
      -1,    -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,
      53,    -1,    -1,    -1,    57,    58,    59,    60,    61,    62,
      63,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,
      -1,    74,    -1,    76,    77,    78,    79,    80,    -1,    -1,
      83,    -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,
      93,    94,    -1,    -1,    97,    -1,    99,   100,   101,   102,
      -1,    -1,    -1,   106,   107,   108,   109,   110,   111,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,   125,    -1,   127,    -1,    -1,    -1,    27,    -1,
      -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    68,
      -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,    -1,
      89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,   125,    -1,   127,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    -1,    -1,    -1,    -1,    -1,    42,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    58,    59,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    -1,
      -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,
      -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
     125,    -1,   127,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    32,    33,    34,    -1,    36,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    45,    46,    47,    -1,    49,    -1,
      -1,    -1,    53,    -1,    -1,    -1,    57,    58,    59,    60,
      61,    62,    63,    -1,    -1,    -1,    -1,    68,    -1,    -1,
      71,    72,    -1,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    -1,    -1,    -1,    87,    -1,    89,    90,
      -1,    -1,    93,    94,    -1,    -1,    97,    -1,    99,   100,
     101,   102,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,     8,     9,    10,    11,    -1,    13,    14,    15,    16,
      17,    18,    19,    20,   125,    -1,   127,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    11,    12,    13,    14,
      15,    -1,    -1,    -1,    19,    20,    -1,    -1,    -1,    24,
      -1,    58,    -1,    28,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    37,    -1,    -1,    -1,    73,    -1,    -1,    76,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    -1,    -1,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    -1,    69,   102,    71,    72,    11,    -1,
      -1,    76,    77,    78,    79,    80,    19,    20,    -1,    -1,
      -1,    -1,    87,    -1,    89,    90,    91,    92,   125,    -1,
      33,    -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,
      -1,   106,   107,   108,   109,   110,    -1,    -1,    51,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    61,    62,
      63,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    72,
      -1,    -1,    -1,    -1,    77,    -1,    79,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    87,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    12,    -1,    97,    -1,    99,    -1,    -1,    19,
      20,    -1,    -1,   106,    24,   108,   109,   110,    28,    -1,
      -1,    -1,    32,    33,    34,    -1,    36,    37,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    45,    46,    47,    -1,    49,
      -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    -1,    -1,
      60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,    69,
      -1,    71,    72,    -1,    -1,    -1,    76,    77,    78,    79,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    87,    -1,    89,
      90,    91,    92,    -1,    -1,    -1,    -1,    97,    -1,    99,
     100,   101,    -1,    -1,    -1,    -1,   106,   107,   108,   109,
     110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   139,   140,   141,   297,   140,     0,
     141,   142,   125,   143,   144,    11,    14,   126,   145,   146,
     299,    44,   126,   146,   127,    20,    30,    54,    56,    65,
     147,   148,   149,    14,    70,    98,    98,    66,    98,     3,
     149,   128,    31,    55,   150,   151,   163,   164,    27,   129,
     165,   166,   297,   299,    52,    67,   154,   155,   129,   129,
     130,   125,   125,    59,   156,   157,   160,   161,   162,   297,
     299,    33,    51,    61,    62,    63,    72,    77,    79,    87,
      97,    99,   106,   108,   109,   110,   152,   153,   168,   170,
     211,   224,   297,   299,   166,   126,   126,   129,   160,    59,
     130,   125,   125,    20,   153,     3,   121,   122,   125,   133,
     196,   197,   290,   292,   293,   294,   125,   196,   297,   162,
     126,   126,   123,    38,   183,   196,   290,   290,    12,    19,
      20,    24,    28,    32,    34,    36,    37,    45,    46,    47,
      49,    53,    57,    60,    69,    71,    76,    78,    80,    89,
      90,    91,    92,   100,   101,   107,   169,   171,   172,   199,
     203,   204,   205,   220,   221,   222,   223,   224,   293,   297,
      29,    88,   105,   295,     3,    19,    20,   199,   121,   122,
     291,    54,    65,   296,   171,     3,   120,   144,   158,   125,
     132,   132,   125,    48,    95,    95,   125,    84,   125,    81,
     125,    64,    95,    94,   125,   127,   229,   230,   249,   125,
     229,   126,   130,   131,   228,   230,   231,    17,    18,   125,
     199,    14,   125,   167,   291,   291,   293,   126,     8,     9,
      10,    13,    14,    15,    16,    17,    18,    19,    20,    42,
      58,    76,   102,   125,   212,   213,   215,   216,   217,   255,
     288,   289,   299,   300,   301,   111,   159,    21,    22,   185,
     186,    12,    19,    20,    21,    22,   206,   207,   208,   297,
      12,    19,    20,   206,   297,   126,   279,   280,   299,    35,
     125,   119,   180,   182,   194,   200,   290,   299,   119,   285,
     286,   287,   288,   299,   205,   281,   282,   299,   230,    40,
     176,   177,   179,   194,   200,   299,    11,    19,    20,    27,
      32,    41,    42,    50,    53,    59,    68,    71,    74,    83,
      93,   111,   119,   125,   127,   169,   198,   213,   221,   232,
     233,   234,   235,   236,   237,   238,   239,   240,   248,   249,
     250,   251,   252,   254,   256,   257,   266,   267,   269,   271,
     272,   273,    81,   176,    81,     3,   196,   172,   297,   299,
     230,    76,   125,   173,   174,   199,   215,   216,   292,   293,
     299,   131,   134,    27,    42,   119,   127,   240,   241,   242,
     243,   244,   245,   246,   247,   196,   132,   132,   212,   214,
     131,    17,    18,   125,    20,    20,    21,    43,    82,   187,
     188,   196,   209,   210,    20,   187,   196,   209,   210,   126,
     130,   132,   132,   132,   132,   132,   126,   130,   299,   283,
     284,   299,   135,   126,   130,   201,   202,   200,   135,   126,
     130,   127,   126,   130,   127,    81,   126,   130,    43,    82,
     277,   278,   200,   132,   132,   132,   113,    95,    35,   196,
      35,   230,   196,     9,   299,     9,    39,    40,   297,   235,
     228,   228,   128,   135,   130,   116,   117,   225,   114,   115,
     226,   113,   118,   136,   270,   125,   125,   298,   299,   126,
     298,   183,   196,     3,   175,   126,   130,   291,   131,   297,
     299,   113,   212,   130,   242,   126,   130,   225,   226,   113,
       3,    13,   299,   299,     7,   218,   219,   299,   212,   173,
     125,   132,   231,   196,   277,   231,   277,   132,   277,   277,
     104,   231,   104,   184,   184,   277,   277,   111,   189,   190,
     186,   206,   206,   207,   206,   206,   280,   126,   130,   127,
     195,   199,   216,   288,   299,     4,   182,   203,   228,   195,
     287,   216,   288,   282,   216,   288,   200,     4,   179,   212,
     277,   206,   239,   125,    50,   212,   230,   258,   125,   259,
     260,   261,   126,   132,   128,   195,   119,   237,   238,   239,
     136,   118,    73,   253,   254,   137,   274,   275,   274,   290,
     290,   167,   218,   174,   199,   212,   246,   242,   128,   119,
     244,   245,   246,   212,   125,   125,     7,   126,   173,    20,
     206,   277,    21,    22,   277,   184,   277,   277,    96,   284,
      14,   216,   131,    14,   178,   128,   128,   128,   128,   178,
     268,    35,   119,   262,   263,   300,   301,   297,   128,   130,
     136,   132,   276,   299,   126,   130,   126,   202,   202,   130,
     173,   173,   126,   132,   277,   125,   128,   128,   212,   131,
     181,   182,   177,   218,   212,   130,   126,   130,   227,   230,
     126,   235,   276,   132,   275,   242,   126,   126,   206,   191,
       5,   130,     5,   262,   263,    25,    82,    86,   264,   265,
     299,     6,    23,   133,   192,   193,   208,   182,   126,   192,
     126,   193,   134
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   138,   139,   139,   140,   140,   142,   141,   143,   143,
     144,   144,   145,   145,   146,   146,   146,   147,   147,   148,
     148,   149,   149,   149,   149,   149,   150,   150,   151,   152,
     152,   153,   153,   153,   153,   153,   153,   154,   154,   155,
     155,   156,   156,   157,   157,   158,   158,   158,   159,   159,
     160,   161,   161,   162,   162,   162,   162,   163,   163,   164,
     164,   164,   165,   165,   166,   166,   166,   166,   167,   168,
     168,   169,   169,   169,   169,   170,   170,   170,   170,   171,
     171,   172,   172,   172,   172,   172,   173,   173,   174,   174,
     174,   174,   174,   174,   175,   174,   176,   176,   177,   177,
     177,   178,   178,   179,   179,   179,   179,   180,   180,   180,
     181,   181,   182,   182,   182,   183,   184,   184,   185,   185,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   186,
     186,   186,   186,   186,   187,   187,   188,   188,   188,   189,
     189,   191,   190,   192,   192,   193,   193,   193,   193,   194,
     194,   195,   195,   195,   196,   197,   198,   199,   200,   201,
     202,   203,   203,   204,   204,   204,   204,   204,   204,   204,
     204,   204,   205,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   205,   205,   205,   206,   206,   207,   208,   208,
     209,   209,   209,   210,   210,   211,   211,   212,   212,   213,
     213,   213,   214,   213,   215,   215,   215,   215,   215,   215,
     215,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   217,   217,   217,   218,   218,   219,   219,   220,   220,
     221,   221,   221,   221,   221,   221,   221,   221,   221,   221,
     221,   221,   221,   221,   221,   221,   221,   222,   222,   222,
     223,   223,   223,   223,   223,   223,   224,   224,   224,   224,
     224,   224,   224,   224,   224,   224,   224,   224,   224,   224,
     225,   225,   226,   226,   227,   227,   228,   228,   229,   229,
     229,   230,   230,   231,   231,   232,   232,   233,   234,   234,
     234,   234,   235,   235,   236,   236,   237,   237,   238,   238,
     239,   239,   240,   240,   240,   240,   240,   240,   240,   240,
     240,   241,   241,   241,   241,   241,   242,   242,   243,   243,
     244,   244,   245,   245,   246,   246,   247,   247,   248,   249,
     250,   250,   251,   252,   252,   253,   253,   254,   255,   255,
     256,   256,   256,   257,   257,   258,   259,   259,   260,   261,
     262,   262,   263,   264,   264,   265,   265,   265,   266,   266,
     266,   268,   267,   269,   269,   269,   270,   270,   270,   270,
     271,   271,   272,   272,   273,   273,   274,   274,   275,   275,
     276,   276,   277,   277,   278,   278,   279,   279,   280,   281,
     281,   282,   282,   283,   283,   284,   284,   285,   286,   286,
     287,   287,   287,   287,   287,   287,   288,   288,   289,   290,
     290,   290,   290,   290,   291,   291,   291,   292,   293,   294,
     295,   295,   295,   295,   296,   296,   296,   297,   297,   298,
     298,   299,   300,   301
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     9,     0,     1,
       3,     2,     1,     2,     1,     4,     1,     0,     1,     1,
       2,     2,     2,     2,     2,     2,     0,     1,     3,     1,
       2,     1,     1,     1,     3,     2,     1,     0,     1,     3,
       2,     0,     1,     1,     2,     0,     1,     1,     0,     2,
       5,     1,     3,     1,     3,     1,     3,     0,     1,     3,
       3,     2,     1,     3,     1,     3,     1,     3,     3,     4,
       7,     1,     4,     2,     2,     3,     3,     6,     6,     1,
       3,     1,     3,     3,     4,     4,     1,     3,     1,     3,
       1,     1,     1,     3,     0,     3,     0,     1,     1,     3,
       6,     0,     2,     3,     2,     3,     1,     1,     3,     6,
       1,     3,     2,     1,     1,     5,     0,     1,     1,     3,
       1,     2,     3,     4,     4,     5,     4,     3,     3,     3,
       3,     4,     3,     3,     1,     2,     3,     5,     4,     0,
       1,     0,     6,     1,     2,     1,     1,     1,     3,     1,
       3,     1,     1,     3,     1,     2,     2,     2,     3,     0,
       2,     1,     1,     1,     4,     4,     4,     6,     6,     1,
       4,     3,     1,     1,     3,     3,     3,     5,     5,     3,
       5,     5,     1,     3,     3,     1,     3,     1,     1,     1,
       1,     3,     3,     1,     3,     4,     7,     1,     2,     1,
       1,     3,     0,     3,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     3,     4,     2,     2,     3,     3,     6,
       6,     1,     1,     1,     1,     2,     1,     1,     1,     1,
       1,     1,     2,     2,     1,     1,     2,     2,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     2,
       1,     4,     4,     5,     4,     3,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     0,     1,     0,     1,     0,     1,
       1,     3,     5,     1,     2,     1,     1,     1,     1,     1,
       3,     5,     1,     3,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     1,     1,     1,     3,     1,     1,     1,
       2,     1,     1,     3,     5,     3,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     2,     2,     2,
       2,     2,     3,     1,     1,     1,     1,     1,     1,     1,
       2,     1,     2,     3,     3,     1,     1,     1,     3,     5,
       1,     3,     3,     0,     1,     1,     1,     1,     1,     1,
       1,     0,     5,     2,     3,     5,     1,     2,     2,     3,
       1,     1,     3,     5,     4,     4,     1,     3,     2,     3,
       1,     3,     0,     1,     1,     2,     1,     3,     1,     1,
       3,     4,     4,     1,     3,     4,     4,     1,     1,     3,
       1,     4,     4,     1,     1,     3,     1,     1,     1,     0,
       2,     1,     2,     2,     0,     2,     2,     3,     2,     4,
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
#line 338 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2085 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 341 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2091 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 339 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2097 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 339 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2103 "asn1p_y.c"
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
#line 502 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2375 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 505 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2383 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 511 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2393 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 516 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2402 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 533 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2408 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 538 "asn1p_y.y"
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
#line 2431 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 563 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2437 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 564 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2443 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 568 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2451 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 571 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2459 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 577 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2470 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 583 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2481 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 592 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2490 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 596 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2499 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 600 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2508 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 610 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2514 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 611 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2522 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 620 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2530 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 623 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2538 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 632 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2546 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 635 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2554 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 638 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2562 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 641 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2570 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 645 "asn1p_y.y"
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
#line 2592 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 668 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2598 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 669 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2606 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 678 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2621 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 691 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2629 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 694 "asn1p_y.y"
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
#line 2644 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 711 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2657 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 719 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2670 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 734 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2683 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 742 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2694 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 748 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2707 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 760 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2717 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 773 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2723 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 777 "asn1p_y.y"
                                            {
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2731 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 783 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2739 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 789 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2745 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 793 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2755 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 798 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2764 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 805 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2770 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 806 "asn1p_y.y"
                           {
		asn1p_oid_t *oid = (yyvsp[0].a_oid);
		/* the other members too: the value on the stack has only $1 */
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			(yyval.a_aid).oid = oid;
	}
#line 2784 "asn1p_y.c"
    break;

  case 47: /* AssignedIdentifier: TOK_modulevaluereference  */
#line 819 "asn1p_y.y"
                                   {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		char *name = strchr((yyvsp[0].tv_str), '.');
		checkmem(ref);
		if(name) *name++ = '\0';
		if(name) checkmem(!asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_UNKNOWN));
		checkmem(!asn1p_ref_add_component(ref, name ? name : (yyvsp[0].tv_str),
			RLT_lowercase));
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_aid).value);
		free((yyvsp[0].tv_str));
	}
#line 2802 "asn1p_y.c"
    break;

  case 48: /* SelectionOption: %empty  */
#line 836 "asn1p_y.y"
        { (yyval.a_int) = XPS_NONE; }
#line 2808 "asn1p_y.c"
    break;

  case 49: /* SelectionOption: TOK_WITH TOK_capitalreference  */
#line 837 "asn1p_y.y"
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
#line 2823 "asn1p_y.c"
    break;

  case 50: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption  */
#line 850 "asn1p_y.y"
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
#line 2840 "asn1p_y.c"
    break;

  case 51: /* ImportsList: ImportsElement  */
#line 865 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2850 "asn1p_y.c"
    break;

  case 52: /* ImportsList: ImportsList ',' ImportsElement  */
#line 870 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2859 "asn1p_y.c"
    break;

  case 53: /* ImportsElement: TypeRefName  */
#line 877 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2870 "asn1p_y.c"
    break;

  case 54: /* ImportsElement: TypeRefName '{' '}'  */
#line 883 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2881 "asn1p_y.c"
    break;

  case 55: /* ImportsElement: Identifier  */
#line 889 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2892 "asn1p_y.c"
    break;

  case 56: /* ImportsElement: Identifier '{' '}'  */
#line 895 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2903 "asn1p_y.c"
    break;

  case 57: /* optExports: %empty  */
#line 905 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2909 "asn1p_y.c"
    break;

  case 58: /* optExports: ExportsDefinition  */
#line 906 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2923 "asn1p_y.c"
    break;

  case 59: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 918 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2931 "asn1p_y.c"
    break;

  case 60: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 921 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2939 "asn1p_y.c"
    break;

  case 61: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 924 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2949 "asn1p_y.c"
    break;

  case 62: /* ExportsBody: ExportsElement  */
#line 932 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2959 "asn1p_y.c"
    break;

  case 63: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 937 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2968 "asn1p_y.c"
    break;

  case 64: /* ExportsElement: TypeRefName  */
#line 944 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2979 "asn1p_y.c"
    break;

  case 65: /* ExportsElement: TypeRefName '{' '}'  */
#line 950 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2990 "asn1p_y.c"
    break;

  case 66: /* ExportsElement: Identifier  */
#line 956 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3001 "asn1p_y.c"
    break;

  case 67: /* ExportsElement: Identifier '{' '}'  */
#line 962 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3012 "asn1p_y.c"
    break;

  case 68: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 971 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 3018 "asn1p_y.c"
    break;

  case 69: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 974 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 3031 "asn1p_y.c"
    break;

  case 70: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 982 "asn1p_y.y"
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
#line 3053 "asn1p_y.c"
    break;

  case 71: /* DefinedType: ComplexTypeReference  */
#line 1012 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3065 "asn1p_y.c"
    break;

  case 72: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 1022 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3078 "asn1p_y.c"
    break;

  case 73: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 1030 "asn1p_y.y"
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
#line 3109 "asn1p_y.c"
    break;

  case 74: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1056 "asn1p_y.y"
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
#line 3135 "asn1p_y.c"
    break;

  case 75: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1089 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3147 "asn1p_y.c"
    break;

  case 76: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1096 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3159 "asn1p_y.c"
    break;

  case 77: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1113 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3170 "asn1p_y.c"
    break;

  case 78: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1120 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3181 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentList: ParameterArgumentName  */
#line 1129 "asn1p_y.y"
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
#line 3197 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1140 "asn1p_y.y"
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
#line 3212 "asn1p_y.c"
    break;

  case 81: /* ParameterArgumentName: TypeRefName  */
#line 1153 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3222 "asn1p_y.c"
    break;

  case 82: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1158 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3232 "asn1p_y.c"
    break;

  case 83: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1163 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3242 "asn1p_y.c"
    break;

  case 84: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1168 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3253 "asn1p_y.c"
    break;

  case 85: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1174 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3264 "asn1p_y.c"
    break;

  case 86: /* ActualParameterList: ActualParameter  */
#line 1183 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3274 "asn1p_y.c"
    break;

  case 87: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1188 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3283 "asn1p_y.c"
    break;

  case 89: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1196 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3294 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: TagBeforeTag  */
#line 1202 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3302 "asn1p_y.c"
    break;

  case 91: /* ActualParameter: SimpleValue  */
#line 1205 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3315 "asn1p_y.c"
    break;

  case 92: /* ActualParameter: DefinedValue  */
#line 1213 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3328 "asn1p_y.c"
    break;

  case 93: /* ActualParameter: Identifier ':' Value  */
#line 1221 "asn1p_y.y"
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
#line 3347 "asn1p_y.c"
    break;

  case 94: /* $@2: %empty  */
#line 1235 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3353 "asn1p_y.c"
    break;

  case 95: /* ActualParameter: '{' $@2 Opaque  */
#line 1235 "asn1p_y.y"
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
#line 3370 "asn1p_y.c"
    break;

  case 96: /* optComponentTypeLists: %empty  */
#line 1264 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3376 "asn1p_y.c"
    break;

  case 97: /* optComponentTypeLists: ComponentTypeLists  */
#line 1265 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3382 "asn1p_y.c"
    break;

  case 98: /* ComponentTypeLists: ComponentType  */
#line 1268 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3392 "asn1p_y.c"
    break;

  case 99: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1273 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3404 "asn1p_y.c"
    break;

  case 100: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1280 "asn1p_y.y"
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
#line 3419 "asn1p_y.c"
    break;

  case 101: /* optVersionNumber: %empty  */
#line 1294 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3425 "asn1p_y.c"
    break;

  case 102: /* optVersionNumber: "number" ':'  */
#line 1295 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3431 "asn1p_y.c"
    break;

  case 103: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1299 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3444 "asn1p_y.c"
    break;

  case 104: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1307 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3455 "asn1p_y.c"
    break;

  case 105: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1313 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3468 "asn1p_y.c"
    break;

  case 106: /* ComponentType: ExtensionAndException  */
#line 1321 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3476 "asn1p_y.c"
    break;

  case 107: /* AlternativeTypeLists: AlternativeType  */
#line 1327 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3486 "asn1p_y.c"
    break;

  case 108: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1332 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3498 "asn1p_y.c"
    break;

  case 109: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1343 "asn1p_y.y"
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
#line 3520 "asn1p_y.c"
    break;

  case 110: /* AlternativeGroupTypes: AlternativeType  */
#line 1363 "asn1p_y.y"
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
#line 3536 "asn1p_y.c"
    break;

  case 111: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1374 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3550 "asn1p_y.c"
    break;

  case 112: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1386 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3561 "asn1p_y.c"
    break;

  case 113: /* AlternativeType: ExtensionAndException  */
#line 1392 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3569 "asn1p_y.c"
    break;

  case 114: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1395 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3578 "asn1p_y.c"
    break;

  case 115: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1402 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3590 "asn1p_y.c"
    break;

  case 116: /* optUNIQUE: %empty  */
#line 1412 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3596 "asn1p_y.c"
    break;

  case 117: /* optUNIQUE: TOK_UNIQUE  */
#line 1413 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3602 "asn1p_y.c"
    break;

  case 118: /* FieldSpec: ClassField  */
#line 1417 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3614 "asn1p_y.c"
    break;

  case 119: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1424 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3623 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_typefieldreference  */
#line 1434 "asn1p_y.y"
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
#line 3638 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1444 "asn1p_y.y"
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
#line 3653 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1455 "asn1p_y.y"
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
#line 3669 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1468 "asn1p_y.y"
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
#line 3684 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1484 "asn1p_y.y"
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
#line 3710 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1510 "asn1p_y.y"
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
#line 3737 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1539 "asn1p_y.y"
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
#line 3753 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1552 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3767 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1563 "asn1p_y.y"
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
#line 3782 "asn1p_y.c"
    break;

  case 129: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1575 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3796 "asn1p_y.c"
    break;

  case 130: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1586 "asn1p_y.y"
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
#line 3811 "asn1p_y.c"
    break;

  case 131: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1598 "asn1p_y.y"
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
#line 3837 "asn1p_y.c"
    break;

  case 132: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1621 "asn1p_y.y"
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
#line 3852 "asn1p_y.c"
    break;

  case 133: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1633 "asn1p_y.y"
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
#line 3867 "asn1p_y.c"
    break;

  case 135: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1647 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3876 "asn1p_y.c"
    break;

  case 136: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1654 "asn1p_y.y"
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
#line 3901 "asn1p_y.c"
    break;

  case 137: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1674 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3914 "asn1p_y.c"
    break;

  case 138: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1682 "asn1p_y.y"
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
#line 3933 "asn1p_y.c"
    break;

  case 139: /* optWithSyntax: %empty  */
#line 1699 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3939 "asn1p_y.c"
    break;

  case 140: /* optWithSyntax: WithSyntax  */
#line 1700 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3947 "asn1p_y.c"
    break;

  case 141: /* $@3: %empty  */
#line 1707 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3953 "asn1p_y.c"
    break;

  case 142: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1709 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3961 "asn1p_y.c"
    break;

  case 143: /* WithSyntaxList: WithSyntaxToken  */
#line 1715 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3970 "asn1p_y.c"
    break;

  case 144: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1719 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3979 "asn1p_y.c"
    break;

  case 145: /* WithSyntaxToken: TOK_whitespace  */
#line 1726 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3988 "asn1p_y.c"
    break;

  case 146: /* WithSyntaxToken: TOK_Literal  */
#line 1730 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 4002 "asn1p_y.c"
    break;

  case 147: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1739 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 4011 "asn1p_y.c"
    break;

  case 148: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1743 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 4019 "asn1p_y.c"
    break;

  case 149: /* ExtensionAndException: "..."  */
#line 1749 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4032 "asn1p_y.c"
    break;

  case 150: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1757 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4046 "asn1p_y.c"
    break;

  case 153: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1776 "asn1p_y.y"
                                 {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4056 "asn1p_y.c"
    break;

  case 155: /* TaggedType: optTag UntaggedType  */
#line 1786 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4067 "asn1p_y.c"
    break;

  case 156: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1795 "asn1p_y.y"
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
#line 4091 "asn1p_y.c"
    break;

  case 157: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1817 "asn1p_y.y"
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
#line 4115 "asn1p_y.c"
    break;

  case 158: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1839 "asn1p_y.y"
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
#line 4142 "asn1p_y.c"
    break;

  case 159: /* NSTD_IndirectMarker: %empty  */
#line 1864 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4151 "asn1p_y.c"
    break;

  case 160: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1871 "asn1p_y.y"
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
#line 4172 "asn1p_y.c"
    break;

  case 164: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1895 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4183 "asn1p_y.c"
    break;

  case 165: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1901 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4194 "asn1p_y.c"
    break;

  case 166: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1907 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4205 "asn1p_y.c"
    break;

  case 167: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1913 "asn1p_y.y"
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
#line 4224 "asn1p_y.c"
    break;

  case 168: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1927 "asn1p_y.y"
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
#line 4243 "asn1p_y.c"
    break;

  case 169: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1941 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4254 "asn1p_y.c"
    break;

  case 170: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1947 "asn1p_y.y"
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
#line 4271 "asn1p_y.c"
    break;

  case 171: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1959 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4283 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReference: TOK_typereference  */
#line 1974 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4296 "asn1p_y.c"
    break;

  case 173: /* ComplexTypeReference: TOK_capitalreference  */
#line 1982 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4309 "asn1p_y.c"
    break;

  case 174: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1990 "asn1p_y.y"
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
#line 4325 "asn1p_y.c"
    break;

  case 175: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 2001 "asn1p_y.y"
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
#line 4341 "asn1p_y.c"
    break;

  case 176: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2016 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4350 "asn1p_y.c"
    break;

  case 177: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2020 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4360 "asn1p_y.c"
    break;

  case 178: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2025 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4370 "asn1p_y.c"
    break;

  case 179: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2030 "asn1p_y.y"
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
#line 4394 "asn1p_y.c"
    break;

  case 180: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2055 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4403 "asn1p_y.c"
    break;

  case 181: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2059 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4412 "asn1p_y.c"
    break;

  case 182: /* ComplexTypeReference: TOK_typefromobject  */
#line 2067 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4421 "asn1p_y.c"
    break;

  case 183: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2071 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4430 "asn1p_y.c"
    break;

  case 184: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2075 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4439 "asn1p_y.c"
    break;

  case 185: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2082 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4452 "asn1p_y.c"
    break;

  case 186: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2090 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4464 "asn1p_y.c"
    break;

  case 188: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2103 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4473 "asn1p_y.c"
    break;

  case 189: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2108 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4482 "asn1p_y.c"
    break;

  case 190: /* FieldName: TOK_typefieldreference  */
#line 2117 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4492 "asn1p_y.c"
    break;

  case 191: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2122 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4502 "asn1p_y.c"
    break;

  case 192: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2127 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4512 "asn1p_y.c"
    break;

  case 193: /* DefinedObjectClass: TOK_capitalreference  */
#line 2135 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4522 "asn1p_y.c"
    break;

  case 194: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2141 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4533 "asn1p_y.c"
    break;

  case 195: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2156 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4546 "asn1p_y.c"
    break;

  case 196: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2165 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4560 "asn1p_y.c"
    break;

  case 198: /* Value: TOK_CONTAINING Value  */
#line 2178 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4571 "asn1p_y.c"
    break;

  case 201: /* NonContainingValue: Identifier ':' Value  */
#line 2189 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4584 "asn1p_y.c"
    break;

  case 202: /* $@4: %empty  */
#line 2197 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4590 "asn1p_y.c"
    break;

  case 203: /* NonContainingValue: '{' $@4 Opaque  */
#line 2197 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4601 "asn1p_y.c"
    break;

  case 204: /* SimpleValue: TOK_NULL  */
#line 2206 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4611 "asn1p_y.c"
    break;

  case 205: /* SimpleValue: TOK_FALSE  */
#line 2211 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4621 "asn1p_y.c"
    break;

  case 206: /* SimpleValue: TOK_TRUE  */
#line 2216 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4631 "asn1p_y.c"
    break;

  case 212: /* DefinedValue: TOK_valuefromobject  */
#line 2230 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4643 "asn1p_y.c"
    break;

  case 213: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2237 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4655 "asn1p_y.c"
    break;

  case 214: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2245 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4665 "asn1p_y.c"
    break;

  case 215: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2251 "asn1p_y.y"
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
#line 4688 "asn1p_y.c"
    break;

  case 216: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2269 "asn1p_y.y"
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
#line 4711 "asn1p_y.c"
    break;

  case 217: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2293 "asn1p_y.y"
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
#line 4730 "asn1p_y.c"
    break;

  case 218: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2307 "asn1p_y.y"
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
#line 4749 "asn1p_y.c"
    break;

  case 219: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2325 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4758 "asn1p_y.c"
    break;

  case 220: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2329 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4767 "asn1p_y.c"
    break;

  case 221: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2337 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4777 "asn1p_y.c"
    break;

  case 222: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2342 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4787 "asn1p_y.c"
    break;

  case 223: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2347 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4797 "asn1p_y.c"
    break;

  case 224: /* Opaque: OpaqueFirstToken  */
#line 2354 "asn1p_y.y"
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
#line 4813 "asn1p_y.c"
    break;

  case 225: /* Opaque: Opaque TOK_opaque  */
#line 2365 "asn1p_y.y"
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
#line 4830 "asn1p_y.c"
    break;

  case 227: /* OpaqueFirstToken: Identifier  */
#line 2380 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4839 "asn1p_y.c"
    break;

  case 228: /* BasicTypeId: TOK_NULL  */
#line 2386 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4845 "asn1p_y.c"
    break;

  case 230: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2392 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4851 "asn1p_y.c"
    break;

  case 231: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2393 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4857 "asn1p_y.c"
    break;

  case 232: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2394 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4863 "asn1p_y.c"
    break;

  case 233: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2395 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4869 "asn1p_y.c"
    break;

  case 234: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2396 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4875 "asn1p_y.c"
    break;

  case 235: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2397 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4881 "asn1p_y.c"
    break;

  case 236: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2398 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4887 "asn1p_y.c"
    break;

  case 237: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2399 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4893 "asn1p_y.c"
    break;

  case 238: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2400 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4899 "asn1p_y.c"
    break;

  case 239: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2401 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4905 "asn1p_y.c"
    break;

  case 240: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2402 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4911 "asn1p_y.c"
    break;

  case 241: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2403 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4917 "asn1p_y.c"
    break;

  case 242: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2404 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4923 "asn1p_y.c"
    break;

  case 243: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2405 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4929 "asn1p_y.c"
    break;

  case 244: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2406 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4935 "asn1p_y.c"
    break;

  case 247: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2415 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4941 "asn1p_y.c"
    break;

  case 248: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2416 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4947 "asn1p_y.c"
    break;

  case 249: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2417 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4953 "asn1p_y.c"
    break;

  case 250: /* BuiltinType: BasicTypeId  */
#line 2421 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4964 "asn1p_y.c"
    break;

  case 251: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2427 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4974 "asn1p_y.c"
    break;

  case 252: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2432 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4984 "asn1p_y.c"
    break;

  case 253: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2437 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4994 "asn1p_y.c"
    break;

  case 254: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2442 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5004 "asn1p_y.c"
    break;

  case 255: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2447 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5015 "asn1p_y.c"
    break;

  case 256: /* BasicString: TOK_BMPString  */
#line 2456 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 5021 "asn1p_y.c"
    break;

  case 257: /* BasicString: TOK_GeneralString  */
#line 2457 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 5030 "asn1p_y.c"
    break;

  case 258: /* BasicString: TOK_GraphicString  */
#line 2461 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 5039 "asn1p_y.c"
    break;

  case 259: /* BasicString: TOK_IA5String  */
#line 2465 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 5045 "asn1p_y.c"
    break;

  case 260: /* BasicString: TOK_ISO646String  */
#line 2466 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 5051 "asn1p_y.c"
    break;

  case 261: /* BasicString: TOK_NumericString  */
#line 2467 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5057 "asn1p_y.c"
    break;

  case 262: /* BasicString: TOK_PrintableString  */
#line 2468 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5063 "asn1p_y.c"
    break;

  case 263: /* BasicString: TOK_T61String  */
#line 2469 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5072 "asn1p_y.c"
    break;

  case 264: /* BasicString: TOK_TeletexString  */
#line 2473 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5078 "asn1p_y.c"
    break;

  case 265: /* BasicString: TOK_UniversalString  */
#line 2474 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5084 "asn1p_y.c"
    break;

  case 266: /* BasicString: TOK_UTF8String  */
#line 2475 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5090 "asn1p_y.c"
    break;

  case 267: /* BasicString: TOK_VideotexString  */
#line 2476 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5099 "asn1p_y.c"
    break;

  case 268: /* BasicString: TOK_VisibleString  */
#line 2480 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5105 "asn1p_y.c"
    break;

  case 269: /* BasicString: TOK_ObjectDescriptor  */
#line 2481 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5111 "asn1p_y.c"
    break;

  case 274: /* optConstraint: %empty  */
#line 2493 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5117 "asn1p_y.c"
    break;

  case 276: /* optManyConstraints: %empty  */
#line 2498 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5123 "asn1p_y.c"
    break;

  case 278: /* optSizeOrConstraint: %empty  */
#line 2503 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5129 "asn1p_y.c"
    break;

  case 280: /* optSizeOrConstraint: SizeConstraint  */
#line 2505 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5137 "asn1p_y.c"
    break;

  case 281: /* Constraint: '(' ConstraintSpec ')'  */
#line 2511 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5145 "asn1p_y.c"
    break;

  case 282: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2515 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
		asn1p_value_free((yyvsp[-1].a_value));
    }
#line 5156 "asn1p_y.c"
    break;

  case 284: /* ManyConstraints: ManyConstraints Constraint  */
#line 2525 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5168 "asn1p_y.c"
    break;

  case 288: /* ElementSetSpecs: "..."  */
#line 2539 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5177 "asn1p_y.c"
    break;

  case 290: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2544 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5188 "asn1p_y.c"
    break;

  case 291: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2550 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5201 "asn1p_y.c"
    break;

  case 293: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2562 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5209 "asn1p_y.c"
    break;

  case 295: /* Unions: Unions UnionMark Intersections  */
#line 2569 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5217 "asn1p_y.c"
    break;

  case 297: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2576 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5225 "asn1p_y.c"
    break;

  case 299: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2584 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5233 "asn1p_y.c"
    break;

  case 301: /* Elements: '(' ElementSetSpec ')'  */
#line 2591 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5246 "asn1p_y.c"
    break;

  case 302: /* SubtypeElements: SingleValue  */
#line 2602 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5257 "asn1p_y.c"
    break;

  case 303: /* SubtypeElements: ContainedSubtype  */
#line 2608 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5268 "asn1p_y.c"
    break;

  case 306: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2621 "asn1p_y.y"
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
#line 5287 "asn1p_y.c"
    break;

  case 310: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2639 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5299 "asn1p_y.c"
    break;

  case 311: /* VSElementSetSpecs: "..."  */
#line 2649 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5308 "asn1p_y.c"
    break;

  case 313: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2654 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5319 "asn1p_y.c"
    break;

  case 314: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2660 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5332 "asn1p_y.c"
    break;

  case 315: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2669 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5343 "asn1p_y.c"
    break;

  case 317: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2679 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5351 "asn1p_y.c"
    break;

  case 319: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2686 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5359 "asn1p_y.c"
    break;

  case 321: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2693 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5367 "asn1p_y.c"
    break;

  case 323: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2700 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5375 "asn1p_y.c"
    break;

  case 325: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2707 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5388 "asn1p_y.c"
    break;

  case 327: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2719 "asn1p_y.y"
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
#line 5403 "asn1p_y.c"
    break;

  case 328: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2733 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5411 "asn1p_y.c"
    break;

  case 329: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2738 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5419 "asn1p_y.c"
    break;

  case 330: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2743 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5429 "asn1p_y.c"
    break;

  case 331: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2748 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5443 "asn1p_y.c"
    break;

  case 332: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2760 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5455 "asn1p_y.c"
    break;

  case 334: /* LowerEndValue: TOK_MIN  */
#line 2770 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5464 "asn1p_y.c"
    break;

  case 336: /* UpperEndValue: TOK_MAX  */
#line 2777 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5473 "asn1p_y.c"
    break;

  case 338: /* BitStringValue: TOK_bstring  */
#line 2785 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5483 "asn1p_y.c"
    break;

  case 339: /* BitStringValue: TOK_hstring  */
#line 2790 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5493 "asn1p_y.c"
    break;

  case 340: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2798 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5503 "asn1p_y.c"
    break;

  case 341: /* ContainedSubtype: DefinedUntaggedType  */
#line 2804 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5513 "asn1p_y.c"
    break;

  case 342: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2810 "asn1p_y.y"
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
#line 5528 "asn1p_y.c"
    break;

  case 343: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2827 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5536 "asn1p_y.c"
    break;

  case 344: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2830 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5546 "asn1p_y.c"
    break;

  case 348: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2838 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5552 "asn1p_y.c"
    break;

  case 349: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2840 "asn1p_y.y"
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
#line 5569 "asn1p_y.c"
    break;

  case 350: /* TypeConstraints: NamedConstraint  */
#line 2853 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5579 "asn1p_y.c"
    break;

  case 351: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2858 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5588 "asn1p_y.c"
    break;

  case 352: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2864 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5601 "asn1p_y.c"
    break;

  case 353: /* optPresenceConstraint: %empty  */
#line 2878 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5607 "asn1p_y.c"
    break;

  case 354: /* optPresenceConstraint: PresenceConstraint  */
#line 2879 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5613 "asn1p_y.c"
    break;

  case 355: /* PresenceConstraint: TOK_PRESENT  */
#line 2883 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5621 "asn1p_y.c"
    break;

  case 356: /* PresenceConstraint: TOK_ABSENT  */
#line 2886 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5629 "asn1p_y.c"
    break;

  case 357: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2889 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5637 "asn1p_y.c"
    break;

  case 361: /* $@5: %empty  */
#line 2904 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5643 "asn1p_y.c"
    break;

  case 362: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2904 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5656 "asn1p_y.c"
    break;

  case 363: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2915 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5669 "asn1p_y.c"
    break;

  case 364: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2923 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5680 "asn1p_y.c"
    break;

  case 365: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2929 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5694 "asn1p_y.c"
    break;

  case 366: /* ConstraintRangeSpec: ".."  */
#line 2941 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5700 "asn1p_y.c"
    break;

  case 367: /* ConstraintRangeSpec: ".." '<'  */
#line 2942 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5706 "asn1p_y.c"
    break;

  case 368: /* ConstraintRangeSpec: '<' ".."  */
#line 2943 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5712 "asn1p_y.c"
    break;

  case 369: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2944 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5718 "asn1p_y.c"
    break;

  case 370: /* TableConstraint: SimpleTableConstraint  */
#line 2947 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5726 "asn1p_y.c"
    break;

  case 371: /* TableConstraint: ComponentRelationConstraint  */
#line 2950 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5734 "asn1p_y.c"
    break;

  case 372: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2959 "asn1p_y.y"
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
#line 5752 "asn1p_y.c"
    break;

  case 373: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2973 "asn1p_y.y"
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
#line 5773 "asn1p_y.c"
    break;

  case 374: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2992 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5781 "asn1p_y.c"
    break;

  case 375: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 3000 "asn1p_y.y"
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
#line 5808 "asn1p_y.c"
    break;

  case 376: /* AtNotationList: AtNotationElement  */
#line 3025 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5819 "asn1p_y.c"
    break;

  case 377: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 3031 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5832 "asn1p_y.c"
    break;

  case 378: /* AtNotationElement: '@' ComponentIdList  */
#line 3045 "asn1p_y.y"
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
#line 5848 "asn1p_y.c"
    break;

  case 379: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3056 "asn1p_y.y"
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
#line 5865 "asn1p_y.c"
    break;

  case 380: /* ComponentIdList: Identifier  */
#line 3072 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5873 "asn1p_y.c"
    break;

  case 381: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3075 "asn1p_y.y"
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
#line 5889 "asn1p_y.c"
    break;

  case 382: /* optMarker: %empty  */
#line 3095 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5898 "asn1p_y.c"
    break;

  case 383: /* optMarker: Marker  */
#line 3099 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5904 "asn1p_y.c"
    break;

  case 384: /* Marker: TOK_OPTIONAL  */
#line 3103 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5913 "asn1p_y.c"
    break;

  case 385: /* Marker: TOK_DEFAULT Value  */
#line 3107 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5922 "asn1p_y.c"
    break;

  case 386: /* IdentifierList: IdentifierElement  */
#line 3114 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5932 "asn1p_y.c"
    break;

  case 387: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3119 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5941 "asn1p_y.c"
    break;

  case 388: /* IdentifierElement: Identifier  */
#line 3125 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5953 "asn1p_y.c"
    break;

  case 389: /* NamedNumberList: NamedNumber  */
#line 3134 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5963 "asn1p_y.c"
    break;

  case 390: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3139 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5972 "asn1p_y.c"
    break;

  case 391: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3146 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5985 "asn1p_y.c"
    break;

  case 392: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3154 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5998 "asn1p_y.c"
    break;

  case 393: /* NamedBitList: NamedBit  */
#line 3164 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6008 "asn1p_y.c"
    break;

  case 394: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3169 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6017 "asn1p_y.c"
    break;

  case 395: /* NamedBit: Identifier '(' "number" ')'  */
#line 3176 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 6030 "asn1p_y.c"
    break;

  case 396: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3184 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6043 "asn1p_y.c"
    break;

  case 397: /* Enumerations: UniverationList  */
#line 3194 "asn1p_y.y"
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
#line 6061 "asn1p_y.c"
    break;

  case 398: /* UniverationList: UniverationElement  */
#line 3209 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6071 "asn1p_y.c"
    break;

  case 399: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3214 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6080 "asn1p_y.c"
    break;

  case 400: /* UniverationElement: Identifier  */
#line 3221 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6092 "asn1p_y.c"
    break;

  case 401: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3228 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6105 "asn1p_y.c"
    break;

  case 402: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3236 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6118 "asn1p_y.c"
    break;

  case 403: /* UniverationElement: SignedNumber  */
#line 3244 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6130 "asn1p_y.c"
    break;

  case 404: /* UniverationElement: "..."  */
#line 3251 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6143 "asn1p_y.c"
    break;

  case 405: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3260 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		asn1p_value_free((yyvsp[0].a_value));
	}
#line 6157 "asn1p_y.c"
    break;

  case 406: /* SignedNumber: "number"  */
#line 3272 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6166 "asn1p_y.c"
    break;

  case 407: /* SignedNumber: "negative number"  */
#line 3276 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6175 "asn1p_y.c"
    break;

  case 408: /* RealValue: TOK_realnumber  */
#line 3283 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6184 "asn1p_y.c"
    break;

  case 409: /* optTag: %empty  */
#line 3314 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6190 "asn1p_y.c"
    break;

  case 410: /* optTag: Tag optJerInstructions  */
#line 3315 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 6199 "asn1p_y.c"
    break;

  case 411: /* optTag: TagBeforeTag  */
#line 3319 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 6208 "asn1p_y.c"
    break;

  case 412: /* optTag: TOK_jer_base64 optTag  */
#line 3323 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6218 "asn1p_y.c"
    break;

  case 413: /* optTag: TOK_jer_instruction optTag  */
#line 3328 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6228 "asn1p_y.c"
    break;

  case 414: /* optJerInstructions: %empty  */
#line 3336 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6234 "asn1p_y.c"
    break;

  case 415: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3337 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6244 "asn1p_y.c"
    break;

  case 416: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3342 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6254 "asn1p_y.c"
    break;

  case 417: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3354 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 6268 "asn1p_y.c"
    break;

  case 418: /* Tag: TagTypeValue TagPlicit  */
#line 3366 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6277 "asn1p_y.c"
    break;

  case 419: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3373 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6286 "asn1p_y.c"
    break;

  case 420: /* TagClass: %empty  */
#line 3379 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6292 "asn1p_y.c"
    break;

  case 421: /* TagClass: TOK_UNIVERSAL  */
#line 3380 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6298 "asn1p_y.c"
    break;

  case 422: /* TagClass: TOK_APPLICATION  */
#line 3381 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6304 "asn1p_y.c"
    break;

  case 423: /* TagClass: TOK_PRIVATE  */
#line 3382 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6310 "asn1p_y.c"
    break;

  case 424: /* TagPlicit: %empty  */
#line 3386 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6316 "asn1p_y.c"
    break;

  case 425: /* TagPlicit: TOK_IMPLICIT  */
#line 3387 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6322 "asn1p_y.c"
    break;

  case 426: /* TagPlicit: TOK_EXPLICIT  */
#line 3388 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6328 "asn1p_y.c"
    break;

  case 427: /* TypeRefName: TOK_typereference  */
#line 3392 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6337 "asn1p_y.c"
    break;

  case 428: /* TypeRefName: TOK_capitalreference  */
#line 3396 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6346 "asn1p_y.c"
    break;

  case 429: /* optIdentifier: %empty  */
#line 3404 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6352 "asn1p_y.c"
    break;

  case 430: /* optIdentifier: Identifier  */
#line 3405 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6360 "asn1p_y.c"
    break;

  case 431: /* Identifier: "identifier"  */
#line 3411 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6369 "asn1p_y.c"
    break;

  case 432: /* IdentifierAsReference: Identifier  */
#line 3418 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6379 "asn1p_y.c"
    break;

  case 433: /* IdentifierAsValue: IdentifierAsReference  */
#line 3425 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6387 "asn1p_y.c"
    break;


#line 6391 "asn1p_y.c"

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

#line 3429 "asn1p_y.y"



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

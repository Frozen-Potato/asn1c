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


#line 230 "asn1p_y.c"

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
  YYSYMBOL_TOK_number = 12,                /* "number"  */
  YYSYMBOL_TOK_number_negative = 13,       /* "negative number"  */
  YYSYMBOL_TOK_realnumber = 14,            /* TOK_realnumber  */
  YYSYMBOL_TOK_tuple = 15,                 /* TOK_tuple  */
  YYSYMBOL_TOK_quadruple = 16,             /* TOK_quadruple  */
  YYSYMBOL_TOK_typereference = 17,         /* TOK_typereference  */
  YYSYMBOL_TOK_capitalreference = 18,      /* TOK_capitalreference  */
  YYSYMBOL_TOK_typefieldreference = 19,    /* TOK_typefieldreference  */
  YYSYMBOL_TOK_valuefieldreference = 20,   /* TOK_valuefieldreference  */
  YYSYMBOL_TOK_Literal = 21,               /* TOK_Literal  */
  YYSYMBOL_TOK_ExtValue_BIT_STRING = 22,   /* TOK_ExtValue_BIT_STRING  */
  YYSYMBOL_TOK_ABSENT = 23,                /* TOK_ABSENT  */
  YYSYMBOL_TOK_ABSTRACT_SYNTAX = 24,       /* TOK_ABSTRACT_SYNTAX  */
  YYSYMBOL_TOK_ALL = 25,                   /* TOK_ALL  */
  YYSYMBOL_TOK_ANY = 26,                   /* TOK_ANY  */
  YYSYMBOL_TOK_APPLICATION = 27,           /* TOK_APPLICATION  */
  YYSYMBOL_TOK_AUTOMATIC = 28,             /* TOK_AUTOMATIC  */
  YYSYMBOL_TOK_BEGIN = 29,                 /* TOK_BEGIN  */
  YYSYMBOL_TOK_BIT = 30,                   /* TOK_BIT  */
  YYSYMBOL_TOK_BMPString = 31,             /* TOK_BMPString  */
  YYSYMBOL_TOK_BOOLEAN = 32,               /* TOK_BOOLEAN  */
  YYSYMBOL_TOK_BY = 33,                    /* TOK_BY  */
  YYSYMBOL_TOK_CHARACTER = 34,             /* TOK_CHARACTER  */
  YYSYMBOL_TOK_CHOICE = 35,                /* TOK_CHOICE  */
  YYSYMBOL_TOK_CLASS = 36,                 /* TOK_CLASS  */
  YYSYMBOL_TOK_COMPONENT = 37,             /* TOK_COMPONENT  */
  YYSYMBOL_TOK_COMPONENTS = 38,            /* TOK_COMPONENTS  */
  YYSYMBOL_TOK_CONSTRAINED = 39,           /* TOK_CONSTRAINED  */
  YYSYMBOL_TOK_CONTAINING = 40,            /* TOK_CONTAINING  */
  YYSYMBOL_TOK_DEFAULT = 41,               /* TOK_DEFAULT  */
  YYSYMBOL_TOK_DEFINITIONS = 42,           /* TOK_DEFINITIONS  */
  YYSYMBOL_TOK_DATE = 43,                  /* TOK_DATE  */
  YYSYMBOL_TOK_DATE_TIME = 44,             /* TOK_DATE_TIME  */
  YYSYMBOL_TOK_DURATION = 45,              /* TOK_DURATION  */
  YYSYMBOL_TOK_DEFINED = 46,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 47,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 48,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 49,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 50,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 51,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 52,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 53,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 54,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 55,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 56,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 57,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 58,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 59,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 60,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 61,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 62,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 63,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 64,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 65,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 66,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 67,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 68,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 69,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 70,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 71,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 72,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 73,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 74,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 75,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 76,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 77,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 78,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 79,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 80,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 81,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 82,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 83,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 84,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 85,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 86,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 87,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 88,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 89,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 90,                   /* TOK_SET  */
  YYSYMBOL_TOK_SETTINGS = 91,              /* TOK_SETTINGS  */
  YYSYMBOL_TOK_SIZE = 92,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 93,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 94,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 95,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 96,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 97,         /* TOK_TeletexString  */
  YYSYMBOL_TOK_TIME = 98,                  /* TOK_TIME  */
  YYSYMBOL_TOK_TIME_OF_DAY = 99,           /* TOK_TIME_OF_DAY  */
  YYSYMBOL_TOK_TRUE = 100,                 /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 101,      /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 102,               /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 103,            /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 104,      /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 105,              /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 106,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 107,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 108,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 109,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 110,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 111,               /* TOK_EXCEPT  */
  YYSYMBOL_112_ = 112,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 113,         /* TOK_INTERSECTION  */
  YYSYMBOL_114_ = 114,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 115,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 116,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 117,            /* "..."  */
  YYSYMBOL_TOK_jer_base64 = 118,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 119,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 120,          /* TOK_jer_control  */
  YYSYMBOL_121_concrete_TypeDeclaration_ = 121, /* "concrete TypeDeclaration"  */
  YYSYMBOL_122_ = 122,                     /* '{'  */
  YYSYMBOL_123_ = 123,                     /* '}'  */
  YYSYMBOL_124_ = 124,                     /* '('  */
  YYSYMBOL_125_ = 125,                     /* ')'  */
  YYSYMBOL_126_ = 126,                     /* ';'  */
  YYSYMBOL_127_ = 127,                     /* ','  */
  YYSYMBOL_128_ = 128,                     /* ':'  */
  YYSYMBOL_129_ = 129,                     /* '.'  */
  YYSYMBOL_130_ = 130,                     /* '['  */
  YYSYMBOL_131_ = 131,                     /* ']'  */
  YYSYMBOL_132_ = 132,                     /* '!'  */
  YYSYMBOL_133_ = 133,                     /* '<'  */
  YYSYMBOL_134_ = 134,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 135,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 136,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 137,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 138,         /* ModuleDefinition  */
  YYSYMBOL_139_1 = 139,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 140,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 141,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 142,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 143,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 144, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 145,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 146,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 147,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 148,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 149,           /* AssignmentList  */
  YYSYMBOL_Assignment = 150,               /* Assignment  */
  YYSYMBOL_optImports = 151,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 152,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 153,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 154,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 155,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 156,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 157,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 158,           /* ImportsElement  */
  YYSYMBOL_optExports = 159,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 160,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 161,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 162,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 163,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 164,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 165,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 166,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 167,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 168,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 169,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 170,          /* ActualParameter  */
  YYSYMBOL_171_2 = 171,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 172,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 173,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 174,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 175,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 176,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 177,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 178,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 179,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 180,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 181,                /* FieldSpec  */
  YYSYMBOL_ClassField = 182,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 183,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 184,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 185,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 186,               /* WithSyntax  */
  YYSYMBOL_187_3 = 187,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 188,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 189,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 190,    /* ExtensionAndException  */
  YYSYMBOL_Type = 191,                     /* Type  */
  YYSYMBOL_TaggedType = 192,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 193,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 194,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 195,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 196,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 197, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 198,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 199,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 200,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 201, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 202, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 203,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 204,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 205,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 206,          /* ValueAssignment  */
  YYSYMBOL_Value = 207,                    /* Value  */
  YYSYMBOL_NonContainingValue = 208,       /* NonContainingValue  */
  YYSYMBOL_209_4 = 209,                    /* $@4  */
  YYSYMBOL_SimpleValue = 210,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 211,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 212, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 213,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 214,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 215,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 216,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 217, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 218,              /* BuiltinType  */
  YYSYMBOL_BasicString = 219,              /* BasicString  */
  YYSYMBOL_UnionMark = 220,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 221,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 222,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 223,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 224,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 225,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 226,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 227,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 228,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 229,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 230,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 231,                   /* Unions  */
  YYSYMBOL_Intersections = 232,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 233,     /* IntersectionElements  */
  YYSYMBOL_Elements = 234,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 235,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 236,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 237,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 238,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 239,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 240,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 241,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 242,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 243,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 244,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 245,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 246,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 247,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 248,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 249,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 250,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 251,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 252,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 253,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 254,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 255,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 256,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 257,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 258,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 259,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 260,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 261,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 262,    /* UserDefinedConstraint  */
  YYSYMBOL_263_5 = 263,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 264,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 265,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 266,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 267,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 268, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 269,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 270,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 271,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 272,                /* optMarker  */
  YYSYMBOL_Marker = 273,                   /* Marker  */
  YYSYMBOL_IdentifierList = 274,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 275,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 276,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 277,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 278,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 279,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 280,             /* Enumerations  */
  YYSYMBOL_UniverationList = 281,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 282,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 283,             /* SignedNumber  */
  YYSYMBOL_RealValue = 284,                /* RealValue  */
  YYSYMBOL_optTag = 285,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 286,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 287,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 288,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 289,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 290,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 291,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 292,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 293,            /* optIdentifier  */
  YYSYMBOL_Identifier = 294,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 295,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 296         /* IdentifierAsValue  */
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
#define YYLAST   1674

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  135
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  162
/* YYNRULES -- Number of rules.  */
#define YYNRULES  414
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  668

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   374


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
       2,     2,     2,   132,     2,     2,     2,     2,     2,     2,
     124,   125,     2,     2,   127,     2,   129,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   128,   126,
     133,     2,     2,     2,   134,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   130,     2,   131,   112,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   122,   114,   123,     2,     2,     2,     2,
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
     105,   106,   107,   108,   109,   110,   111,   113,   115,   116,
     117,   118,   119,   120,   121
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   494,   494,   497,   503,   508,   525,   525,   555,   556,
     560,   563,   569,   575,   584,   588,   592,   602,   603,   612,
     615,   624,   627,   630,   633,   637,   660,   661,   670,   683,
     686,   703,   710,   724,   731,   737,   749,   762,   763,   766,
     776,   782,   783,   786,   791,   798,   799,   810,   821,   826,
     833,   839,   845,   855,   856,   868,   871,   874,   882,   887,
     894,   900,   906,   915,   918,   926,   956,   966,   974,  1000,
    1033,  1040,  1057,  1064,  1073,  1084,  1097,  1102,  1107,  1112,
    1118,  1127,  1132,  1139,  1140,  1146,  1149,  1157,  1165,  1179,
    1179,  1208,  1209,  1212,  1217,  1224,  1238,  1239,  1243,  1251,
    1257,  1265,  1271,  1276,  1287,  1307,  1318,  1330,  1336,  1339,
    1346,  1356,  1357,  1361,  1368,  1378,  1388,  1399,  1412,  1428,
    1454,  1483,  1496,  1507,  1519,  1530,  1542,  1565,  1577,  1590,
    1591,  1598,  1618,  1626,  1643,  1644,  1651,  1650,  1659,  1663,
    1670,  1674,  1683,  1687,  1693,  1701,  1710,  1721,  1724,  1733,
    1755,  1777,  1802,  1809,  1828,  1829,  1832,  1833,  1839,  1845,
    1851,  1865,  1879,  1885,  1897,  1912,  1920,  1928,  1939,  1950,
    1975,  1979,  1986,  1994,  2003,  2007,  2012,  2021,  2026,  2031,
    2039,  2045,  2060,  2069,  2081,  2082,  2091,  2092,  2093,  2101,
    2101,  2110,  2115,  2120,  2125,  2126,  2127,  2128,  2132,  2134,
    2140,  2158,  2182,  2196,  2214,  2218,  2226,  2231,  2236,  2243,
    2254,  2268,  2269,  2275,  2276,  2281,  2282,  2283,  2284,  2285,
    2286,  2287,  2288,  2289,  2290,  2291,  2292,  2293,  2294,  2295,
    2296,  2297,  2304,  2305,  2306,  2310,  2316,  2321,  2326,  2331,
    2336,  2345,  2346,  2350,  2354,  2355,  2356,  2357,  2358,  2362,
    2363,  2364,  2365,  2369,  2370,  2377,  2377,  2378,  2378,  2382,
    2383,  2387,  2388,  2392,  2393,  2394,  2400,  2406,  2407,  2416,
    2416,  2418,  2421,  2425,  2426,  2432,  2443,  2444,  2450,  2451,
    2457,  2458,  2465,  2466,  2472,  2473,  2484,  2490,  2496,  2497,
    2499,  2500,  2501,  2503,  2513,  2517,  2518,  2524,  2533,  2542,
    2543,  2549,  2550,  2556,  2557,  2563,  2564,  2570,  2571,  2582,
    2583,  2597,  2602,  2607,  2612,  2624,  2633,  2634,  2640,  2641,
    2646,  2649,  2654,  2662,  2668,  2674,  2691,  2694,  2700,  2701,
    2701,  2702,  2704,  2717,  2722,  2728,  2742,  2743,  2747,  2750,
    2753,  2761,  2762,  2763,  2768,  2767,  2779,  2787,  2793,  2805,
    2806,  2807,  2808,  2811,  2814,  2823,  2837,  2856,  2862,  2868,
    2882,  2893,  2909,  2912,  2932,  2936,  2940,  2944,  2951,  2956,
    2962,  2971,  2976,  2983,  2991,  3001,  3006,  3013,  3021,  3031,
    3046,  3051,  3058,  3065,  3073,  3081,  3088,  3099,  3103,  3110,
    3141,  3142,  3146,  3150,  3155,  3163,  3164,  3169,  3181,  3193,
    3200,  3206,  3207,  3208,  3209,  3213,  3214,  3215,  3219,  3223,
    3231,  3232,  3238,  3245,  3252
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
  "\"number\"", "\"negative number\"", "TOK_realnumber", "TOK_tuple",
  "TOK_quadruple", "TOK_typereference", "TOK_capitalreference",
  "TOK_typefieldreference", "TOK_valuefieldreference", "TOK_Literal",
  "TOK_ExtValue_BIT_STRING", "TOK_ABSENT", "TOK_ABSTRACT_SYNTAX",
  "TOK_ALL", "TOK_ANY", "TOK_APPLICATION", "TOK_AUTOMATIC", "TOK_BEGIN",
  "TOK_BIT", "TOK_BMPString", "TOK_BOOLEAN", "TOK_BY", "TOK_CHARACTER",
  "TOK_CHOICE", "TOK_CLASS", "TOK_COMPONENT", "TOK_COMPONENTS",
  "TOK_CONSTRAINED", "TOK_CONTAINING", "TOK_DEFAULT", "TOK_DEFINITIONS",
  "TOK_DATE", "TOK_DATE_TIME", "TOK_DURATION", "TOK_DEFINED",
  "TOK_EMBEDDED", "TOK_ENCODED", "TOK_ENCODING_CONTROL", "TOK_END",
  "TOK_ENUMERATED", "TOK_EXPLICIT", "TOK_EXPORTS", "TOK_EXTENSIBILITY",
  "TOK_EXTERNAL", "TOK_FALSE", "TOK_FROM", "TOK_GeneralizedTime",
  "TOK_GeneralString", "TOK_GraphicString", "TOK_IA5String",
  "TOK_IDENTIFIER", "TOK_IMPLICIT", "TOK_IMPLIED", "TOK_IMPORTS",
  "TOK_INCLUDES", "TOK_INSTANCE", "TOK_INSTRUCTIONS", "TOK_INTEGER",
  "TOK_ISO646String", "TOK_MAX", "TOK_MIN", "TOK_MINUS_INFINITY",
  "TOK_NULL", "TOK_NumericString", "TOK_OBJECT", "TOK_ObjectDescriptor",
  "TOK_OCTET", "TOK_OF", "TOK_OPTIONAL", "TOK_PATTERN", "TOK_PDV",
  "TOK_PLUS_INFINITY", "TOK_PRESENT", "TOK_PrintableString", "TOK_PRIVATE",
  "TOK_REAL", "TOK_RELATIVE_OID", "TOK_SEQUENCE", "TOK_SET",
  "TOK_SETTINGS", "TOK_SIZE", "TOK_STRING", "TOK_SYNTAX", "TOK_T61String",
  "TOK_TAGS", "TOK_TeletexString", "TOK_TIME", "TOK_TIME_OF_DAY",
  "TOK_TRUE", "TOK_TYPE_IDENTIFIER", "TOK_UNIQUE", "TOK_UNIVERSAL",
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
  "Type", "TaggedType", "DefinedUntaggedType", "UntaggedType",
  "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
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

#define YYPACT_NINF (-484)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-410)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     225,  -484,  -484,   416,    63,   416,  -484,  -484,   416,  -484,
    -484,   -37,    53,    33,  -484,  -484,  -484,  -484,    60,  -484,
     -11,   386,  -484,  -484,   124,   101,   125,   184,   117,   202,
     339,   386,  -484,   224,  -484,  -484,  -484,  -484,  -484,   379,
    -484,  -484,    85,   265,   304,  -484,   381,  -484,   350,  -484,
     237,  -484,   329,  -484,  -484,   255,  1483,  -484,  -484,  -484,
     493,   363,  -484,   383,   493,  -484,     5,  -484,   349,  -484,
    -484,   471,  -484,  -484,  -484,  -484,  -484,  -484,  -484,  -484,
    -484,  -484,  -484,  -484,  -484,  1483,  -484,  -484,  -484,  -484,
    -484,    42,   348,  -484,  -484,  -484,  -484,   416,   493,   394,
     399,  -484,   239,   203,   203,  1329,    70,   537,  -484,  1566,
    -484,   325,   226,  1329,   573,   -37,  -484,  -484,  -484,   459,
    -484,  -484,  -484,  -484,   223,   391,   460,   541,   490,  -484,
     491,   466,  -484,  -484,  -484,   507,   468,  -484,  -484,   512,
     472,  -484,   531,   504,  -484,  -484,   -24,   216,  -484,  -484,
    -484,  -484,   -28,  -484,   470,   475,  -484,    65,  -484,  -484,
    -484,  -484,  -484,  1566,  -484,  -484,  -484,  -484,   588,   492,
     483,   484,  -484,   325,   325,   486,  -484,  -484,  -484,   104,
     447,  -484,  -484,   480,   508,   358,    21,   584,   500,  -484,
     177,  -484,   113,   542,   618,  -484,  -484,   475,   309,   694,
     552,  -484,  -484,   309,   554,    47,  1329,   493,  -484,  -484,
     475,  -484,  -484,   593,   502,   501,   811,  -484,  -484,  -484,
    -484,   203,  -484,  -484,  -484,  -484,  -484,  -484,  -484,  -484,
     506,   510,   447,  -484,  -484,  -484,  -484,  -484,  -484,  -484,
    -484,  -484,  -484,  -484,  -484,   513,    91,  -484,   122,   300,
     278,  -484,   516,  -484,   517,  -484,  -484,   518,  -484,  -484,
    -484,  -484,   318,  -484,  -484,   618,   618,   523,   345,  -484,
    -484,  -484,  -484,   203,  -484,   519,   529,  -484,  -484,   533,
    -484,   346,  -484,   534,  -484,   571,   536,   539,  -484,  -484,
      29,   203,   532,   535,   561,   572,   640,   203,   641,  -484,
     475,   203,  -484,  -484,   414,   666,   526,  -484,   416,  1030,
     475,  -484,  -484,   475,   559,  -484,  -484,   549,   451,   455,
    -484,   566,  -484,  -484,  -484,  -484,  -484,    15,    78,  -484,
    -484,  -484,  -484,  -484,  -484,   557,  -484,   618,   562,   618,
     239,   683,  -484,  -484,  -484,  -484,   563,  -484,   354,  -484,
    -484,  -484,  -484,  -484,   325,   567,   493,  -484,   578,   447,
     569,   928,  -484,   590,   587,   451,   455,  -484,   583,  -484,
     713,   618,   618,  -484,   319,   447,  -484,  -484,   593,   157,
    -484,   203,  -484,    29,   475,    29,   268,    29,   243,   615,
     615,   268,    29,   609,   480,   551,   551,   551,  -484,   618,
    -484,   361,  -484,   596,   495,  -484,    99,  1566,   475,  -484,
    -484,   113,   495,  -484,   618,   495,   203,  -484,    79,   447,
    -484,  -484,  -484,    29,   505,   474,  1234,  -484,   599,   674,
     447,  -484,  -484,  -484,  -484,  -484,   475,   605,    28,   604,
    -484,  -484,  -484,   613,  -484,  -484,  1234,  -484,  -484,  1234,
    1234,   598,   616,   521,   601,   203,  -484,  -484,   203,  -484,
    -484,   492,   319,  -484,   593,  1421,   447,  -484,  -484,  1132,
    -484,   928,   611,  -484,   623,  1132,  1132,  1132,   447,   621,
     622,  -484,   739,  -484,  -484,  -484,   401,   593,   538,   244,
    -484,  -484,   475,  -484,   553,  -484,  -484,    29,   -48,  -484,
      29,    29,  -484,  -484,   653,  -484,  -484,  -484,   518,   518,
    -484,  -484,  -484,   618,   436,  -484,  -484,  -484,   736,  -484,
    -484,  -484,  -484,   631,   632,  -484,   633,   634,  -484,   736,
    -484,  -484,  -484,  -484,  -484,   728,  -484,  -484,  -484,    25,
    -484,  -484,  -484,  -484,   416,  -484,   635,   455,  -484,  -484,
    -484,   643,  -484,  -484,  -484,    50,   418,  -484,  -484,  -484,
    -484,   739,  -484,  -484,  -484,  -484,  -484,  -484,   638,   455,
    -484,  -484,  -484,   593,   593,  -484,  -484,   419,   644,   518,
    -484,  -484,  -484,  -484,    29,  -484,  -484,   645,  -484,   649,
     652,   650,   177,  -484,  -484,  -484,  -484,   105,   319,   447,
     656,   425,  -484,  -484,   475,   657,  1030,  -484,   618,   655,
    -484,  -484,   601,  -484,  -484,   928,   426,   427,  -484,   551,
    -484,  -484,  -484,  -484,  -484,    35,  -484,    48,   739,  -484,
     618,  -484,   618,    24,  -484,  -484,  -484,   655,   618,  -484,
    -484,  -484,  -484,   518,    73,  -484,   177,  -484,   428,  -484,
    -484,  -484,  -484,  -484,  -484,  -484,  -484,  -484,    73,   213,
    -484,  -484,  -484,  -484,   108,  -484,  -484,  -484
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   408,   409,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   412,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     241,     0,   242,   243,   244,   245,   246,   254,   247,   248,
     249,   250,   251,   252,   253,    28,    29,    33,    31,    32,
      36,   390,   390,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   390,   390,   390,     0,   401,     0,   147,     0,
     392,   395,   405,     0,     0,    45,    49,    51,    34,     0,
      71,    70,   393,   394,   165,   166,     0,   162,     0,   215,
       0,     0,   226,   228,   229,     0,   233,   220,   224,     0,
     232,   213,     0,     0,   216,   219,   263,   263,   225,   227,
     223,   155,     0,    74,     0,   261,   154,    66,   235,   214,
     231,   156,   230,     0,    76,   403,   404,   402,     0,     0,
     165,   166,   148,   395,   395,   391,   407,   406,   399,     0,
       0,    46,    47,     0,     0,     0,     0,     0,   234,   222,
     390,   221,     0,     0,     0,   218,   217,     0,   390,     0,
       0,   264,   265,   390,     0,   390,     0,     0,   150,   267,
     262,    68,    69,     0,     0,     0,     0,    64,   396,   397,
     398,   390,   321,   206,   322,   387,   388,   389,   207,   208,
       0,     0,     0,   192,   191,   193,   189,   182,   184,   186,
     187,   196,   197,   194,   195,   413,   414,   198,   390,   390,
       0,   113,   409,   167,   409,   175,   176,   169,   172,   174,
     168,   240,     0,   368,   370,     0,     0,   144,     0,   102,
     108,   109,   152,   390,   386,     0,   379,   380,   385,   382,
     164,     0,   371,     0,   312,     0,     0,    92,    93,   101,
     364,   390,   165,   166,     0,     0,     0,   390,     0,   233,
       0,   390,   232,   317,     0,     0,     0,   272,   189,     0,
     261,   324,   320,   261,     0,   269,   271,   273,   276,   278,
     280,   282,   284,   288,   289,   291,   292,     0,   286,   287,
     290,   270,   341,   343,   342,   353,   354,   410,     0,   410,
     390,     0,    75,    78,    77,   268,   191,    89,     0,    81,
      83,    86,    87,    85,   395,   413,     0,   400,     0,     0,
     294,     0,   309,     0,   295,   299,   301,   303,   305,   307,
       0,     0,     0,   185,     0,     0,   200,   201,     0,   180,
     177,   390,   116,   364,   129,   364,   364,   364,   180,   111,
     111,   364,   364,   134,     0,     0,     0,     0,   239,     0,
     163,     0,   375,     0,     0,   157,   390,     0,   261,   107,
     237,     0,     0,   236,     0,     0,   390,   158,   390,     0,
     366,    99,   365,   364,     0,     0,     0,   234,     0,   346,
       0,   311,   323,   313,   314,   293,     0,     0,     0,     0,
     149,   325,   266,     0,   255,   256,     0,   257,   258,     0,
       0,   349,     0,     0,     0,   390,   411,   159,   390,    73,
      72,     0,     0,    67,     0,     0,     0,    80,    79,     0,
     310,     0,     0,    63,     0,     0,     0,     0,     0,   202,
     203,   211,   190,   209,   212,   188,     0,     0,     0,   364,
     117,   127,   130,   125,     0,   124,   128,   364,   111,   112,
     364,   364,   122,   123,     0,   110,   135,   114,   170,   171,
     173,   369,   238,     0,     0,   145,   146,   413,    96,   103,
     153,   151,   381,     0,     0,   372,     0,     0,   100,    96,
      94,   367,    98,   277,   344,     0,   347,   328,   326,     0,
     327,   329,   330,   355,     0,   285,   274,   279,   281,   283,
     350,   351,   319,   315,   318,     0,     0,   358,   152,   152,
      65,    90,    82,    84,    88,   300,   298,   308,   296,   302,
     304,   306,   183,     0,     0,   210,   199,     0,   181,   131,
     126,   178,   179,   119,   364,   121,   118,     0,   376,     0,
       0,     0,   390,   384,   383,   374,   373,   390,     0,     0,
       0,     0,   333,   414,   259,     0,     0,   352,     0,   360,
     362,   357,     0,   160,   161,     0,     0,     0,   133,     0,
     120,   136,   377,   378,    97,     0,   105,     0,   345,   348,
       0,   331,     0,   336,   260,   356,   275,   361,     0,   359,
     297,   204,   205,   132,     0,   104,   390,    95,     0,   334,
     339,   340,   338,   335,   337,   363,   140,   141,     0,     0,
     138,   142,   106,   332,     0,   137,   139,   143
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -484,  -484,   784,   390,  -484,  -484,   673,  -484,   772,  -484,
    -484,   764,  -484,  -484,  -484,   711,  -484,  -484,  -484,  -484,
    -484,   733,  -484,   706,  -484,  -484,  -484,   745,   347,  -484,
     -94,  -484,   693,   603,  -369,   343,  -484,   607,   215,   284,
     396,  -484,  -484,  -399,   477,  -313,  -484,   421,   581,  -484,
    -484,  -484,  -484,   173,  -371,  -190,   134,  -484,  -484,   -85,
    -168,  -484,    16,   430,  -484,   639,  -354,   437,  -222,   586,
     589,  -484,  -220,  -175,  -484,  -164,  -153,  -484,  -428,  -484,
    -484,   -76,  -484,  -484,    26,   479,  -363,  -484,   -98,   686,
    -108,   -47,  -484,  -484,  -484,  -291,  -484,   393,   397,  -359,
    -189,  -484,  -338,  -484,   365,   371,  -172,  -484,  -484,   432,
    -484,  -484,  -484,  -484,   395,  -484,  -484,  -484,  -484,  -484,
    -484,  -484,   219,   218,  -484,  -484,  -484,  -484,  -484,  -484,
    -484,  -484,  -484,  -484,  -484,   240,   245,  -233,  -484,  -484,
     458,  -484,   445,  -484,   351,  -484,  -484,   449,  -141,  -484,
    -102,  -147,  -158,   -91,  -484,  -484,  -484,   -39,   522,   -12,
    -483,  -331
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     182,    65,    66,    67,    46,    47,    50,    51,   217,    87,
     310,    88,   152,   153,   348,   349,   462,   286,   287,   592,
     288,   268,   625,   269,   120,   500,   250,   251,   383,   384,
     505,   506,   644,   659,   660,   270,   107,   108,   311,   350,
     271,   407,   408,   155,   156,   157,   257,   258,   259,   386,
     387,    89,   237,   312,   374,   239,   240,   241,   482,   483,
     158,   313,   160,   161,   162,   446,   449,   633,   208,   200,
     209,   210,   314,   315,   316,   317,   318,   319,   320,   321,
     362,   363,   364,   365,   366,   367,   368,   369,   323,   324,
     325,   326,   327,   553,   328,   242,   329,   330,   538,   540,
     541,   542,   601,   602,   653,   654,   331,   332,   598,   333,
     453,   334,   335,   336,   556,   557,   609,   421,   422,   262,
     263,   281,   282,   401,   402,   275,   276,   277,   243,   244,
     109,   175,   110,   111,   112,   168,   178,     7,   455,   245,
     246,   247
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   122,   123,   476,    52,   238,    20,   519,   289,   486,
     322,   151,   373,   289,   163,   151,    68,    91,   439,   151,
     154,    52,   163,   472,   172,    68,   218,   219,   154,   159,
     290,    53,    15,   159,   561,   290,    15,   159,   201,   201,
     645,   508,   509,    69,    92,   102,    91,   650,    53,   351,
     340,   278,    69,   647,   499,   353,   603,   238,   115,    68,
     352,    15,    97,     9,    15,    16,   164,   533,   197,   151,
     419,    15,    16,    92,   164,    21,   199,   501,   214,   656,
     211,   212,    90,   529,   220,    12,    69,   159,   272,   284,
      15,   549,   255,   256,   657,   205,   272,   165,   198,   206,
     199,   272,   345,   518,   651,   409,   376,   377,   652,   420,
      15,    90,   151,    24,   656,   163,    15,   285,   577,   151,
     322,   154,   354,   423,    15,   225,   226,   255,   256,   657,
     159,   451,    98,   566,   579,   -26,    33,   159,    43,   470,
     379,   380,   600,   285,   261,   253,   260,   603,   452,   603,
     491,   543,   493,   495,   496,   485,   166,   544,   502,   503,
     103,   104,   646,   381,   105,   103,   104,   164,   343,    34,
     628,   272,   106,   167,   264,   418,    17,   106,   273,   608,
     279,    37,   283,    22,   238,   584,   291,   213,    15,   272,
     532,   291,   431,   626,  -316,   344,   267,   103,   104,   531,
     238,   355,   382,   658,   616,   617,   476,   465,   604,   106,
     536,  -316,   440,   378,   351,   441,   267,   103,   104,   656,
     353,    35,   267,   103,   104,   352,   114,   221,   289,   106,
     274,   206,   255,   256,   657,   106,   121,   322,   658,   667,
     103,   104,     1,     2,   238,  -115,   564,   662,   528,  -115,
     290,   515,   106,   400,   403,   238,   580,   322,   572,   523,
     322,   322,   526,   516,   583,   643,    15,   585,   586,   438,
     278,   524,     1,     2,   527,   119,    15,   640,   176,   487,
      36,   199,     1,     2,   151,   419,   488,   354,   666,   177,
      48,   238,   434,   666,   267,   103,   104,   565,    38,   604,
     351,   604,   159,   238,   272,   571,   353,   106,   197,   419,
     521,   352,    62,   151,   272,   636,   272,   467,   388,   380,
      15,   103,   104,   351,   420,   456,   481,   456,   537,   353,
      15,   159,   489,   106,   352,     3,   665,   492,   203,   341,
     199,   498,    39,   658,   468,   497,  -408,   285,   420,    41,
    -408,   620,   184,   558,    54,   370,   559,   103,   104,   479,
     480,   590,   484,    59,    60,   487,   355,   199,   199,   106,
     151,   151,   488,   354,   220,     1,   254,   255,   256,   629,
     563,   345,   385,   390,   345,   253,   260,   264,   159,   159,
     345,    49,   517,   151,   273,    10,   354,   494,    10,   279,
     517,   393,   283,   517,    25,   394,   291,   289,    42,   351,
     351,   159,   479,   480,    26,   353,   353,   322,   103,   104,
     352,   352,   661,   433,   238,    15,   267,   103,   104,   290,
     106,   429,   -91,     1,     2,   432,   661,   661,    27,   106,
      28,   398,   661,   173,   174,   399,    55,    15,   589,    29,
     484,    61,   355,   230,   231,   222,   223,   224,    15,   225,
     226,   227,   228,   229,   230,   231,   103,   104,   405,   413,
     113,    99,   406,   414,   460,   355,    58,   463,   106,   151,
     151,   464,   354,   354,   512,    15,    94,   232,   513,   100,
     272,     1,   254,   255,   256,   272,   634,   159,   159,   248,
     249,   403,   517,   233,    15,   605,    15,   225,   226,    95,
       1,     2,   230,   231,  -409,   490,    15,   117,  -409,   118,
     185,   234,     1,   252,   576,     1,   252,   517,   464,   222,
     223,   224,    15,   225,   226,   227,   228,   229,   230,   231,
     169,   611,   618,   610,   272,   612,   464,   235,   631,   641,
     642,   663,   632,   464,   464,   632,   578,   255,   256,   170,
     171,   355,   355,   436,   437,   444,   445,   447,   448,   236,
     255,   256,   581,   582,   613,   614,   180,   233,   202,   202,
     273,   183,   186,   188,   189,   291,   484,   187,   190,   191,
     192,   193,   552,   195,   194,   234,   610,   196,   207,   199,
     215,   222,   223,   224,    15,   225,   226,   227,   228,   229,
     292,   293,   184,   185,   216,   126,   106,   265,   517,   127,
     517,   235,   266,   128,    70,   129,   655,   130,   131,    15,
     356,   337,   357,   339,   273,   371,   132,   133,   134,   372,
     135,   375,   410,   236,   136,   395,   396,   397,   137,   233,
     416,   138,    72,    73,    74,   404,   411,   412,   415,   417,
     139,   424,   140,    75,   425,   427,   418,   346,    76,   142,
      77,   143,   426,   428,   430,   435,   443,   450,    78,   454,
     144,   145,   146,   147,   442,   457,   461,  -213,    79,   469,
      80,   148,   149,   235,   477,   466,   471,    81,   150,    82,
      83,    84,   222,   223,   224,    15,   225,   226,   227,   228,
     229,   292,   293,   473,   474,   347,   478,   499,   504,   294,
     514,   534,   535,   106,   295,    70,   129,   539,   130,   545,
     546,   550,   551,   296,   297,   555,   567,   132,   133,   134,
     568,   135,   298,   573,   574,   299,   575,   587,   591,   137,
     233,   300,   138,    72,    73,    74,   593,   594,   595,   596,
     301,   599,   606,   302,    75,   615,   303,   621,   234,    76,
     142,    77,   143,   619,   622,   304,   607,   623,   624,    78,
     635,   144,   145,   630,   638,   305,   197,     8,   181,    79,
      23,    80,   148,   149,   235,    40,   101,    96,    81,   150,
      82,    83,    84,   306,   116,    93,   179,   562,   560,   342,
     338,   307,   627,   597,   530,   507,   308,   459,   309,   222,
     223,   224,    15,   225,   226,   227,   228,   229,   292,   293,
     389,   664,   280,   204,   510,   391,   358,   520,   392,   547,
     569,   295,    70,   129,   475,   130,   548,   570,   554,   648,
     649,   359,   639,   637,   132,   133,   134,   511,   135,   525,
     522,   458,   299,     0,   588,     0,   137,   233,   300,   138,
      72,    73,    74,     0,     0,     0,     0,   301,     0,     0,
     302,    75,     0,   303,     0,   234,    76,   142,    77,   143,
       0,     0,   304,     0,     0,     0,    78,     0,   144,   145,
       0,     0,   305,   197,     0,     0,    79,     0,    80,   148,
     149,   235,     0,     0,     0,    81,   150,    82,    83,    84,
     306,     0,     0,     0,     0,     0,     0,     0,   360,     0,
       0,     0,     0,   236,     0,   361,   222,   223,   224,    15,
     225,   226,   227,   228,   229,   292,   293,     0,     0,     0,
       0,     0,     0,   358,     0,     0,     0,     0,   295,    70,
     129,     0,   130,     0,     0,     0,     0,     0,   359,     0,
       0,   132,   133,   134,     0,   135,     0,     0,     0,   299,
       0,     0,     0,   137,   233,   300,   138,    72,    73,    74,
       0,     0,     0,     0,   301,     0,     0,   302,    75,     0,
     303,     0,   234,    76,   142,    77,   143,     0,     0,   304,
       0,     0,     0,    78,     0,   144,   145,     0,     0,   305,
     197,     0,     0,    79,     0,    80,   148,   149,   235,     0,
       0,     0,    81,   150,    82,    83,    84,   306,   222,   223,
     224,    15,   225,   226,   227,   228,   229,   292,   293,     0,
     236,     0,   361,     0,     0,   294,     0,     0,     0,     0,
     295,    70,   129,     0,   130,     0,     0,     0,     0,     0,
       0,     0,     0,   132,   133,   134,     0,   135,     0,     0,
       0,   299,     0,     0,     0,   137,   233,   300,   138,    72,
      73,    74,     0,     0,     0,     0,   301,     0,     0,   302,
      75,     0,   303,     0,   234,    76,   142,    77,   143,     0,
       0,   304,     0,     0,     0,    78,     0,   144,   145,     0,
       0,   305,   197,     0,     0,    79,     0,    80,   148,   149,
     235,     0,     0,     0,    81,   150,    82,    83,    84,   306,
     222,   223,   224,    15,   225,   226,   227,   228,   229,   292,
     293,     0,   236,     0,   309,     0,     0,     0,     0,     0,
       0,     0,   295,    70,   129,     0,   130,     0,     0,     0,
       0,     0,   359,     0,     0,   132,   133,   134,     0,   135,
       0,     0,     0,   299,     0,     0,     0,   137,   233,   300,
     138,    72,    73,    74,     0,     0,     0,     0,   301,     0,
       0,   302,    75,     0,   303,     0,   234,    76,   142,    77,
     143,     0,     0,   304,     0,     0,     0,    78,     0,   144,
     145,     0,     0,   305,   197,     0,     0,    79,     0,    80,
     148,   149,   235,     0,     0,     0,    81,   150,    82,    83,
      84,   306,   222,   223,   224,    15,   225,   226,   227,   228,
     229,   292,   293,     0,   236,     0,   361,     0,     0,     0,
       0,     0,     0,     0,   295,    70,   129,     0,   130,     0,
       0,     0,     0,     0,     0,     0,     0,   132,   133,   134,
       0,   135,     0,     0,     0,   299,     0,     0,     0,   137,
     233,   300,   138,    72,    73,    74,     0,     0,     0,     0,
     301,     0,     0,   302,    75,     0,   303,     0,   234,    76,
     142,    77,   143,     0,     0,   304,     0,     0,     0,    78,
       0,   144,   145,     0,     0,   305,   197,     0,     0,    79,
       0,    80,   148,   149,   235,     0,     0,     0,    81,   150,
      82,    83,    84,   306,     0,     0,   124,   125,     0,     0,
       0,   126,     0,     0,     0,   127,   236,     0,   309,   128,
      70,   129,     0,   130,   131,     0,     0,     0,     0,     0,
       0,     0,   132,   133,   134,     0,   135,     0,     0,     0,
     136,     0,     0,     0,   137,     0,     0,   138,    72,    73,
      74,     0,     0,     0,     0,     0,   139,     0,   140,    75,
       0,     0,     0,   141,    76,   142,    77,   143,     0,     0,
       0,     0,     0,     0,    78,     0,   144,   145,   146,   147,
       0,     0,     0,     0,    79,     0,    80,   148,   149,     0,
       0,     0,     0,    81,   150,    82,    83,    84,   170,   171,
       0,     0,     0,   126,     0,     0,     0,   127,     0,     0,
       0,   128,    70,   129,     0,   130,   131,     0,     0,   106,
       0,     0,     0,     0,   132,   133,   134,     0,   135,     0,
       0,     0,   136,     0,     0,     0,   137,     0,     0,   138,
      72,    73,    74,     0,     0,     0,     0,     0,   139,     0,
     140,    75,     0,     0,    15,   141,    76,   142,    77,   143,
       1,     2,     0,     0,     0,     0,    78,     0,   144,   145,
     146,   147,     0,     0,    70,     0,    79,     0,    80,   148,
     149,     0,     0,     0,     0,    81,   150,    82,    83,    84,
       0,     0,    71,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    72,    73,    74,     0,     0,     0,     0,     0,
       0,   106,     0,    75,     0,     0,     0,     0,    76,     0,
      77,     0,     0,     0,     0,     0,     0,     0,    78,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    79,     0,
      80,     0,     0,   170,   171,     0,     0,    81,   126,    82,
      83,    84,   127,     0,     0,     0,   128,    70,   129,     0,
     130,   131,     0,     0,     0,     0,     0,     0,     0,   132,
     133,   134,     0,   135,     0,     0,     0,   136,     0,     0,
       0,   137,     0,     0,   138,    72,    73,    74,     0,     0,
       0,     0,     0,   139,     0,   140,    75,     0,     0,     0,
     141,    76,   142,    77,   143,     0,     0,     0,     0,     0,
       0,    78,     0,   144,   145,   146,   147,     0,     0,     0,
       0,    79,     0,    80,   148,   149,     0,     0,     0,     0,
      81,   150,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   103,   104,   366,    43,   180,    18,   406,   198,   378,
     199,   105,   232,   203,   105,   109,    55,    56,   309,   113,
     105,    60,   113,   361,   109,    64,   173,   174,   113,   105,
     198,    43,    11,   109,   462,   203,    11,   113,   146,   147,
       5,   395,   396,    55,    56,     3,    85,    23,    60,   213,
       3,   192,    64,     5,   102,   213,   539,   232,    97,    98,
     213,    11,    57,     0,    11,    12,   105,   426,    92,   163,
      41,    11,    12,    85,   113,    42,   124,   390,   163,     6,
      15,    16,    56,     4,   175,   122,    98,   163,   190,   197,
      11,   450,    19,    20,    21,   123,   198,    27,   122,   127,
     124,   203,   210,     4,    80,   273,    15,    16,    84,    80,
      11,    85,   206,   124,     6,   206,    11,    38,   487,   213,
     309,   206,   213,   291,    11,    12,    13,    19,    20,    21,
     206,   116,   127,   471,   488,    50,    12,   213,    53,   359,
      18,    19,   117,    38,   123,   184,   185,   630,   133,   632,
     383,   123,   385,   386,   387,   375,    86,   129,   391,   392,
     118,   119,   127,    41,   122,   118,   119,   206,   207,    68,
     598,   273,   130,   103,   186,   127,   123,   130,   190,   129,
     192,    64,   194,   123,   359,   498,   198,   122,    11,   291,
     423,   203,   300,   592,   116,   207,   117,   118,   119,   419,
     375,   213,    80,   130,   573,   574,   569,   354,   539,   130,
     430,   133,   310,   122,   378,   313,   117,   118,   119,     6,
     378,    96,   117,   118,   119,   378,    92,   123,   418,   130,
     117,   127,    19,    20,    21,   130,   102,   426,   130,   131,
     118,   119,    17,    18,   419,   123,   466,   646,   416,   127,
     418,   404,   130,   265,   266,   430,   489,   446,   478,   412,
     449,   450,   415,   404,   497,   619,    11,   500,   501,   308,
     411,   412,    17,    18,   415,    36,    11,   615,    52,   122,
      96,   124,    17,    18,   378,    41,   129,   378,   659,    63,
      25,   466,   304,   664,   117,   118,   119,   469,    96,   630,
     464,   632,   378,   478,   406,   477,   464,   130,    92,    41,
     408,   464,    57,   407,   416,   606,   418,   356,    18,    19,
      11,   118,   119,   487,    80,   337,     7,   339,   436,   487,
      11,   407,   379,   130,   487,   110,   123,   384,   122,   205,
     124,   388,     3,   130,   356,   102,   123,    38,    80,   125,
     127,   584,   129,   455,    50,   221,   458,   118,   119,   371,
     372,   514,   374,   126,   127,   122,   378,   124,   124,   130,
     464,   465,   129,   464,   465,    17,    18,    19,    20,   599,
     465,   489,   248,   249,   492,   424,   425,   399,   464,   465,
     498,   126,   404,   487,   406,     5,   487,   129,     8,   411,
     412,   123,   414,   415,    18,   127,   418,   597,    29,   573,
     574,   487,   424,   425,    28,   573,   574,   606,   118,   119,
     573,   574,   644,     9,   599,    11,   117,   118,   119,   597,
     130,   297,   123,    17,    18,   301,   658,   659,    52,   130,
      54,   123,   664,   118,   119,   127,    65,    11,    12,    63,
     462,   122,   464,    17,    18,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,   118,   119,   123,   123,
     122,   122,   127,   127,   340,   487,   126,   123,   130,   573,
     574,   127,   573,   574,   123,    11,   123,    40,   127,    18,
     592,    17,    18,    19,    20,   597,   604,   573,   574,    19,
      20,   513,   514,    56,    11,   544,    11,    12,    13,   126,
      17,    18,    17,    18,   123,   381,    11,   123,   127,   120,
     129,    74,    17,    18,   123,    17,    18,   539,   127,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
       3,   123,   123,   555,   646,   127,   127,   100,   123,   123,
     123,   123,   127,   127,   127,   127,    18,    19,    20,    17,
      18,   573,   574,    37,    38,   114,   115,   112,   113,   122,
      19,    20,    19,    20,   558,   559,     3,    56,   146,   147,
     592,   122,   122,    93,    93,   597,   598,    46,   122,    82,
     122,    79,    71,    62,   122,    74,   608,    93,   128,   124,
      12,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,   129,   129,   122,    22,   130,    33,   630,    26,
     632,   100,   122,    30,    31,    32,   638,    34,    35,    11,
     128,    79,   131,    79,   646,   129,    43,    44,    45,   129,
      47,   128,   123,   122,    51,   129,   129,   129,    55,    56,
      79,    58,    59,    60,    61,   132,   127,   124,   124,   123,
      67,   129,    69,    70,   129,    93,   127,    74,    75,    76,
      77,    78,   111,    33,    33,     9,   127,   111,    85,   122,
      87,    88,    89,    90,   125,   123,     3,   124,    95,   111,
      97,    98,    99,   100,   111,   128,   127,   104,   105,   106,
     107,   108,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,   123,   127,   122,     3,   102,   109,    25,
     124,   122,    48,   130,    30,    31,    32,   122,    34,   125,
     117,   133,   116,    39,    40,   134,   125,    43,    44,    45,
     117,    47,    48,   122,   122,    51,     7,    94,    12,    55,
      56,    57,    58,    59,    60,    61,   125,   125,   125,   125,
      66,    33,   127,    69,    70,   127,    72,   122,    74,    75,
      76,    77,    78,   129,   125,    81,   133,   125,   128,    85,
     123,    87,    88,   127,   129,    91,    92,     3,   115,    95,
      18,    97,    98,    99,   100,    31,    85,    64,   104,   105,
     106,   107,   108,   109,    98,    60,   113,   464,   461,   206,
     203,   117,   597,   529,   418,   394,   122,   340,   124,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
     249,   658,   193,   147,   397,   249,    25,   407,   249,   446,
     475,    30,    31,    32,   365,    34,   449,   476,   453,   630,
     632,    40,   612,   608,    43,    44,    45,   399,    47,   414,
     411,   339,    51,    -1,   513,    -1,    55,    56,    57,    58,
      59,    60,    61,    -1,    -1,    -1,    -1,    66,    -1,    -1,
      69,    70,    -1,    72,    -1,    74,    75,    76,    77,    78,
      -1,    -1,    81,    -1,    -1,    -1,    85,    -1,    87,    88,
      -1,    -1,    91,    92,    -1,    -1,    95,    -1,    97,    98,
      99,   100,    -1,    -1,    -1,   104,   105,   106,   107,   108,
     109,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   117,    -1,
      -1,    -1,    -1,   122,    -1,   124,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    -1,    -1,
      -1,    -1,    -1,    25,    -1,    -1,    -1,    -1,    30,    31,
      32,    -1,    34,    -1,    -1,    -1,    -1,    -1,    40,    -1,
      -1,    43,    44,    45,    -1,    47,    -1,    -1,    -1,    51,
      -1,    -1,    -1,    55,    56,    57,    58,    59,    60,    61,
      -1,    -1,    -1,    -1,    66,    -1,    -1,    69,    70,    -1,
      72,    -1,    74,    75,    76,    77,    78,    -1,    -1,    81,
      -1,    -1,    -1,    85,    -1,    87,    88,    -1,    -1,    91,
      92,    -1,    -1,    95,    -1,    97,    98,    99,   100,    -1,
      -1,    -1,   104,   105,   106,   107,   108,   109,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    -1,
     122,    -1,   124,    -1,    -1,    25,    -1,    -1,    -1,    -1,
      30,    31,    32,    -1,    34,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    43,    44,    45,    -1,    47,    -1,    -1,
      -1,    51,    -1,    -1,    -1,    55,    56,    57,    58,    59,
      60,    61,    -1,    -1,    -1,    -1,    66,    -1,    -1,    69,
      70,    -1,    72,    -1,    74,    75,    76,    77,    78,    -1,
      -1,    81,    -1,    -1,    -1,    85,    -1,    87,    88,    -1,
      -1,    91,    92,    -1,    -1,    95,    -1,    97,    98,    99,
     100,    -1,    -1,    -1,   104,   105,   106,   107,   108,   109,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,   122,    -1,   124,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    30,    31,    32,    -1,    34,    -1,    -1,    -1,
      -1,    -1,    40,    -1,    -1,    43,    44,    45,    -1,    47,
      -1,    -1,    -1,    51,    -1,    -1,    -1,    55,    56,    57,
      58,    59,    60,    61,    -1,    -1,    -1,    -1,    66,    -1,
      -1,    69,    70,    -1,    72,    -1,    74,    75,    76,    77,
      78,    -1,    -1,    81,    -1,    -1,    -1,    85,    -1,    87,
      88,    -1,    -1,    91,    92,    -1,    -1,    95,    -1,    97,
      98,    99,   100,    -1,    -1,    -1,   104,   105,   106,   107,
     108,   109,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,   122,    -1,   124,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    30,    31,    32,    -1,    34,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    43,    44,    45,
      -1,    47,    -1,    -1,    -1,    51,    -1,    -1,    -1,    55,
      56,    57,    58,    59,    60,    61,    -1,    -1,    -1,    -1,
      66,    -1,    -1,    69,    70,    -1,    72,    -1,    74,    75,
      76,    77,    78,    -1,    -1,    81,    -1,    -1,    -1,    85,
      -1,    87,    88,    -1,    -1,    91,    92,    -1,    -1,    95,
      -1,    97,    98,    99,   100,    -1,    -1,    -1,   104,   105,
     106,   107,   108,   109,    -1,    -1,    17,    18,    -1,    -1,
      -1,    22,    -1,    -1,    -1,    26,   122,    -1,   124,    30,
      31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    43,    44,    45,    -1,    47,    -1,    -1,    -1,
      51,    -1,    -1,    -1,    55,    -1,    -1,    58,    59,    60,
      61,    -1,    -1,    -1,    -1,    -1,    67,    -1,    69,    70,
      -1,    -1,    -1,    74,    75,    76,    77,    78,    -1,    -1,
      -1,    -1,    -1,    -1,    85,    -1,    87,    88,    89,    90,
      -1,    -1,    -1,    -1,    95,    -1,    97,    98,    99,    -1,
      -1,    -1,    -1,   104,   105,   106,   107,   108,    17,    18,
      -1,    -1,    -1,    22,    -1,    -1,    -1,    26,    -1,    -1,
      -1,    30,    31,    32,    -1,    34,    35,    -1,    -1,   130,
      -1,    -1,    -1,    -1,    43,    44,    45,    -1,    47,    -1,
      -1,    -1,    51,    -1,    -1,    -1,    55,    -1,    -1,    58,
      59,    60,    61,    -1,    -1,    -1,    -1,    -1,    67,    -1,
      69,    70,    -1,    -1,    11,    74,    75,    76,    77,    78,
      17,    18,    -1,    -1,    -1,    -1,    85,    -1,    87,    88,
      89,    90,    -1,    -1,    31,    -1,    95,    -1,    97,    98,
      99,    -1,    -1,    -1,    -1,   104,   105,   106,   107,   108,
      -1,    -1,    49,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    59,    60,    61,    -1,    -1,    -1,    -1,    -1,
      -1,   130,    -1,    70,    -1,    -1,    -1,    -1,    75,    -1,
      77,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    85,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,    -1,
      97,    -1,    -1,    17,    18,    -1,    -1,   104,    22,   106,
     107,   108,    26,    -1,    -1,    -1,    30,    31,    32,    -1,
      34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    43,
      44,    45,    -1,    47,    -1,    -1,    -1,    51,    -1,    -1,
      -1,    55,    -1,    -1,    58,    59,    60,    61,    -1,    -1,
      -1,    -1,    -1,    67,    -1,    69,    70,    -1,    -1,    -1,
      74,    75,    76,    77,    78,    -1,    -1,    -1,    -1,    -1,
      -1,    85,    -1,    87,    88,    89,    90,    -1,    -1,    -1,
      -1,    95,    -1,    97,    98,    99,    -1,    -1,    -1,    -1,
     104,   105,   106,   107,   108
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   110,   136,   137,   138,   292,   137,     0,
     138,   139,   122,   140,   141,    11,    12,   123,   142,   143,
     294,    42,   123,   143,   124,    18,    28,    52,    54,    63,
     144,   145,   146,    12,    68,    96,    96,    64,    96,     3,
     146,   125,    29,    53,   147,   148,   159,   160,    25,   126,
     161,   162,   292,   294,    50,    65,   151,   152,   126,   126,
     127,   122,    57,   153,   154,   156,   157,   158,   292,   294,
      31,    49,    59,    60,    61,    70,    75,    77,    85,    95,
      97,   104,   106,   107,   108,   149,   150,   164,   166,   206,
     219,   292,   294,   162,   123,   126,   156,    57,   127,   122,
      18,   150,     3,   118,   119,   122,   130,   191,   192,   285,
     287,   288,   289,   122,   191,   292,   158,   123,   120,    36,
     179,   191,   285,   285,    17,    18,    22,    26,    30,    32,
      34,    35,    43,    44,    45,    47,    51,    55,    58,    67,
      69,    74,    76,    78,    87,    88,    89,    90,    98,    99,
     105,   165,   167,   168,   194,   198,   199,   200,   215,   216,
     217,   218,   219,   288,   292,    27,    86,   103,   290,     3,
      17,    18,   194,   118,   119,   286,    52,    63,   291,   167,
       3,   141,   155,   122,   129,   129,   122,    46,    93,    93,
     122,    82,   122,    79,   122,    62,    93,    92,   122,   124,
     224,   225,   244,   122,   224,   123,   127,   128,   223,   225,
     226,    15,    16,   122,   194,    12,   122,   163,   286,   286,
     288,   123,     8,     9,    10,    12,    13,    14,    15,    16,
      17,    18,    40,    56,    74,   100,   122,   207,   208,   210,
     211,   212,   250,   283,   284,   294,   295,   296,    19,    20,
     181,   182,    18,   292,    18,    19,    20,   201,   202,   203,
     292,   123,   274,   275,   294,    33,   122,   117,   176,   178,
     190,   195,   285,   294,   117,   280,   281,   282,   283,   294,
     200,   276,   277,   294,   225,    38,   172,   173,   175,   190,
     195,   294,    17,    18,    25,    30,    39,    40,    48,    51,
      57,    66,    69,    72,    81,    91,   109,   117,   122,   124,
     165,   193,   208,   216,   227,   228,   229,   230,   231,   232,
     233,   234,   235,   243,   244,   245,   246,   247,   249,   251,
     252,   261,   262,   264,   266,   267,   268,    79,   172,    79,
       3,   191,   168,   292,   294,   225,    74,   122,   169,   170,
     194,   210,   211,   287,   288,   294,   128,   131,    25,    40,
     117,   124,   235,   236,   237,   238,   239,   240,   241,   242,
     191,   129,   129,   207,   209,   128,    15,    16,   122,    18,
      19,    41,    80,   183,   184,   191,   204,   205,    18,   183,
     191,   204,   205,   123,   127,   129,   129,   129,   123,   127,
     294,   278,   279,   294,   132,   123,   127,   196,   197,   195,
     123,   127,   124,   123,   127,   124,    79,   123,   127,    41,
      80,   272,   273,   195,   129,   129,   111,    93,    33,   191,
      33,   225,   191,     9,   294,     9,    37,    38,   292,   230,
     223,   223,   125,   127,   114,   115,   220,   112,   113,   221,
     111,   116,   133,   265,   122,   293,   294,   123,   293,   179,
     191,     3,   171,   123,   127,   286,   128,   292,   294,   111,
     207,   127,   237,   123,   127,   220,   221,   111,     3,   294,
     294,     7,   213,   214,   294,   207,   169,   122,   129,   226,
     191,   272,   226,   272,   129,   272,   272,   102,   226,   102,
     180,   180,   272,   272,   109,   185,   186,   182,   201,   201,
     202,   275,   123,   127,   124,   211,   283,   294,     4,   178,
     198,   223,   282,   211,   283,   277,   211,   283,   195,     4,
     175,   207,   272,   234,   122,    48,   207,   225,   253,   122,
     254,   255,   256,   123,   129,   125,   117,   232,   233,   234,
     133,   116,    71,   248,   249,   134,   269,   270,   285,   285,
     163,   213,   170,   194,   207,   241,   237,   125,   117,   239,
     240,   241,   207,   122,   122,     7,   123,   169,    18,   201,
     272,    19,    20,   272,   180,   272,   272,    94,   279,    12,
     211,    12,   174,   125,   125,   125,   125,   174,   263,    33,
     117,   257,   258,   295,   296,   292,   127,   133,   129,   271,
     294,   123,   127,   197,   197,   127,   169,   169,   123,   129,
     272,   122,   125,   125,   128,   177,   178,   173,   213,   207,
     127,   123,   127,   222,   225,   123,   230,   271,   129,   270,
     237,   123,   123,   201,   187,     5,   127,     5,   257,   258,
      23,    80,    84,   259,   260,   294,     6,    21,   130,   188,
     189,   203,   178,   123,   188,   123,   189,   131
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   135,   136,   136,   137,   137,   139,   138,   140,   140,
     141,   141,   142,   142,   143,   143,   143,   144,   144,   145,
     145,   146,   146,   146,   146,   146,   147,   147,   148,   149,
     149,   150,   150,   150,   150,   150,   150,   151,   151,   152,
     152,   153,   153,   154,   154,   155,   155,   156,   157,   157,
     158,   158,   158,   159,   159,   160,   160,   160,   161,   161,
     162,   162,   162,   163,   164,   164,   165,   165,   165,   165,
     166,   166,   166,   166,   167,   167,   168,   168,   168,   168,
     168,   169,   169,   170,   170,   170,   170,   170,   170,   171,
     170,   172,   172,   173,   173,   173,   174,   174,   175,   175,
     175,   175,   176,   176,   176,   177,   177,   178,   178,   178,
     179,   180,   180,   181,   181,   182,   182,   182,   182,   182,
     182,   182,   182,   182,   182,   182,   182,   182,   182,   183,
     183,   184,   184,   184,   185,   185,   187,   186,   188,   188,
     189,   189,   189,   189,   190,   190,   190,   191,   192,   193,
     194,   195,   196,   197,   198,   198,   199,   199,   199,   199,
     199,   199,   199,   199,   199,   200,   200,   200,   200,   200,
     200,   200,   201,   201,   202,   203,   203,   204,   204,   204,
     205,   205,   206,   206,   207,   207,   208,   208,   208,   209,
     208,   210,   210,   210,   210,   210,   210,   210,   211,   211,
     211,   211,   211,   211,   211,   211,   212,   212,   212,   213,
     213,   214,   214,   215,   215,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   216,   217,   217,   217,   218,   218,   218,   218,   218,
     218,   219,   219,   219,   219,   219,   219,   219,   219,   219,
     219,   219,   219,   219,   219,   220,   220,   221,   221,   222,
     222,   223,   223,   224,   224,   224,   225,   226,   226,   227,
     227,   228,   229,   229,   229,   229,   230,   230,   231,   231,
     232,   232,   233,   233,   234,   234,   235,   235,   235,   235,
     235,   235,   235,   235,   236,   236,   236,   236,   236,   237,
     237,   238,   238,   239,   239,   240,   240,   241,   241,   242,
     242,   243,   244,   245,   245,   246,   247,   247,   248,   248,
     249,   250,   250,   251,   251,   251,   252,   252,   253,   254,
     254,   255,   256,   257,   257,   258,   259,   259,   260,   260,
     260,   261,   261,   261,   263,   262,   264,   264,   264,   265,
     265,   265,   265,   266,   266,   267,   267,   268,   269,   269,
     270,   270,   271,   271,   272,   272,   273,   273,   274,   274,
     275,   276,   276,   277,   277,   278,   278,   279,   279,   280,
     281,   281,   282,   282,   282,   282,   282,   283,   283,   284,
     285,   285,   285,   285,   285,   286,   286,   286,   287,   288,
     289,   290,   290,   290,   290,   291,   291,   291,   292,   292,
     293,   293,   294,   295,   296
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
       1,     1,     1,     3,     1,     3,     3,     1,     2,     2,
       2,     3,     0,     2,     1,     1,     1,     4,     4,     4,
       6,     6,     1,     4,     3,     1,     1,     3,     3,     3,
       5,     5,     1,     3,     1,     1,     1,     1,     3,     3,
       1,     3,     4,     7,     1,     2,     1,     1,     3,     0,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     4,
       2,     2,     3,     3,     6,     6,     1,     1,     1,     1,
       2,     1,     1,     1,     1,     1,     1,     2,     2,     1,
       1,     2,     2,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     2,     1,     4,     4,     5,     4,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     0,
       1,     0,     1,     0,     1,     1,     3,     1,     2,     1,
       1,     1,     1,     1,     3,     5,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     1,     1,     3,     5,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       2,     2,     2,     2,     2,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     1,     2,     3,     3,     1,     1,
       1,     3,     5,     1,     3,     3,     0,     1,     1,     1,
       1,     1,     1,     1,     0,     5,     2,     3,     5,     1,
       2,     2,     3,     1,     1,     3,     5,     4,     1,     3,
       2,     3,     1,     3,     0,     1,     1,     2,     1,     3,
       1,     1,     3,     4,     4,     1,     3,     4,     4,     1,
       1,     3,     1,     4,     4,     1,     1,     1,     1,     1,
       0,     2,     1,     2,     2,     0,     2,     2,     3,     2,
       4,     0,     1,     1,     1,     0,     1,     1,     1,     1,
       0,     1,     1,     1,     1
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
#line 332 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2017 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 335 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2023 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 333 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2029 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 333 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2035 "asn1p_y.c"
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
#line 494 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2307 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 497 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2315 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 503 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2325 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 508 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2334 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 525 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2340 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 530 "asn1p_y.y"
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
#line 2363 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 555 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2369 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 556 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2375 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 560 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2383 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 563 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2391 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 569 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2402 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 575 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2413 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 584 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2422 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 588 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2431 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 592 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2440 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 602 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2446 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 603 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2454 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 612 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2462 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 615 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2470 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 624 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2478 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 627 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2486 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 630 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2494 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 633 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2502 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 637 "asn1p_y.y"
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
#line 2524 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 660 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2530 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 661 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2538 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 670 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2553 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 683 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2561 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 686 "asn1p_y.y"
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
#line 2576 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 703 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2588 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 710 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2600 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 724 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2612 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 731 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2623 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 737 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2636 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 749 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2646 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 762 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2652 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 766 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2664 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 776 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2672 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 782 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2678 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 786 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2688 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 791 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2697 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 798 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2703 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 799 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2716 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 810 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2729 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 821 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2739 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 826 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2748 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 833 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2759 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 839 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2770 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 845 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2781 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 855 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2787 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 856 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2801 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 868 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2809 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 871 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2817 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 874 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2827 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 882 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2837 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 887 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2846 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 894 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2857 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 900 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2868 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 906 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2879 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 915 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2885 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 918 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 2898 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 926 "asn1p_y.y"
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
#line 2920 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 956 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2932 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 966 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2945 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 974 "asn1p_y.y"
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
#line 2976 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1000 "asn1p_y.y"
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
#line 3002 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1033 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3014 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1040 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3026 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1057 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3037 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1064 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3048 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1073 "asn1p_y.y"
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
#line 3064 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1084 "asn1p_y.y"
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
#line 3079 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1097 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3089 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1102 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3099 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1107 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3109 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1112 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3120 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1118 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3131 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1127 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3141 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1132 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3150 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1140 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3161 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: TagBeforeTag  */
#line 1146 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3169 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: SimpleValue  */
#line 1149 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3182 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: DefinedValue  */
#line 1157 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3195 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: Identifier ':' Value  */
#line 1165 "asn1p_y.y"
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
#line 3214 "asn1p_y.c"
    break;

  case 89: /* $@2: %empty  */
#line 1179 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3220 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: '{' $@2 Opaque  */
#line 1179 "asn1p_y.y"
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
#line 3237 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: %empty  */
#line 1208 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3243 "asn1p_y.c"
    break;

  case 92: /* optComponentTypeLists: ComponentTypeLists  */
#line 1209 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3249 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentType  */
#line 1212 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3259 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1217 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3271 "asn1p_y.c"
    break;

  case 95: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1224 "asn1p_y.y"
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
#line 3286 "asn1p_y.c"
    break;

  case 96: /* optVersionNumber: %empty  */
#line 1238 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3292 "asn1p_y.c"
    break;

  case 97: /* optVersionNumber: "number" ':'  */
#line 1239 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3298 "asn1p_y.c"
    break;

  case 98: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1243 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3311 "asn1p_y.c"
    break;

  case 99: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1251 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3322 "asn1p_y.c"
    break;

  case 100: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1257 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3335 "asn1p_y.c"
    break;

  case 101: /* ComponentType: ExtensionAndException  */
#line 1265 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3343 "asn1p_y.c"
    break;

  case 102: /* AlternativeTypeLists: AlternativeType  */
#line 1271 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3353 "asn1p_y.c"
    break;

  case 103: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1276 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3365 "asn1p_y.c"
    break;

  case 104: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1287 "asn1p_y.y"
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
#line 3387 "asn1p_y.c"
    break;

  case 105: /* AlternativeGroupTypes: AlternativeType  */
#line 1307 "asn1p_y.y"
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
#line 3403 "asn1p_y.c"
    break;

  case 106: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1318 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3417 "asn1p_y.c"
    break;

  case 107: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1330 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3428 "asn1p_y.c"
    break;

  case 108: /* AlternativeType: ExtensionAndException  */
#line 1336 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3436 "asn1p_y.c"
    break;

  case 109: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1339 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3445 "asn1p_y.c"
    break;

  case 110: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1346 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3457 "asn1p_y.c"
    break;

  case 111: /* optUNIQUE: %empty  */
#line 1356 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3463 "asn1p_y.c"
    break;

  case 112: /* optUNIQUE: TOK_UNIQUE  */
#line 1357 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3469 "asn1p_y.c"
    break;

  case 113: /* FieldSpec: ClassField  */
#line 1361 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3481 "asn1p_y.c"
    break;

  case 114: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1368 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3490 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference  */
#line 1378 "asn1p_y.y"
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
#line 3505 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1388 "asn1p_y.y"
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
#line 3520 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1399 "asn1p_y.y"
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
#line 3536 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1412 "asn1p_y.y"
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
#line 3551 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1428 "asn1p_y.y"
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
#line 3577 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1454 "asn1p_y.y"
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
#line 3604 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1483 "asn1p_y.y"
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
#line 3620 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1496 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3634 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1507 "asn1p_y.y"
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
#line 3649 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1519 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3663 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1530 "asn1p_y.y"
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
#line 3678 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1542 "asn1p_y.y"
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
#line 3704 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1565 "asn1p_y.y"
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
#line 3719 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1577 "asn1p_y.y"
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
#line 3734 "asn1p_y.c"
    break;

  case 130: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1591 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3743 "asn1p_y.c"
    break;

  case 131: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1598 "asn1p_y.y"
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
#line 3768 "asn1p_y.c"
    break;

  case 132: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1618 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3781 "asn1p_y.c"
    break;

  case 133: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1626 "asn1p_y.y"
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
#line 3800 "asn1p_y.c"
    break;

  case 134: /* optWithSyntax: %empty  */
#line 1643 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3806 "asn1p_y.c"
    break;

  case 135: /* optWithSyntax: WithSyntax  */
#line 1644 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3814 "asn1p_y.c"
    break;

  case 136: /* $@3: %empty  */
#line 1651 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3820 "asn1p_y.c"
    break;

  case 137: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1653 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3828 "asn1p_y.c"
    break;

  case 138: /* WithSyntaxList: WithSyntaxToken  */
#line 1659 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3837 "asn1p_y.c"
    break;

  case 139: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1663 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3846 "asn1p_y.c"
    break;

  case 140: /* WithSyntaxToken: TOK_whitespace  */
#line 1670 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3855 "asn1p_y.c"
    break;

  case 141: /* WithSyntaxToken: TOK_Literal  */
#line 1674 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3869 "asn1p_y.c"
    break;

  case 142: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1683 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3878 "asn1p_y.c"
    break;

  case 143: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1687 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3886 "asn1p_y.c"
    break;

  case 144: /* ExtensionAndException: "..."  */
#line 1693 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3899 "asn1p_y.c"
    break;

  case 145: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1701 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3913 "asn1p_y.c"
    break;

  case 146: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1710 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3927 "asn1p_y.c"
    break;

  case 148: /* TaggedType: optTag UntaggedType  */
#line 1724 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3938 "asn1p_y.c"
    break;

  case 149: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1733 "asn1p_y.y"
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
#line 3962 "asn1p_y.c"
    break;

  case 150: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1755 "asn1p_y.y"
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
#line 3986 "asn1p_y.c"
    break;

  case 151: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1777 "asn1p_y.y"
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
#line 4013 "asn1p_y.c"
    break;

  case 152: /* NSTD_IndirectMarker: %empty  */
#line 1802 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4022 "asn1p_y.c"
    break;

  case 153: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1809 "asn1p_y.y"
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
#line 4043 "asn1p_y.c"
    break;

  case 157: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1833 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4054 "asn1p_y.c"
    break;

  case 158: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1839 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4065 "asn1p_y.c"
    break;

  case 159: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1845 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4076 "asn1p_y.c"
    break;

  case 160: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1851 "asn1p_y.y"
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
#line 4095 "asn1p_y.c"
    break;

  case 161: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1865 "asn1p_y.y"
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
#line 4114 "asn1p_y.c"
    break;

  case 162: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1879 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4125 "asn1p_y.c"
    break;

  case 163: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1885 "asn1p_y.y"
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
#line 4142 "asn1p_y.c"
    break;

  case 164: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1897 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4154 "asn1p_y.c"
    break;

  case 165: /* ComplexTypeReference: TOK_typereference  */
#line 1912 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4167 "asn1p_y.c"
    break;

  case 166: /* ComplexTypeReference: TOK_capitalreference  */
#line 1920 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4180 "asn1p_y.c"
    break;

  case 167: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1928 "asn1p_y.y"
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
#line 4196 "asn1p_y.c"
    break;

  case 168: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1939 "asn1p_y.y"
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
#line 4212 "asn1p_y.c"
    break;

  case 169: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1950 "asn1p_y.y"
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
#line 4236 "asn1p_y.c"
    break;

  case 170: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1975 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4245 "asn1p_y.c"
    break;

  case 171: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1979 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4254 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1986 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4267 "asn1p_y.c"
    break;

  case 173: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1994 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4279 "asn1p_y.c"
    break;

  case 175: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2007 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4288 "asn1p_y.c"
    break;

  case 176: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2012 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4297 "asn1p_y.c"
    break;

  case 177: /* FieldName: TOK_typefieldreference  */
#line 2021 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4307 "asn1p_y.c"
    break;

  case 178: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2026 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4317 "asn1p_y.c"
    break;

  case 179: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2031 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4327 "asn1p_y.c"
    break;

  case 180: /* DefinedObjectClass: TOK_capitalreference  */
#line 2039 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4337 "asn1p_y.c"
    break;

  case 181: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2045 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4348 "asn1p_y.c"
    break;

  case 182: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2060 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4361 "asn1p_y.c"
    break;

  case 183: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2069 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4375 "asn1p_y.c"
    break;

  case 185: /* Value: TOK_CONTAINING Value  */
#line 2082 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4386 "asn1p_y.c"
    break;

  case 188: /* NonContainingValue: Identifier ':' Value  */
#line 2093 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4399 "asn1p_y.c"
    break;

  case 189: /* $@4: %empty  */
#line 2101 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4405 "asn1p_y.c"
    break;

  case 190: /* NonContainingValue: '{' $@4 Opaque  */
#line 2101 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4416 "asn1p_y.c"
    break;

  case 191: /* SimpleValue: TOK_NULL  */
#line 2110 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4426 "asn1p_y.c"
    break;

  case 192: /* SimpleValue: TOK_FALSE  */
#line 2115 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4436 "asn1p_y.c"
    break;

  case 193: /* SimpleValue: TOK_TRUE  */
#line 2120 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4446 "asn1p_y.c"
    break;

  case 199: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2134 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4456 "asn1p_y.c"
    break;

  case 200: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2140 "asn1p_y.y"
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
#line 4479 "asn1p_y.c"
    break;

  case 201: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2158 "asn1p_y.y"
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
#line 4502 "asn1p_y.c"
    break;

  case 202: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2182 "asn1p_y.y"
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
#line 4521 "asn1p_y.c"
    break;

  case 203: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2196 "asn1p_y.y"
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
#line 4540 "asn1p_y.c"
    break;

  case 204: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2214 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4549 "asn1p_y.c"
    break;

  case 205: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2218 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4558 "asn1p_y.c"
    break;

  case 206: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2226 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4568 "asn1p_y.c"
    break;

  case 207: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2231 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4578 "asn1p_y.c"
    break;

  case 208: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2236 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4588 "asn1p_y.c"
    break;

  case 209: /* Opaque: OpaqueFirstToken  */
#line 2243 "asn1p_y.y"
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
#line 4604 "asn1p_y.c"
    break;

  case 210: /* Opaque: Opaque TOK_opaque  */
#line 2254 "asn1p_y.y"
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
#line 4621 "asn1p_y.c"
    break;

  case 212: /* OpaqueFirstToken: Identifier  */
#line 2269 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4630 "asn1p_y.c"
    break;

  case 213: /* BasicTypeId: TOK_NULL  */
#line 2275 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4636 "asn1p_y.c"
    break;

  case 215: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2281 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4642 "asn1p_y.c"
    break;

  case 216: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2282 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4648 "asn1p_y.c"
    break;

  case 217: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2283 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4654 "asn1p_y.c"
    break;

  case 218: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2284 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4660 "asn1p_y.c"
    break;

  case 219: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2285 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4666 "asn1p_y.c"
    break;

  case 220: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2286 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4672 "asn1p_y.c"
    break;

  case 221: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2287 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4678 "asn1p_y.c"
    break;

  case 222: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2288 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4684 "asn1p_y.c"
    break;

  case 223: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2289 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4690 "asn1p_y.c"
    break;

  case 224: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2290 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4696 "asn1p_y.c"
    break;

  case 225: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2291 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4702 "asn1p_y.c"
    break;

  case 226: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2292 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4708 "asn1p_y.c"
    break;

  case 227: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2293 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4714 "asn1p_y.c"
    break;

  case 228: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2294 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4720 "asn1p_y.c"
    break;

  case 229: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2295 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4726 "asn1p_y.c"
    break;

  case 232: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2304 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4732 "asn1p_y.c"
    break;

  case 233: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2305 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4738 "asn1p_y.c"
    break;

  case 234: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2306 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4744 "asn1p_y.c"
    break;

  case 235: /* BuiltinType: BasicTypeId  */
#line 2310 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4755 "asn1p_y.c"
    break;

  case 236: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2316 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4765 "asn1p_y.c"
    break;

  case 237: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2321 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4775 "asn1p_y.c"
    break;

  case 238: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2326 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4785 "asn1p_y.c"
    break;

  case 239: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2331 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4795 "asn1p_y.c"
    break;

  case 240: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2336 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4806 "asn1p_y.c"
    break;

  case 241: /* BasicString: TOK_BMPString  */
#line 2345 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4812 "asn1p_y.c"
    break;

  case 242: /* BasicString: TOK_GeneralString  */
#line 2346 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4821 "asn1p_y.c"
    break;

  case 243: /* BasicString: TOK_GraphicString  */
#line 2350 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4830 "asn1p_y.c"
    break;

  case 244: /* BasicString: TOK_IA5String  */
#line 2354 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4836 "asn1p_y.c"
    break;

  case 245: /* BasicString: TOK_ISO646String  */
#line 2355 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4842 "asn1p_y.c"
    break;

  case 246: /* BasicString: TOK_NumericString  */
#line 2356 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4848 "asn1p_y.c"
    break;

  case 247: /* BasicString: TOK_PrintableString  */
#line 2357 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4854 "asn1p_y.c"
    break;

  case 248: /* BasicString: TOK_T61String  */
#line 2358 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4863 "asn1p_y.c"
    break;

  case 249: /* BasicString: TOK_TeletexString  */
#line 2362 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4869 "asn1p_y.c"
    break;

  case 250: /* BasicString: TOK_UniversalString  */
#line 2363 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4875 "asn1p_y.c"
    break;

  case 251: /* BasicString: TOK_UTF8String  */
#line 2364 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4881 "asn1p_y.c"
    break;

  case 252: /* BasicString: TOK_VideotexString  */
#line 2365 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4890 "asn1p_y.c"
    break;

  case 253: /* BasicString: TOK_VisibleString  */
#line 2369 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4896 "asn1p_y.c"
    break;

  case 254: /* BasicString: TOK_ObjectDescriptor  */
#line 2370 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4902 "asn1p_y.c"
    break;

  case 259: /* optConstraint: %empty  */
#line 2382 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4908 "asn1p_y.c"
    break;

  case 261: /* optManyConstraints: %empty  */
#line 2387 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4914 "asn1p_y.c"
    break;

  case 263: /* optSizeOrConstraint: %empty  */
#line 2392 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4920 "asn1p_y.c"
    break;

  case 265: /* optSizeOrConstraint: SizeConstraint  */
#line 2394 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4928 "asn1p_y.c"
    break;

  case 266: /* Constraint: '(' ConstraintSpec ')'  */
#line 2400 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4936 "asn1p_y.c"
    break;

  case 268: /* ManyConstraints: ManyConstraints Constraint  */
#line 2407 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4948 "asn1p_y.c"
    break;

  case 272: /* ElementSetSpecs: "..."  */
#line 2421 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4957 "asn1p_y.c"
    break;

  case 274: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2426 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4968 "asn1p_y.c"
    break;

  case 275: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2432 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4981 "asn1p_y.c"
    break;

  case 277: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2444 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4989 "asn1p_y.c"
    break;

  case 279: /* Unions: Unions UnionMark Intersections  */
#line 2451 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4997 "asn1p_y.c"
    break;

  case 281: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2458 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5005 "asn1p_y.c"
    break;

  case 283: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2466 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5013 "asn1p_y.c"
    break;

  case 285: /* Elements: '(' ElementSetSpec ')'  */
#line 2473 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5026 "asn1p_y.c"
    break;

  case 286: /* SubtypeElements: SingleValue  */
#line 2484 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5037 "asn1p_y.c"
    break;

  case 287: /* SubtypeElements: ContainedSubtype  */
#line 2490 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5048 "asn1p_y.c"
    break;

  case 293: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2503 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5060 "asn1p_y.c"
    break;

  case 294: /* VSElementSetSpecs: "..."  */
#line 2513 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5069 "asn1p_y.c"
    break;

  case 296: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2518 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5080 "asn1p_y.c"
    break;

  case 297: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2524 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5093 "asn1p_y.c"
    break;

  case 298: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2533 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5104 "asn1p_y.c"
    break;

  case 300: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2543 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5112 "asn1p_y.c"
    break;

  case 302: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2550 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5120 "asn1p_y.c"
    break;

  case 304: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2557 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5128 "asn1p_y.c"
    break;

  case 306: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2564 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5136 "asn1p_y.c"
    break;

  case 308: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2571 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5149 "asn1p_y.c"
    break;

  case 310: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2583 "asn1p_y.y"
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
#line 5164 "asn1p_y.c"
    break;

  case 311: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2597 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5172 "asn1p_y.c"
    break;

  case 312: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2602 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5180 "asn1p_y.c"
    break;

  case 313: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2607 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5190 "asn1p_y.c"
    break;

  case 314: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2612 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5204 "asn1p_y.c"
    break;

  case 315: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2624 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5216 "asn1p_y.c"
    break;

  case 317: /* LowerEndValue: TOK_MIN  */
#line 2634 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5225 "asn1p_y.c"
    break;

  case 319: /* UpperEndValue: TOK_MAX  */
#line 2641 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5234 "asn1p_y.c"
    break;

  case 321: /* BitStringValue: TOK_bstring  */
#line 2649 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5244 "asn1p_y.c"
    break;

  case 322: /* BitStringValue: TOK_hstring  */
#line 2654 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5254 "asn1p_y.c"
    break;

  case 323: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2662 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5264 "asn1p_y.c"
    break;

  case 324: /* ContainedSubtype: DefinedUntaggedType  */
#line 2668 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5274 "asn1p_y.c"
    break;

  case 325: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2674 "asn1p_y.y"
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
#line 5289 "asn1p_y.c"
    break;

  case 326: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2691 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5297 "asn1p_y.c"
    break;

  case 327: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2694 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5307 "asn1p_y.c"
    break;

  case 331: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2702 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5313 "asn1p_y.c"
    break;

  case 332: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2704 "asn1p_y.y"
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
#line 5330 "asn1p_y.c"
    break;

  case 333: /* TypeConstraints: NamedConstraint  */
#line 2717 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5340 "asn1p_y.c"
    break;

  case 334: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2722 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5349 "asn1p_y.c"
    break;

  case 335: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2728 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5362 "asn1p_y.c"
    break;

  case 336: /* optPresenceConstraint: %empty  */
#line 2742 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5368 "asn1p_y.c"
    break;

  case 337: /* optPresenceConstraint: PresenceConstraint  */
#line 2743 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5374 "asn1p_y.c"
    break;

  case 338: /* PresenceConstraint: TOK_PRESENT  */
#line 2747 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5382 "asn1p_y.c"
    break;

  case 339: /* PresenceConstraint: TOK_ABSENT  */
#line 2750 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5390 "asn1p_y.c"
    break;

  case 340: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2753 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5398 "asn1p_y.c"
    break;

  case 344: /* $@5: %empty  */
#line 2768 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5404 "asn1p_y.c"
    break;

  case 345: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2768 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5417 "asn1p_y.c"
    break;

  case 346: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2779 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5430 "asn1p_y.c"
    break;

  case 347: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2787 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5441 "asn1p_y.c"
    break;

  case 348: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2793 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5455 "asn1p_y.c"
    break;

  case 349: /* ConstraintRangeSpec: ".."  */
#line 2805 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5461 "asn1p_y.c"
    break;

  case 350: /* ConstraintRangeSpec: ".." '<'  */
#line 2806 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5467 "asn1p_y.c"
    break;

  case 351: /* ConstraintRangeSpec: '<' ".."  */
#line 2807 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5473 "asn1p_y.c"
    break;

  case 352: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2808 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5479 "asn1p_y.c"
    break;

  case 353: /* TableConstraint: SimpleTableConstraint  */
#line 2811 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5487 "asn1p_y.c"
    break;

  case 354: /* TableConstraint: ComponentRelationConstraint  */
#line 2814 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5495 "asn1p_y.c"
    break;

  case 355: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2823 "asn1p_y.y"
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
#line 5513 "asn1p_y.c"
    break;

  case 356: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2837 "asn1p_y.y"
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
#line 5534 "asn1p_y.c"
    break;

  case 357: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2856 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5542 "asn1p_y.c"
    break;

  case 358: /* AtNotationList: AtNotationElement  */
#line 2862 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5553 "asn1p_y.c"
    break;

  case 359: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2868 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5566 "asn1p_y.c"
    break;

  case 360: /* AtNotationElement: '@' ComponentIdList  */
#line 2882 "asn1p_y.y"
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
#line 5582 "asn1p_y.c"
    break;

  case 361: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2893 "asn1p_y.y"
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
#line 5599 "asn1p_y.c"
    break;

  case 362: /* ComponentIdList: Identifier  */
#line 2909 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5607 "asn1p_y.c"
    break;

  case 363: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2912 "asn1p_y.y"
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
#line 5623 "asn1p_y.c"
    break;

  case 364: /* optMarker: %empty  */
#line 2932 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5632 "asn1p_y.c"
    break;

  case 365: /* optMarker: Marker  */
#line 2936 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5638 "asn1p_y.c"
    break;

  case 366: /* Marker: TOK_OPTIONAL  */
#line 2940 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5647 "asn1p_y.c"
    break;

  case 367: /* Marker: TOK_DEFAULT Value  */
#line 2944 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5656 "asn1p_y.c"
    break;

  case 368: /* IdentifierList: IdentifierElement  */
#line 2951 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5666 "asn1p_y.c"
    break;

  case 369: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2956 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5675 "asn1p_y.c"
    break;

  case 370: /* IdentifierElement: Identifier  */
#line 2962 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5687 "asn1p_y.c"
    break;

  case 371: /* NamedNumberList: NamedNumber  */
#line 2971 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5697 "asn1p_y.c"
    break;

  case 372: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2976 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5706 "asn1p_y.c"
    break;

  case 373: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2983 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5719 "asn1p_y.c"
    break;

  case 374: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2991 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5732 "asn1p_y.c"
    break;

  case 375: /* NamedBitList: NamedBit  */
#line 3001 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5742 "asn1p_y.c"
    break;

  case 376: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3006 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5751 "asn1p_y.c"
    break;

  case 377: /* NamedBit: Identifier '(' "number" ')'  */
#line 3013 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5764 "asn1p_y.c"
    break;

  case 378: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3021 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5777 "asn1p_y.c"
    break;

  case 379: /* Enumerations: UniverationList  */
#line 3031 "asn1p_y.y"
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
#line 5795 "asn1p_y.c"
    break;

  case 380: /* UniverationList: UniverationElement  */
#line 3046 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5805 "asn1p_y.c"
    break;

  case 381: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3051 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5814 "asn1p_y.c"
    break;

  case 382: /* UniverationElement: Identifier  */
#line 3058 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5826 "asn1p_y.c"
    break;

  case 383: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3065 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5839 "asn1p_y.c"
    break;

  case 384: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3073 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5852 "asn1p_y.c"
    break;

  case 385: /* UniverationElement: SignedNumber  */
#line 3081 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5864 "asn1p_y.c"
    break;

  case 386: /* UniverationElement: "..."  */
#line 3088 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5877 "asn1p_y.c"
    break;

  case 387: /* SignedNumber: "number"  */
#line 3099 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5886 "asn1p_y.c"
    break;

  case 388: /* SignedNumber: "negative number"  */
#line 3103 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5895 "asn1p_y.c"
    break;

  case 389: /* RealValue: TOK_realnumber  */
#line 3110 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5904 "asn1p_y.c"
    break;

  case 390: /* optTag: %empty  */
#line 3141 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5910 "asn1p_y.c"
    break;

  case 391: /* optTag: Tag optJerInstructions  */
#line 3142 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5919 "asn1p_y.c"
    break;

  case 392: /* optTag: TagBeforeTag  */
#line 3146 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 5928 "asn1p_y.c"
    break;

  case 393: /* optTag: TOK_jer_base64 optTag  */
#line 3150 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5938 "asn1p_y.c"
    break;

  case 394: /* optTag: TOK_jer_instruction optTag  */
#line 3155 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5948 "asn1p_y.c"
    break;

  case 395: /* optJerInstructions: %empty  */
#line 3163 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5954 "asn1p_y.c"
    break;

  case 396: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3164 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5964 "asn1p_y.c"
    break;

  case 397: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3169 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5974 "asn1p_y.c"
    break;

  case 398: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3181 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 5988 "asn1p_y.c"
    break;

  case 399: /* Tag: TagTypeValue TagPlicit  */
#line 3193 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5997 "asn1p_y.c"
    break;

  case 400: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3200 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6006 "asn1p_y.c"
    break;

  case 401: /* TagClass: %empty  */
#line 3206 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6012 "asn1p_y.c"
    break;

  case 402: /* TagClass: TOK_UNIVERSAL  */
#line 3207 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6018 "asn1p_y.c"
    break;

  case 403: /* TagClass: TOK_APPLICATION  */
#line 3208 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6024 "asn1p_y.c"
    break;

  case 404: /* TagClass: TOK_PRIVATE  */
#line 3209 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6030 "asn1p_y.c"
    break;

  case 405: /* TagPlicit: %empty  */
#line 3213 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6036 "asn1p_y.c"
    break;

  case 406: /* TagPlicit: TOK_IMPLICIT  */
#line 3214 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6042 "asn1p_y.c"
    break;

  case 407: /* TagPlicit: TOK_EXPLICIT  */
#line 3215 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6048 "asn1p_y.c"
    break;

  case 408: /* TypeRefName: TOK_typereference  */
#line 3219 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6057 "asn1p_y.c"
    break;

  case 409: /* TypeRefName: TOK_capitalreference  */
#line 3223 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6066 "asn1p_y.c"
    break;

  case 410: /* optIdentifier: %empty  */
#line 3231 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6072 "asn1p_y.c"
    break;

  case 411: /* optIdentifier: Identifier  */
#line 3232 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6080 "asn1p_y.c"
    break;

  case 412: /* Identifier: "identifier"  */
#line 3238 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6089 "asn1p_y.c"
    break;

  case 413: /* IdentifierAsReference: Identifier  */
#line 3245 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6099 "asn1p_y.c"
    break;

  case 414: /* IdentifierAsValue: IdentifierAsReference  */
#line 3252 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6107 "asn1p_y.c"
    break;


#line 6111 "asn1p_y.c"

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

#line 3256 "asn1p_y.y"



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
	fprintf(stderr,
		"ASN.1 grammar parse error "
		"near %s:%d (token \"%s\"): %s\n",
		ASN_FILENAME, yylineno, asn1p_text, msg);
	return -1;
}


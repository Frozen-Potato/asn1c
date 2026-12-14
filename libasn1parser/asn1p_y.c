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
#include <stdio.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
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
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);

static asn1p_module_t *currentModule;
#define	NEW_EXPR()	(asn1p_expr_new(yylineno, currentModule))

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


#line 210 "asn1p_y.c"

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
  YYSYMBOL_TOK_DEFINED = 43,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 44,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 45,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 46,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 47,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 48,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 49,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 50,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 51,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 52,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 53,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 54,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 55,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 56,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 57,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 58,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 59,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 60,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 61,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 62,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 63,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 64,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 65,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 66,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 67,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 68,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 69,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 70,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 71,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 72,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 73,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 74,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 75,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 76,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 77,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 78,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 79,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 80,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 81,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 82,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 83,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 84,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 85,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 86,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 87,                   /* TOK_SET  */
  YYSYMBOL_TOK_SIZE = 88,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 89,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 90,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 91,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 92,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 93,         /* TOK_TeletexString  */
  YYSYMBOL_TOK_TRUE = 94,                  /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 95,       /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 96,                /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 97,             /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 98,       /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 99,               /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 100,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 101,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 102,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 103,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 104,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 105,               /* TOK_EXCEPT  */
  YYSYMBOL_106_ = 106,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 107,         /* TOK_INTERSECTION  */
  YYSYMBOL_108_ = 108,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 109,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 110,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 111,            /* "..."  */
  YYSYMBOL_112_concrete_TypeDeclaration_ = 112, /* "concrete TypeDeclaration"  */
  YYSYMBOL_113_ = 113,                     /* '{'  */
  YYSYMBOL_114_ = 114,                     /* '}'  */
  YYSYMBOL_115_ = 115,                     /* '('  */
  YYSYMBOL_116_ = 116,                     /* ')'  */
  YYSYMBOL_117_ = 117,                     /* ';'  */
  YYSYMBOL_118_ = 118,                     /* ','  */
  YYSYMBOL_119_ = 119,                     /* ':'  */
  YYSYMBOL_120_ = 120,                     /* '['  */
  YYSYMBOL_121_ = 121,                     /* ']'  */
  YYSYMBOL_122_ = 122,                     /* '!'  */
  YYSYMBOL_123_ = 123,                     /* '.'  */
  YYSYMBOL_124_ = 124,                     /* '<'  */
  YYSYMBOL_125_ = 125,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 126,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 127,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 128,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 129,         /* ModuleDefinition  */
  YYSYMBOL_130_1 = 130,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 131,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 132,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 133,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 134,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 135, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 136,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 137,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 138,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 139,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 140,           /* AssignmentList  */
  YYSYMBOL_Assignment = 141,               /* Assignment  */
  YYSYMBOL_142_2 = 142,                    /* $@2  */
  YYSYMBOL_optImports = 143,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 144,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 145,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 146,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 147,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 148,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 149,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 150,           /* ImportsElement  */
  YYSYMBOL_optExports = 151,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 152,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 153,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 154,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 155,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 156,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 157,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 158,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 159,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 160,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 161,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 162,          /* ActualParameter  */
  YYSYMBOL_163_3 = 163,                    /* $@3  */
  YYSYMBOL_optComponentTypeLists = 164,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 165,       /* ComponentTypeLists  */
  YYSYMBOL_ComponentType = 166,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 167,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 168,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 169,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 170,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 171,                /* FieldSpec  */
  YYSYMBOL_ClassField = 172,               /* ClassField  */
  YYSYMBOL_optWithSyntax = 173,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 174,               /* WithSyntax  */
  YYSYMBOL_175_4 = 175,                    /* $@4  */
  YYSYMBOL_WithSyntaxList = 176,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 177,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 178,    /* ExtensionAndException  */
  YYSYMBOL_Type = 179,                     /* Type  */
  YYSYMBOL_TaggedType = 180,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 181,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 182,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 183,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 184,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 185, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 186,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 187,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 188,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 189, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 190, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 191,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 192,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 193,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 194,          /* ValueAssignment  */
  YYSYMBOL_Value = 195,                    /* Value  */
  YYSYMBOL_196_5 = 196,                    /* $@5  */
  YYSYMBOL_SimpleValue = 197,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 198,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 199, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 200,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 201,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 202,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 203, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 204,              /* BuiltinType  */
  YYSYMBOL_BasicString = 205,              /* BasicString  */
  YYSYMBOL_UnionMark = 206,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 207,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 208,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 209,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 210,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 211,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 212,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 213,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 214,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 215,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 216,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 217,                   /* Unions  */
  YYSYMBOL_Intersections = 218,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 219,     /* IntersectionElements  */
  YYSYMBOL_Elements = 220,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 221,          /* SubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 222,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 223,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 224,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 225,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 226,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 227,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 228,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 229,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 230,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 231,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 232,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 233,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 234,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 235,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 236,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 237,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 238,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 239,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 240,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 241,    /* UserDefinedConstraint  */
  YYSYMBOL_242_6 = 242,                    /* $@6  */
  YYSYMBOL_ContentsConstraint = 243,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 244,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 245,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 246,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 247, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 248,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 249,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 250,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 251,                /* optMarker  */
  YYSYMBOL_Marker = 252,                   /* Marker  */
  YYSYMBOL_IdentifierList = 253,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 254,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 255,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 256,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 257,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 258,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 259,             /* Enumerations  */
  YYSYMBOL_UniverationList = 260,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 261,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 262,             /* SignedNumber  */
  YYSYMBOL_RealValue = 263,                /* RealValue  */
  YYSYMBOL_optTag = 264,                   /* optTag  */
  YYSYMBOL_Tag = 265,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 266,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 267,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 268,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 269,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 270,            /* optIdentifier  */
  YYSYMBOL_Identifier = 271,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 272,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 273         /* IdentifierAsValue  */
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
#define YYLAST   1046

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  126
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  148
/* YYNRULES -- Number of rules.  */
#define YYNRULES  353
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  547

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   365


/* YYTRANSLATE(TOKEN-NUM) -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex, with out-of-bounds checking.  */
#define YYTRANSLATE(YYX)                                \
  (0 <= (YYX) && (YYX) <= YYMAXUTOK                     \
   ? YY_CAST (yysymbol_kind_t, yytranslate[YYX])        \
   : YYSYMBOL_YYUNDEF)

/* YYTRANSLATE[TOKEN-NUM] -- Symbol number corresponding to TOKEN-NUM
   as returned by yylex.  */
static const yytype_int8 yytranslate[] =
{
       0,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   122,     2,     2,     2,     2,     2,     2,
     115,   116,     2,     2,   118,     2,   123,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   119,   117,
     124,     2,     2,     2,   125,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   120,     2,   121,   106,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   113,   108,   114,     2,     2,     2,     2,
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
     105,   107,   109,   110,   111,   112
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   440,   440,   443,   449,   454,   471,   471,   500,   501,
     505,   508,   514,   520,   529,   533,   537,   547,   548,   557,
     560,   569,   572,   575,   578,   582,   603,   604,   613,   626,
     629,   646,   653,   667,   675,   674,   688,   701,   702,   705,
     715,   721,   722,   725,   730,   737,   738,   742,   753,   758,
     765,   771,   777,   787,   788,   800,   803,   806,   814,   819,
     826,   832,   838,   847,   850,   870,   880,   888,   914,   947,
     953,   969,   975,   983,   994,  1007,  1012,  1017,  1022,  1028,
    1037,  1042,  1049,  1050,  1058,  1066,  1080,  1080,  1108,  1109,
    1112,  1117,  1121,  1131,  1138,  1144,  1151,  1157,  1162,  1169,
    1174,  1177,  1184,  1194,  1195,  1199,  1206,  1216,  1225,  1235,
    1247,  1262,  1287,  1310,  1320,  1331,  1341,  1352,  1374,  1386,
    1387,  1394,  1393,  1402,  1406,  1413,  1417,  1420,  1424,  1430,
    1438,  1447,  1458,  1461,  1468,  1490,  1512,  1535,  1542,  1561,
    1562,  1565,  1566,  1572,  1578,  1584,  1594,  1604,  1610,  1622,
    1637,  1645,  1653,  1664,  1675,  1697,  1705,  1714,  1718,  1723,
    1732,  1737,  1742,  1750,  1773,  1783,  1784,  1785,  1793,  1793,
    1801,  1806,  1811,  1816,  1817,  1818,  1819,  1823,  1830,  1844,
    1862,  1866,  1871,  1879,  1888,  1903,  1904,  1910,  1911,  1912,
    1913,  1914,  1915,  1916,  1917,  1918,  1919,  1920,  1921,  1922,
    1929,  1930,  1931,  1935,  1941,  1946,  1951,  1956,  1961,  1970,
    1971,  1975,  1979,  1980,  1981,  1982,  1983,  1987,  1988,  1989,
    1990,  1994,  1995,  2002,  2002,  2003,  2003,  2007,  2008,  2012,
    2013,  2017,  2018,  2019,  2025,  2031,  2032,  2041,  2041,  2043,
    2046,  2050,  2051,  2057,  2068,  2069,  2075,  2076,  2082,  2083,
    2090,  2091,  2097,  2098,  2109,  2115,  2121,  2122,  2124,  2125,
    2126,  2131,  2136,  2141,  2146,  2158,  2167,  2168,  2174,  2175,
    2180,  2183,  2188,  2196,  2202,  2214,  2217,  2223,  2224,  2224,
    2225,  2227,  2240,  2245,  2251,  2265,  2266,  2270,  2273,  2276,
    2284,  2285,  2286,  2291,  2290,  2302,  2311,  2312,  2313,  2314,
    2317,  2320,  2329,  2345,  2351,  2357,  2371,  2382,  2398,  2401,
    2421,  2425,  2429,  2433,  2440,  2445,  2451,  2460,  2465,  2472,
    2480,  2490,  2495,  2502,  2510,  2520,  2535,  2540,  2547,  2554,
    2562,  2570,  2577,  2588,  2592,  2599,  2630,  2631,  2635,  2642,
    2648,  2649,  2650,  2651,  2655,  2656,  2657,  2661,  2665,  2673,
    2674,  2680,  2687,  2694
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
  "TOK_DEFINED", "TOK_EMBEDDED", "TOK_ENCODED", "TOK_ENCODING_CONTROL",
  "TOK_END", "TOK_ENUMERATED", "TOK_EXPLICIT", "TOK_EXPORTS",
  "TOK_EXTENSIBILITY", "TOK_EXTERNAL", "TOK_FALSE", "TOK_FROM",
  "TOK_GeneralizedTime", "TOK_GeneralString", "TOK_GraphicString",
  "TOK_IA5String", "TOK_IDENTIFIER", "TOK_IMPLICIT", "TOK_IMPLIED",
  "TOK_IMPORTS", "TOK_INCLUDES", "TOK_INSTANCE", "TOK_INSTRUCTIONS",
  "TOK_INTEGER", "TOK_ISO646String", "TOK_MAX", "TOK_MIN",
  "TOK_MINUS_INFINITY", "TOK_NULL", "TOK_NumericString", "TOK_OBJECT",
  "TOK_ObjectDescriptor", "TOK_OCTET", "TOK_OF", "TOK_OPTIONAL",
  "TOK_PATTERN", "TOK_PDV", "TOK_PLUS_INFINITY", "TOK_PRESENT",
  "TOK_PrintableString", "TOK_PRIVATE", "TOK_REAL", "TOK_RELATIVE_OID",
  "TOK_SEQUENCE", "TOK_SET", "TOK_SIZE", "TOK_STRING", "TOK_SYNTAX",
  "TOK_T61String", "TOK_TAGS", "TOK_TeletexString", "TOK_TRUE",
  "TOK_TYPE_IDENTIFIER", "TOK_UNIQUE", "TOK_UNIVERSAL",
  "TOK_UniversalString", "TOK_UTCTime", "TOK_UTF8String",
  "TOK_VideotexString", "TOK_VisibleString", "TOK_WITH",
  "\"UTF-8 byte order mark\"", "TOK_EXCEPT", "'^'", "TOK_INTERSECTION",
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'['", "']'", "'!'",
  "'.'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
  "ModuleDefinition", "$@1", "optObjectIdentifier", "ObjectIdentifier",
  "ObjectIdentifierBody", "ObjectIdentifierElement",
  "optModuleDefinitionFlags", "ModuleDefinitionFlags",
  "ModuleDefinitionFlag", "optModuleBody", "ModuleBody", "AssignmentList",
  "Assignment", "$@2", "optImports", "ImportsDefinition",
  "optImportsBundleSet", "ImportsBundleSet", "AssignedIdentifier",
  "ImportsBundle", "ImportsList", "ImportsElement", "optExports",
  "ExportsDefinition", "ExportsBody", "ExportsElement", "ValueSet",
  "ValueSetTypeAssignment", "DefinedType", "DataTypeReference",
  "ParameterArgumentList", "ParameterArgumentName", "ActualParameterList",
  "ActualParameter", "$@3", "optComponentTypeLists", "ComponentTypeLists",
  "ComponentType", "AlternativeTypeLists", "AlternativeType",
  "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField", "optWithSyntax",
  "WithSyntax", "$@4", "WithSyntaxList", "WithSyntaxToken",
  "ExtensionAndException", "Type", "TaggedType", "DefinedUntaggedType",
  "UntaggedType", "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "$@5", "SimpleValue", "DefinedValue",
  "RestrictedCharacterStringValue", "Opaque", "OpaqueFirstToken",
  "BasicTypeId", "BasicTypeId_UniverationCompatible", "BuiltinType",
  "BasicString", "UnionMark", "IntersectionMark", "optConstraint",
  "optManyConstraints", "optSizeOrConstraint", "Constraint",
  "ManyConstraints", "ConstraintSpec", "SubtypeConstraint",
  "ElementSetSpecs", "ElementSetSpec", "Unions", "Intersections",
  "IntersectionElements", "Elements", "SubtypeElements",
  "PermittedAlphabet", "SizeConstraint", "PatternConstraint", "ValueRange",
  "LowerEndValue", "UpperEndValue", "SingleValue", "BitStringValue",
  "ContainedSubtype", "InnerTypeConstraints", "SingleTypeConstraint",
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

#define YYPACT_NINF (-369)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-349)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      73,  -369,  -369,   221,    79,   221,  -369,  -369,   221,  -369,
    -369,   -21,    25,    65,  -369,  -369,  -369,  -369,    38,  -369,
      32,   216,  -369,  -369,   147,   135,    52,   115,   160,   161,
     284,   216,  -369,   108,  -369,  -369,  -369,  -369,  -369,   264,
    -369,  -369,    55,    95,   263,  -369,   267,  -369,   227,  -369,
     130,  -369,   237,  -369,  -369,   208,   867,  -369,  -369,  -369,
     274,   243,  -369,   248,   274,  -369,    28,  -369,   277,  -369,
    -369,   349,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,   867,  -369,  -369,  -369,  -369,
    -369,    13,   259,  -369,  -369,  -369,  -369,   221,   274,   278,
    -369,  -369,    35,   808,   118,   391,  -369,   944,  -369,   127,
     392,   -21,  -369,  -369,  -369,   283,  -369,  -369,   119,   138,
     285,   354,   312,  -369,   313,   291,   326,   293,  -369,  -369,
     331,   298,  -369,   350,   319,  -369,  -369,     8,   153,  -369,
    -369,   109,  -369,   299,   300,  -369,    41,  -369,  -369,  -369,
    -369,   944,  -369,  -369,  -369,  -369,   398,   303,   289,   294,
    -369,  -369,  -369,  -369,   309,  -369,  -369,   239,   221,   336,
      29,   386,   307,  -369,    31,  -369,    54,   295,   410,  -369,
    -369,   300,   100,   360,   351,  -369,  -369,   100,   352,   423,
     808,   274,  -369,  -369,   300,  -369,  -369,   722,   311,   314,
     486,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
     310,   317,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,   315,  -369,  -369,    90,    20,   172,  -369,
    -369,  -369,  -369,   318,  -369,  -369,  -369,  -369,   180,  -369,
    -369,   410,   410,   320,   182,  -369,  -369,  -369,  -369,   259,
    -369,   322,   325,  -369,  -369,   329,  -369,   185,  -369,   330,
    -369,   356,   323,   328,  -369,  -369,    37,   259,   327,   332,
     344,   418,   259,   300,   259,  -369,   296,   304,  -369,   221,
     506,   300,  -369,  -369,   337,  -369,  -369,   334,   255,   254,
    -369,   353,  -369,  -369,  -369,  -369,  -369,     5,    82,  -369,
    -369,  -369,  -369,  -369,  -369,   343,  -369,   410,   345,   410,
      35,  -369,  -369,  -369,  -369,   342,  -369,   188,  -369,  -369,
    -369,  -369,   341,   274,  -369,   347,   410,   410,   297,   309,
     300,  -369,   259,  -369,    37,   132,    37,   -20,   368,   132,
      37,   363,   239,   362,  -369,   410,  -369,   214,  -369,   355,
     262,  -369,    31,   944,   300,  -369,  -369,    54,   262,  -369,
     410,   262,   259,  -369,    30,   309,  -369,  -369,  -369,    37,
     274,   252,   614,   359,  -369,  -369,  -369,  -369,  -369,   300,
     361,   365,   366,  -369,  -369,   357,  -369,  -369,   614,  -369,
    -369,   614,   614,   367,   370,   628,   340,   259,  -369,  -369,
     259,  -369,  -369,   297,  -369,   722,   309,  -369,  -369,  -369,
    -369,  -369,  -369,   460,  -369,  -369,  -369,   145,  -369,  -369,
     364,  -369,  -369,    37,     7,  -369,    37,  -369,  -369,   379,
    -369,  -369,  -369,  -369,  -369,  -369,   410,   266,  -369,  -369,
    -369,  -369,  -369,  -369,  -369,   369,   371,  -369,   372,   373,
    -369,    61,  -369,  -369,  -369,  -369,  -369,  -369,  -369,    42,
    -369,  -369,  -369,  -369,  -369,   358,   254,  -369,  -369,  -369,
     381,  -369,  -369,  -369,     9,   217,  -369,  -369,  -369,   460,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,    37,  -369,   377,
    -369,   376,   393,  -369,  -369,  -369,  -369,    18,   297,   389,
     225,  -369,   300,   506,  -369,   410,   387,  -369,  -369,   340,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,   460,   410,  -369,
     410,   159,  -369,  -369,   387,   410,  -369,    68,   233,  -369,
    -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,    68,    64,
    -369,  -369,  -369,    40,  -369,  -369,  -369
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   347,   348,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   351,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     209,     0,   210,   211,   212,   213,   214,   222,   215,   216,
     217,   218,   219,   220,   221,    28,    29,    33,    31,    32,
      36,   336,   336,    59,    61,    39,    44,     0,     0,     0,
      34,    30,   336,     0,   340,     0,   132,     0,   337,   344,
       0,    45,    49,    51,    35,     0,    70,    69,   150,   151,
       0,   147,     0,   187,     0,     0,     0,   201,   193,   197,
       0,   200,   188,     0,     0,   189,   192,   231,   231,   196,
     140,     0,    73,     0,   229,   139,    65,   203,   199,   141,
     198,     0,    75,   342,   343,   341,     0,     0,   150,   151,
     133,   346,   345,   338,     0,    46,    47,     0,     0,     0,
       0,     0,   202,   195,   336,   194,     0,     0,     0,   191,
     190,     0,   336,     0,     0,   232,   233,   336,     0,     0,
       0,     0,   135,   235,   230,    67,    68,     0,     0,     0,
       0,    64,   271,   180,   272,   333,   334,   335,   181,   182,
       0,     0,   171,   170,   172,   168,   164,   165,   166,   175,
     176,   173,   174,   352,   353,   177,   336,   336,     0,   105,
     152,   158,   159,   154,   155,   157,   153,   208,     0,   314,
     316,     0,     0,   129,     0,    97,   100,   101,   137,   336,
     332,     0,   325,   326,   331,   328,   149,     0,   317,     0,
     262,     0,     0,    89,    90,    96,   310,   336,   150,   151,
       0,     0,   336,     0,   336,   267,     0,     0,   240,   168,
       0,   229,   274,   270,     0,   237,   239,   241,   244,   246,
     248,   250,   252,   256,   257,   259,   260,     0,   254,   255,
     258,   238,   290,   292,   291,   300,   301,   349,     0,   349,
     336,    74,    77,    76,   236,   170,    86,     0,    80,    82,
      83,    84,   352,     0,   339,     0,     0,     0,     0,     0,
     163,   160,   336,   108,   310,   310,   310,   163,   103,   310,
     310,   119,     0,     0,   207,     0,   148,     0,   321,     0,
       0,   142,   336,     0,   229,    99,   205,     0,     0,   204,
       0,     0,   336,   143,   336,     0,   312,    94,   311,   310,
       0,     0,     0,     0,   295,   261,   273,   263,   264,     0,
       0,     0,     0,   134,   234,     0,   223,   224,     0,   225,
     226,     0,     0,   296,     0,     0,     0,   336,   350,   144,
     336,    72,    71,     0,    66,     0,     0,    79,    78,    63,
     178,   179,   185,   169,   183,   186,   167,   310,   109,   116,
       0,   115,   118,   310,   103,   104,   310,   113,   114,     0,
     102,   120,   106,   156,   315,   206,     0,     0,   130,   131,
     352,    98,   138,   136,   327,     0,     0,   318,     0,     0,
      95,   336,    91,   313,    93,   245,   293,   277,   275,     0,
     276,   278,   279,   302,   253,   242,   247,   249,   251,   297,
     298,   269,   265,   268,     0,     0,   304,   137,   137,    87,
      81,    85,   184,   117,   161,   162,   111,   310,   110,     0,
     322,     0,     0,   330,   329,   320,   319,     0,     0,     0,
       0,   282,   227,     0,   299,     0,   306,   308,   303,     0,
     145,   146,   112,   121,   323,   324,    92,   294,     0,   280,
       0,   285,   228,   243,   307,     0,   305,     0,     0,   283,
     288,   289,   287,   284,   286,   309,   125,   126,     0,     0,
     123,   127,   281,     0,   122,   124,   128
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -369,  -369,   474,   120,  -369,  -369,   401,  -369,   463,  -369,
    -369,   447,  -369,  -369,  -369,   399,  -369,  -369,  -369,  -369,
    -369,  -369,   419,  -369,   427,  -369,  -369,  -369,   466,  -369,
    -369,   -96,  -369,  -369,   338,  -369,   122,  -369,   346,    78,
     166,  -369,   183,   222,   110,  -369,   194,  -369,  -369,  -369,
      -1,  -209,  -155,   -78,  -369,  -369,  -104,  -149,  -369,   -91,
     189,  -369,   374,  -369,   195,  -154,   316,   321,  -369,  -160,
    -369,  -189,  -187,  -369,  -368,  -369,  -369,  -369,  -369,    19,
    -369,  -369,  -369,  -227,   403,  -136,  -213,  -369,  -369,   378,
    -268,  -369,   156,   154,  -295,  -369,  -369,   251,  -369,  -369,
    -369,  -369,   151,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
      34,    27,  -369,  -369,  -369,  -369,  -369,  -369,  -369,  -369,
    -369,  -369,  -369,    44,    45,  -307,  -369,  -369,   209,  -369,
     196,  -369,   125,  -369,  -369,   201,  -159,  -369,  -169,   -22,
    -369,  -369,  -369,   -34,   253,   -12,  -369,  -269
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,   114,    56,    57,    63,
      64,   166,    65,    66,    67,    46,    47,    50,    51,   201,
      87,   281,    88,   141,   142,   317,   318,   403,   262,   263,
     264,   244,   245,   116,   426,   228,   229,   430,   431,   527,
     539,   540,   265,   105,   106,   282,   143,   266,   353,   354,
     144,   145,   146,   233,   234,   541,   335,   336,    89,   283,
     328,   217,   218,   219,   413,   414,   147,   148,   149,   150,
     388,   391,   521,   192,   184,   193,   194,   284,   285,   286,
     287,   288,   289,   290,   291,   292,   293,   294,   295,   296,
     297,   472,   298,   220,   299,   300,   458,   460,   461,   462,
     500,   501,   533,   534,   301,   302,   498,   303,   395,   304,
     305,   306,   475,   476,   506,   367,   368,   238,   239,   257,
     258,   347,   348,   251,   252,   253,   221,   222,   107,   108,
     109,   156,   163,     7,   397,   223,   224,   225
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   185,   185,   160,   216,   248,    20,   140,   320,    52,
     321,   140,   382,   248,   110,   235,   102,   254,   248,   246,
      15,    68,    91,   516,   117,   247,    52,   419,   421,   422,
      68,    53,   427,   428,   451,   479,    15,    16,   337,   331,
      15,    15,    15,    69,    92,   260,   536,   198,    53,    15,
      16,    91,    69,    15,   383,   140,   195,   196,   314,   231,
     232,   537,   454,   111,    68,    15,   205,   206,   261,   152,
     536,   115,    15,    92,   536,    90,   423,   455,   365,     9,
     248,   151,    97,   231,   232,   537,    69,   231,   232,   537,
       1,     2,    12,   319,   140,   183,   181,   468,   248,   261,
     355,   140,   -26,   425,    90,    43,    15,    21,   330,   331,
     483,    15,     1,     2,   366,   393,   486,   417,   369,   488,
      48,   182,   183,   183,   424,    10,   103,   443,    10,   394,
     517,   332,   505,   104,   230,   236,   364,   375,   261,    17,
     104,   243,   243,   237,    35,   153,    98,    24,   334,   338,
     104,   104,    22,   499,   197,   104,   152,   312,   240,    33,
     538,   546,   249,   438,   255,   250,   259,   333,   151,   416,
     267,   445,   243,   365,   448,   267,   161,     3,   544,   313,
     512,   104,   530,   248,   538,   322,   365,   162,   538,   235,
     502,   439,  -266,   248,   374,   248,   376,   246,   254,   446,
      34,   154,   449,   247,  -107,   453,  -266,    36,  -107,   366,
     104,   243,    49,   450,   -88,   155,   320,   235,   321,    15,
     104,    37,   366,   189,    41,     1,     2,   190,   477,   346,
     349,   478,   402,  -347,    25,   523,   531,  -347,     1,     2,
     532,   181,   168,   457,    26,   381,   481,    59,    60,   502,
     492,   502,  -348,    38,   418,   420,  -348,   140,   226,   227,
     183,   169,    62,    15,   378,    27,   187,    28,   183,     1,
       2,   231,   232,    15,   205,   206,    29,    15,   491,   210,
     211,   314,   248,   210,   211,    15,   341,    39,   314,   407,
     342,     1,     2,    42,   344,   398,   351,   398,   345,   359,
     352,   319,   404,   360,   412,   377,   405,    15,    15,   140,
      54,   408,   158,   159,   410,   411,   415,   202,   203,   204,
      15,   205,   206,   207,   208,   209,   210,   211,   435,    55,
     545,   508,   436,   240,   545,   509,   230,   236,   440,   519,
     249,   379,   380,   520,    58,   255,   440,   542,   259,   440,
      61,   520,   267,     1,     2,   231,   232,    94,   410,   411,
     389,   390,   212,   386,   387,    95,   522,   100,   202,   203,
     204,    15,   205,   206,   207,   208,   209,   268,   269,   104,
     213,   231,   232,   484,   485,   270,   510,   511,   186,   186,
      99,   415,   113,   322,   157,   164,   167,   171,   170,   271,
     272,   172,   173,   214,   174,   175,   176,   177,   180,   179,
     199,   178,   168,   212,   273,   183,   200,   169,   191,   241,
     242,    15,   215,   274,   349,   440,   310,   307,   309,   275,
     323,   213,   362,   326,   329,   324,   356,   363,   276,   267,
     327,   343,   350,   357,   358,   361,   364,   440,   181,   372,
     370,   373,   385,   384,   214,   371,   396,  -188,   392,   399,
     406,   409,   507,   277,   425,   474,   429,   482,   465,   489,
     437,   278,   456,   279,   459,   280,   503,     8,    40,   463,
     470,    23,   464,    96,   101,   493,   415,   494,   495,   496,
     513,   469,   514,   507,   202,   203,   204,    15,   205,   206,
     207,   208,   209,   268,   269,   504,   440,   518,   440,   515,
     525,   270,   165,   535,   202,   203,   204,    15,   205,   206,
     207,   208,   209,   268,   269,   112,    93,   480,   311,   497,
     452,   270,   401,   308,   487,   441,   432,   543,   433,   212,
     273,   188,   442,   339,   466,   467,   473,   529,   340,   274,
     524,   256,   528,   526,   434,   275,   447,   213,   444,   212,
     273,   490,   400,     0,   276,     0,     0,     0,     0,   274,
       0,     0,     0,     0,   181,   275,     0,   213,   325,     0,
     214,     0,     0,     0,   276,     0,     0,     0,     0,   277,
       0,     0,     0,     0,   181,     0,     0,   278,     0,   215,
     214,   280,     0,     0,     0,     0,     0,     0,     0,   277,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   215,
       0,   280,   202,   203,   204,    15,   205,   206,   207,   208,
     209,   268,   269,     0,     0,     0,   202,   203,   204,    15,
     205,   206,   207,   208,   209,   210,   211,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   212,   273,     0,
       0,     0,     0,     0,     0,     0,     0,   274,     0,     0,
       0,   212,     0,   275,     0,   213,     0,     0,     0,     0,
       0,     0,   276,     0,     0,     0,   471,     0,     0,   213,
       0,     0,   181,     0,     0,     0,     0,     0,   214,     0,
       0,     0,     0,     0,     0,     0,     0,   277,     0,     0,
       0,     0,   214,     0,     0,     0,     0,   215,     0,   280,
     202,   203,   204,    15,   205,   206,   207,   208,   209,   268,
     269,   215,     0,     0,   120,     0,     0,     0,   121,     0,
       0,     0,   122,    70,   123,     0,   124,   125,     0,     0,
       0,     0,     0,     0,     0,     0,   126,     0,     0,     0,
     127,     0,     0,     0,   128,   212,     0,   129,    72,    73,
      74,     0,     0,     0,     0,     0,   130,     0,   131,    75,
       0,     0,     0,   315,    76,   133,    77,   134,     0,     0,
       0,     0,     0,     0,    78,     0,   135,   136,   137,   138,
       0,     0,     0,    79,     0,    80,   214,     0,     0,     0,
      81,   139,    82,    83,    84,   118,   119,     0,     0,     0,
     120,     0,     0,     0,   121,   316,     0,     0,   122,    70,
     123,     0,   124,   125,     0,     0,     0,     0,     0,     0,
       0,     0,   126,     0,     0,     0,   127,     0,     0,     0,
     128,     0,     0,   129,    72,    73,    74,     0,     0,     0,
       0,     0,   130,     0,   131,    75,     0,     0,    15,   132,
      76,   133,    77,   134,     1,     2,     0,     0,     0,     0,
      78,     0,   135,   136,   137,   138,     0,     0,    70,    79,
       0,    80,     0,     0,     0,     0,    81,   139,    82,    83,
      84,     0,     0,    71,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    72,    73,    74,     0,     0,   104,     0,
       0,     0,     0,     0,    75,     0,     0,     0,     0,    76,
       0,    77,     0,     0,     0,     0,     0,     0,     0,    78,
       0,     0,     0,     0,     0,     0,     0,     0,    79,     0,
      80,   158,   159,     0,     0,    81,   120,    82,    83,    84,
     121,     0,     0,     0,   122,    70,   123,     0,   124,   125,
       0,     0,     0,     0,     0,     0,     0,     0,   126,     0,
       0,     0,   127,     0,     0,     0,   128,     0,     0,   129,
      72,    73,    74,     0,     0,     0,     0,     0,   130,     0,
     131,    75,     0,     0,     0,   132,    76,   133,    77,   134,
       0,     0,     0,     0,     0,     0,    78,     0,   135,   136,
     137,   138,     0,     0,     0,    79,     0,    80,     0,     0,
       0,     0,    81,   139,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   137,   138,   107,   164,   174,    18,   103,   197,    43,
     197,   107,   280,   182,    92,   169,     3,   176,   187,   174,
      11,    55,    56,     5,   102,   174,    60,   334,   335,   336,
      64,    43,   339,   340,     4,   403,    11,    12,    18,    19,
      11,    11,    11,    55,    56,   181,     6,   151,    60,    11,
      12,    85,    64,    11,   281,   151,    15,    16,   194,    19,
      20,    21,   369,    97,    98,    11,    12,    13,    38,   103,
       6,    36,    11,    85,     6,    56,    96,   372,    41,     0,
     249,   103,    54,    19,    20,    21,    98,    19,    20,    21,
      17,    18,   113,   197,   190,   115,    88,   392,   267,    38,
     249,   197,    47,    96,    85,    50,    11,    42,    18,    19,
     417,    11,    17,    18,    77,   110,   423,   330,   267,   426,
      25,   113,   115,   115,   337,     5,   113,   354,     8,   124,
     498,    41,   123,   120,   168,   169,   118,   273,    38,   114,
     120,   111,   111,   114,    92,    27,   118,   115,   226,   227,
     120,   120,   114,   111,   113,   120,   190,   191,   170,    12,
     120,   121,   174,   350,   176,   111,   178,    77,   190,   329,
     182,   358,   111,    41,   361,   187,    49,   104,   114,   191,
     487,   120,    23,   352,   120,   197,    41,    60,   120,   343,
     459,   350,   110,   362,   272,   364,   274,   352,   357,   358,
      65,    83,   361,   352,   114,   365,   124,    92,   118,    77,
     120,   111,   117,   362,   114,    97,   405,   371,   405,    11,
     120,    61,    77,   114,   116,    17,    18,   118,   397,   241,
     242,   400,   310,   114,    18,   503,    77,   118,    17,    18,
      81,    88,   123,   379,    28,   279,   406,   117,   118,   518,
     437,   520,   114,    92,   332,   123,   118,   353,    19,    20,
     115,   123,    54,    11,   276,    49,   113,    51,   115,    17,
      18,    19,    20,    11,    12,    13,    60,    11,    12,    17,
      18,   417,   451,    17,    18,    11,   114,     3,   424,   323,
     118,    17,    18,    29,   114,   307,   114,   309,   118,   114,
     118,   405,   114,   118,     7,     9,   118,    11,    11,   405,
      47,   323,    17,    18,   326,   327,   328,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,   114,    62,
     539,   114,   118,   345,   543,   118,   370,   371,   350,   114,
     352,    37,    38,   118,   117,   357,   358,   114,   360,   361,
     113,   118,   364,    17,    18,    19,    20,   114,   370,   371,
     106,   107,    53,   108,   109,   117,   502,    18,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,   120,
      71,    19,    20,    19,    20,    25,   477,   478,   137,   138,
     113,   403,   114,   405,     3,     3,   113,    43,   113,    39,
      40,    89,    89,    94,   113,    79,   113,    76,    89,    59,
      12,   113,   123,    53,    54,   115,   113,   123,   119,    33,
     113,    11,   113,    63,   436,   437,     3,    76,    76,    69,
     119,    71,    76,   123,   119,   121,   114,   114,    78,   451,
     123,   123,   122,   118,   115,   115,   118,   459,    88,   105,
     123,    33,   118,   116,    94,   123,   113,   115,   105,   114,
     119,   114,   474,   103,    96,   125,   103,     7,   111,    90,
     115,   111,   113,   113,   113,   115,   118,     3,    31,   114,
     110,    18,   116,    64,    85,   116,   498,   116,   116,   116,
     113,   124,   116,   505,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,   124,   518,   118,   520,   116,
     123,    25,   111,   525,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    98,    60,   405,   190,   451,
     364,    25,   310,   187,   424,   352,   342,   538,   343,    53,
      54,   138,   353,   227,   388,   391,   395,   520,   227,    63,
     505,   177,   518,   509,   345,    69,   360,    71,   357,    53,
      54,   436,   309,    -1,    78,    -1,    -1,    -1,    -1,    63,
      -1,    -1,    -1,    -1,    88,    69,    -1,    71,   200,    -1,
      94,    -1,    -1,    -1,    78,    -1,    -1,    -1,    -1,   103,
      -1,    -1,    -1,    -1,    88,    -1,    -1,   111,    -1,   113,
      94,   115,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   103,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   113,
      -1,   115,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,    -1,    -1,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    54,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    63,    -1,    -1,
      -1,    53,    -1,    69,    -1,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    78,    -1,    -1,    -1,    68,    -1,    -1,    71,
      -1,    -1,    88,    -1,    -1,    -1,    -1,    -1,    94,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   103,    -1,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    -1,   113,    -1,   115,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,   113,    -1,    -1,    22,    -1,    -1,    -1,    26,    -1,
      -1,    -1,    30,    31,    32,    -1,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    44,    -1,    -1,    -1,
      48,    -1,    -1,    -1,    52,    53,    -1,    55,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,    64,    -1,    66,    67,
      -1,    -1,    -1,    71,    72,    73,    74,    75,    -1,    -1,
      -1,    -1,    -1,    -1,    82,    -1,    84,    85,    86,    87,
      -1,    -1,    -1,    91,    -1,    93,    94,    -1,    -1,    -1,
      98,    99,   100,   101,   102,    17,    18,    -1,    -1,    -1,
      22,    -1,    -1,    -1,    26,   113,    -1,    -1,    30,    31,
      32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    44,    -1,    -1,    -1,    48,    -1,    -1,    -1,
      52,    -1,    -1,    55,    56,    57,    58,    -1,    -1,    -1,
      -1,    -1,    64,    -1,    66,    67,    -1,    -1,    11,    71,
      72,    73,    74,    75,    17,    18,    -1,    -1,    -1,    -1,
      82,    -1,    84,    85,    86,    87,    -1,    -1,    31,    91,
      -1,    93,    -1,    -1,    -1,    -1,    98,    99,   100,   101,
     102,    -1,    -1,    46,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    56,    57,    58,    -1,    -1,   120,    -1,
      -1,    -1,    -1,    -1,    67,    -1,    -1,    -1,    -1,    72,
      -1,    74,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    82,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    91,    -1,
      93,    17,    18,    -1,    -1,    98,    22,   100,   101,   102,
      26,    -1,    -1,    -1,    30,    31,    32,    -1,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    44,    -1,
      -1,    -1,    48,    -1,    -1,    -1,    52,    -1,    -1,    55,
      56,    57,    58,    -1,    -1,    -1,    -1,    -1,    64,    -1,
      66,    67,    -1,    -1,    -1,    71,    72,    73,    74,    75,
      -1,    -1,    -1,    -1,    -1,    -1,    82,    -1,    84,    85,
      86,    87,    -1,    -1,    -1,    91,    -1,    93,    -1,    -1,
      -1,    -1,    98,    99,   100,   101,   102
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   104,   127,   128,   129,   269,   128,     0,
     129,   130,   113,   131,   132,    11,    12,   114,   133,   134,
     271,    42,   114,   134,   115,    18,    28,    49,    51,    60,
     135,   136,   137,    12,    65,    92,    92,    61,    92,     3,
     137,   116,    29,    50,   138,   139,   151,   152,    25,   117,
     153,   154,   269,   271,    47,    62,   143,   144,   117,   117,
     118,   113,    54,   145,   146,   148,   149,   150,   269,   271,
      31,    46,    56,    57,    58,    67,    72,    74,    82,    91,
      93,    98,   100,   101,   102,   140,   141,   156,   158,   194,
     205,   269,   271,   154,   114,   117,   148,    54,   118,   113,
      18,   141,     3,   113,   120,   179,   180,   264,   265,   266,
     179,   269,   150,   114,   142,    36,   169,   179,    17,    18,
      22,    26,    30,    32,    34,    35,    44,    48,    52,    55,
      64,    66,    71,    73,    75,    84,    85,    86,    87,    99,
     157,   159,   160,   182,   186,   187,   188,   202,   203,   204,
     205,   265,   269,    27,    83,    97,   267,     3,    17,    18,
     182,    49,    60,   268,     3,   132,   147,   113,   123,   123,
     113,    43,    89,    89,   113,    79,   113,    76,   113,    59,
      89,    88,   113,   115,   210,   211,   223,   113,   210,   114,
     118,   119,   209,   211,   212,    15,    16,   113,   182,    12,
     113,   155,     8,     9,    10,    12,    13,    14,    15,    16,
      17,    18,    53,    71,    94,   113,   195,   197,   198,   199,
     229,   262,   263,   271,   272,   273,    19,    20,   171,   172,
     269,    19,    20,   189,   190,   191,   269,   114,   253,   254,
     271,    33,   113,   111,   167,   168,   178,   183,   264,   271,
     111,   259,   260,   261,   262,   271,   188,   255,   256,   271,
     211,    38,   164,   165,   166,   178,   183,   271,    17,    18,
      25,    39,    40,    54,    63,    69,    78,   103,   111,   113,
     115,   157,   181,   195,   213,   214,   215,   216,   217,   218,
     219,   220,   221,   222,   223,   224,   225,   226,   228,   230,
     231,   240,   241,   243,   245,   246,   247,    76,   164,    76,
       3,   160,   269,   271,   211,    71,   113,   161,   162,   182,
     197,   198,   271,   119,   121,   215,   123,   123,   196,   119,
      18,    19,    41,    77,   179,   192,   193,    18,   179,   192,
     193,   114,   118,   123,   114,   118,   271,   257,   258,   271,
     122,   114,   118,   184,   185,   183,   114,   118,   115,   114,
     118,   115,    76,   114,   118,    41,    77,   251,   252,   183,
     123,   123,   105,    33,   179,   211,   179,     9,   271,    37,
      38,   269,   216,   209,   116,   118,   108,   109,   206,   106,
     107,   207,   105,   110,   124,   244,   113,   270,   271,   114,
     270,   169,   179,   163,   114,   118,   119,   269,   271,   114,
     271,   271,     7,   200,   201,   271,   195,   212,   179,   251,
     123,   251,   251,    96,   212,    96,   170,   251,   251,   103,
     173,   174,   172,   190,   254,   114,   118,   115,   198,   262,
     271,   168,   186,   209,   261,   198,   262,   256,   198,   262,
     183,     4,   166,   195,   251,   220,   113,   211,   232,   113,
     233,   234,   235,   114,   116,   111,   218,   219,   220,   124,
     110,    68,   227,   228,   125,   248,   249,   264,   264,   200,
     162,   195,     7,   251,    19,    20,   251,   170,   251,    90,
     258,    12,   198,   116,   116,   116,   116,   165,   242,   111,
     236,   237,   273,   118,   124,   123,   250,   271,   114,   118,
     185,   185,   251,   113,   116,   116,     5,   200,   118,   114,
     118,   208,   211,   216,   250,   123,   249,   175,   236,   237,
      23,    77,    81,   238,   239,   271,     6,    21,   120,   176,
     177,   191,   114,   176,   114,   177,   121
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   126,   127,   127,   128,   128,   130,   129,   131,   131,
     132,   132,   133,   133,   134,   134,   134,   135,   135,   136,
     136,   137,   137,   137,   137,   137,   138,   138,   139,   140,
     140,   141,   141,   141,   142,   141,   141,   143,   143,   144,
     144,   145,   145,   146,   146,   147,   147,   148,   149,   149,
     150,   150,   150,   151,   151,   152,   152,   152,   153,   153,
     154,   154,   154,   155,   156,   157,   157,   157,   157,   158,
     158,   158,   158,   159,   159,   160,   160,   160,   160,   160,
     161,   161,   162,   162,   162,   162,   163,   162,   164,   164,
     165,   165,   165,   166,   166,   166,   166,   167,   167,   168,
     168,   168,   169,   170,   170,   171,   171,   172,   172,   172,
     172,   172,   172,   172,   172,   172,   172,   172,   172,   173,
     173,   175,   174,   176,   176,   177,   177,   177,   177,   178,
     178,   178,   179,   180,   181,   182,   183,   184,   185,   186,
     186,   187,   187,   187,   187,   187,   187,   187,   187,   187,
     188,   188,   188,   188,   188,   189,   189,   190,   191,   191,
     192,   192,   192,   193,   194,   195,   195,   195,   196,   195,
     197,   197,   197,   197,   197,   197,   197,   198,   198,   198,
     199,   199,   199,   200,   200,   201,   201,   202,   202,   202,
     202,   202,   202,   202,   202,   202,   202,   202,   202,   202,
     203,   203,   203,   204,   204,   204,   204,   204,   204,   205,
     205,   205,   205,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   205,   206,   206,   207,   207,   208,   208,   209,
     209,   210,   210,   210,   211,   212,   212,   213,   213,   214,
     215,   215,   215,   215,   216,   216,   217,   217,   218,   218,
     219,   219,   220,   220,   221,   221,   221,   221,   221,   221,
     221,   222,   223,   224,   224,   225,   226,   226,   227,   227,
     228,   229,   229,   230,   230,   231,   231,   232,   233,   233,
     234,   235,   236,   236,   237,   238,   238,   239,   239,   239,
     240,   240,   240,   242,   241,   243,   244,   244,   244,   244,
     245,   245,   246,   247,   248,   248,   249,   249,   250,   250,
     251,   251,   252,   252,   253,   253,   254,   255,   255,   256,
     256,   257,   257,   258,   258,   259,   260,   260,   261,   261,
     261,   261,   261,   262,   262,   263,   264,   264,   265,   266,
     267,   267,   267,   267,   268,   268,   268,   269,   269,   270,
     270,   271,   272,   273
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     9,     0,     1,
       3,     2,     1,     2,     1,     4,     1,     0,     1,     1,
       2,     2,     2,     2,     2,     2,     0,     1,     3,     1,
       2,     1,     1,     1,     0,     3,     1,     0,     1,     3,
       2,     0,     1,     1,     2,     0,     1,     4,     1,     3,
       1,     3,     1,     0,     1,     3,     3,     2,     1,     3,
       1,     3,     1,     3,     4,     1,     4,     2,     2,     3,
       3,     6,     6,     1,     3,     1,     3,     3,     4,     4,
       1,     3,     1,     1,     1,     3,     0,     3,     0,     1,
       1,     3,     5,     3,     2,     3,     1,     1,     3,     2,
       1,     1,     5,     0,     1,     1,     3,     1,     2,     3,
       4,     4,     5,     3,     3,     3,     3,     4,     3,     0,
       1,     0,     6,     1,     2,     1,     1,     1,     3,     1,
       3,     3,     1,     2,     2,     2,     3,     0,     2,     1,
       1,     1,     4,     4,     4,     6,     6,     1,     4,     3,
       1,     1,     3,     3,     3,     1,     3,     1,     1,     1,
       1,     3,     3,     1,     4,     1,     1,     3,     0,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     3,     3,
       1,     1,     1,     1,     2,     1,     1,     1,     1,     1,
       2,     2,     1,     1,     2,     2,     1,     1,     1,     1,
       1,     1,     2,     1,     4,     4,     5,     4,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     1,     0,
       1,     0,     1,     1,     3,     1,     2,     1,     1,     1,
       1,     1,     3,     5,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     1,     1,     1,     1,     1,
       1,     2,     2,     2,     2,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     1,     3,     3,     1,     1,     1,
       3,     5,     1,     3,     3,     0,     1,     1,     1,     1,
       1,     1,     1,     0,     5,     2,     1,     2,     2,     3,
       1,     1,     3,     4,     1,     3,     2,     3,     1,     3,
       0,     1,     1,     2,     1,     3,     1,     1,     3,     4,
       4,     1,     3,     4,     4,     1,     1,     3,     1,     4,
       4,     1,     1,     1,     1,     1,     0,     1,     2,     4,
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
  YY_USE (yykind);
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
#line 440 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2045 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 443 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2053 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 449 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2063 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 454 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2072 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 471 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2078 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 476 "asn1p_y.y"
                        {

		(yyval.a_module) = currentModule;

		if((yyvsp[-1].a_module)) {
			asn1p_module_t tmp = *((yyval.a_module));
			*((yyval.a_module)) = *((yyvsp[-1].a_module));
			*((yyvsp[-1].a_module)) = tmp;
			asn1p_module_free((yyvsp[-1].a_module));
		} else {
			/* There's a chance that a module is just plain empty */
		}

		(yyval.a_module)->ModuleName = (yyvsp[-8].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-6].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-4].a_module_flags);
	}
#line 2100 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 500 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2106 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 501 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2112 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 505 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2120 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 508 "asn1p_y.y"
                  {
		(yyval.a_oid) = 0;
	}
#line 2128 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 514 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2139 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 520 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2150 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 529 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2159 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 533 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2168 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 537 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2177 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 547 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2183 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 548 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2191 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 557 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2199 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 560 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2207 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 569 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2215 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 572 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2223 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 575 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2231 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 578 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2239 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 582 "asn1p_y.y"
                                                {
		/* X.680Amd1 specifies TAG and XER */
		if(strcmp((yyvsp[-1].tv_str), "TAG") == 0) {
		 	(yyval.a_module_flags) = MSF_TAG_INSTRUCTIONS;
		} else if(strcmp((yyvsp[-1].tv_str), "XER") == 0) {
		 	(yyval.a_module_flags) = MSF_XER_INSTRUCTIONS;
		} else {
			fprintf(stderr,
				"WARNING: %s INSTRUCTIONS at %s:%d: "
				"Unrecognized encoding reference\n",
				(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		 	(yyval.a_module_flags) = MSF_unk_INSTRUCTIONS;
		}
		free((yyvsp[-1].tv_str));
	}
#line 2259 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 603 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2265 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 604 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2273 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 613 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2288 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 626 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2296 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 629 "asn1p_y.y"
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
#line 2311 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 646 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2323 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 653 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2335 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 667 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2347 "asn1p_y.c"
    break;

  case 34: /* $@2: %empty  */
#line 675 "asn1p_y.y"
                { asn1p_lexer_hack_push_encoding_control(); }
#line 2353 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference $@2  */
#line 676 "asn1p_y.y"
                        {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[-1].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[-1].tv_str));
		(yyval.a_module) = 0;
	}
#line 2366 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 688 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2376 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 701 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2382 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 705 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2394 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 715 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2402 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 721 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2408 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 725 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2418 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 730 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2427 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 737 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2433 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 738 "asn1p_y.y"
                           { (yyval.a_aid).oid = (yyvsp[0].a_oid); }
#line 2439 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 742 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2452 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 753 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2462 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 758 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2471 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 765 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2482 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 771 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2493 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 777 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2504 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 787 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2510 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 788 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2524 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 800 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2532 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 803 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2540 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 806 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2550 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 814 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2560 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 819 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2569 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 826 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2580 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 832 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2591 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 838 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2602 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' ElementSetSpecs '}'  */
#line 847 "asn1p_y.y"
                                  { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2608 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 850 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2620 "asn1p_y.c"
    break;

  case 65: /* DefinedType: ComplexTypeReference  */
#line 870 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2632 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 880 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2645 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 888 "asn1p_y.y"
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
#line 2676 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 914 "asn1p_y.y"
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
#line 2702 "asn1p_y.c"
    break;

  case 69: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 947 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2713 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 953 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2724 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 969 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2734 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 975 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2744 "asn1p_y.c"
    break;

  case 73: /* ParameterArgumentList: ParameterArgumentName  */
#line 983 "asn1p_y.y"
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
#line 2760 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 994 "asn1p_y.y"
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
#line 2775 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentName: TypeRefName  */
#line 1007 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2785 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1012 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2795 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1017 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2805 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1022 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2816 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1028 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2827 "asn1p_y.c"
    break;

  case 80: /* ActualParameterList: ActualParameter  */
#line 1037 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2837 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1042 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2846 "asn1p_y.c"
    break;

  case 83: /* ActualParameter: SimpleValue  */
#line 1050 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2859 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: DefinedValue  */
#line 1058 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 2872 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: Identifier ':' Value  */
#line 1066 "asn1p_y.y"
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
#line 2891 "asn1p_y.c"
    break;

  case 86: /* $@3: %empty  */
#line 1080 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 2897 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: '{' $@3 Opaque  */
#line 1080 "asn1p_y.y"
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
	}
#line 2913 "asn1p_y.c"
    break;

  case 88: /* optComponentTypeLists: %empty  */
#line 1108 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 2919 "asn1p_y.c"
    break;

  case 89: /* optComponentTypeLists: ComponentTypeLists  */
#line 1109 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 2925 "asn1p_y.c"
    break;

  case 90: /* ComponentTypeLists: ComponentType  */
#line 1112 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2935 "asn1p_y.c"
    break;

  case 91: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1117 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2944 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1121 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 2956 "asn1p_y.c"
    break;

  case 93: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1131 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 2968 "asn1p_y.c"
    break;

  case 94: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1138 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 2979 "asn1p_y.c"
    break;

  case 95: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1144 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2991 "asn1p_y.c"
    break;

  case 96: /* ComponentType: ExtensionAndException  */
#line 1151 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 2999 "asn1p_y.c"
    break;

  case 97: /* AlternativeTypeLists: AlternativeType  */
#line 1157 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3009 "asn1p_y.c"
    break;

  case 98: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1162 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3018 "asn1p_y.c"
    break;

  case 99: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1169 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3028 "asn1p_y.c"
    break;

  case 100: /* AlternativeType: ExtensionAndException  */
#line 1174 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3036 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1177 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3045 "asn1p_y.c"
    break;

  case 102: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1184 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3057 "asn1p_y.c"
    break;

  case 103: /* optUNIQUE: %empty  */
#line 1194 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3063 "asn1p_y.c"
    break;

  case 104: /* optUNIQUE: TOK_UNIQUE  */
#line 1195 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3069 "asn1p_y.c"
    break;

  case 105: /* FieldSpec: ClassField  */
#line 1199 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3081 "asn1p_y.c"
    break;

  case 106: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1206 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3090 "asn1p_y.c"
    break;

  case 107: /* ClassField: TOK_typefieldreference  */
#line 1216 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3104 "asn1p_y.c"
    break;

  case 108: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1225 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3118 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1235 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_DEFAULT;
		(yyval.a_expr)->marker.default_value = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_expr)->marker.default_value);
	}
#line 3133 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1247 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3147 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1262 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = 1;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3172 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1287 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), tref);
	}
#line 3198 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1310 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3211 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1320 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3225 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1331 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3238 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1341 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3252 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1352 "asn1p_y.y"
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
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), tref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3277 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1374 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3291 "asn1p_y.c"
    break;

  case 119: /* optWithSyntax: %empty  */
#line 1386 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3297 "asn1p_y.c"
    break;

  case 120: /* optWithSyntax: WithSyntax  */
#line 1387 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3305 "asn1p_y.c"
    break;

  case 121: /* $@4: %empty  */
#line 1394 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3311 "asn1p_y.c"
    break;

  case 122: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@4 WithSyntaxList '}'  */
#line 1396 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3319 "asn1p_y.c"
    break;

  case 123: /* WithSyntaxList: WithSyntaxToken  */
#line 1402 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3328 "asn1p_y.c"
    break;

  case 124: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1406 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3337 "asn1p_y.c"
    break;

  case 125: /* WithSyntaxToken: TOK_whitespace  */
#line 1413 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3346 "asn1p_y.c"
    break;

  case 126: /* WithSyntaxToken: TOK_Literal  */
#line 1417 "asn1p_y.y"
                      {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3354 "asn1p_y.c"
    break;

  case 127: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1420 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3363 "asn1p_y.c"
    break;

  case 128: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1424 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3371 "asn1p_y.c"
    break;

  case 129: /* ExtensionAndException: "..."  */
#line 1430 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3384 "asn1p_y.c"
    break;

  case 130: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1438 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3398 "asn1p_y.c"
    break;

  case 131: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1447 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3412 "asn1p_y.c"
    break;

  case 133: /* TaggedType: optTag UntaggedType  */
#line 1461 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_tag);
    }
#line 3421 "asn1p_y.c"
    break;

  case 134: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1468 "asn1p_y.y"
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
#line 3445 "asn1p_y.c"
    break;

  case 135: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1490 "asn1p_y.y"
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
#line 3469 "asn1p_y.c"
    break;

  case 136: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1512 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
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
#line 3494 "asn1p_y.c"
    break;

  case 137: /* NSTD_IndirectMarker: %empty  */
#line 1535 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3503 "asn1p_y.c"
    break;

  case 138: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1542 "asn1p_y.y"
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
#line 3524 "asn1p_y.c"
    break;

  case 142: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1566 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3535 "asn1p_y.c"
    break;

  case 143: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1572 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3546 "asn1p_y.c"
    break;

  case 144: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1578 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3557 "asn1p_y.c"
    break;

  case 145: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1584 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_tag);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3572 "asn1p_y.c"
    break;

  case 146: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1594 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_tag);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3587 "asn1p_y.c"
    break;

  case 147: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1604 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3598 "asn1p_y.c"
    break;

  case 148: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1610 "asn1p_y.y"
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
#line 3615 "asn1p_y.c"
    break;

  case 149: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1622 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3627 "asn1p_y.c"
    break;

  case 150: /* ComplexTypeReference: TOK_typereference  */
#line 1637 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3640 "asn1p_y.c"
    break;

  case 151: /* ComplexTypeReference: TOK_capitalreference  */
#line 1645 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3653 "asn1p_y.c"
    break;

  case 152: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1653 "asn1p_y.y"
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
#line 3669 "asn1p_y.c"
    break;

  case 153: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1664 "asn1p_y.y"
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
#line 3685 "asn1p_y.c"
    break;

  case 154: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1675 "asn1p_y.y"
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
#line 3709 "asn1p_y.c"
    break;

  case 155: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1697 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3722 "asn1p_y.c"
    break;

  case 156: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1705 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3734 "asn1p_y.c"
    break;

  case 158: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1718 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3743 "asn1p_y.c"
    break;

  case 159: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1723 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3752 "asn1p_y.c"
    break;

  case 160: /* FieldName: TOK_typefieldreference  */
#line 1732 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3762 "asn1p_y.c"
    break;

  case 161: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1737 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3772 "asn1p_y.c"
    break;

  case 162: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1742 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3782 "asn1p_y.c"
    break;

  case 163: /* DefinedObjectClass: TOK_capitalreference  */
#line 1750 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3792 "asn1p_y.c"
    break;

  case 164: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1773 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3804 "asn1p_y.c"
    break;

  case 167: /* Value: Identifier ':' Value  */
#line 1785 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 3817 "asn1p_y.c"
    break;

  case 168: /* $@5: %empty  */
#line 1793 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3823 "asn1p_y.c"
    break;

  case 169: /* Value: '{' $@5 Opaque  */
#line 1793 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 3833 "asn1p_y.c"
    break;

  case 170: /* SimpleValue: TOK_NULL  */
#line 1801 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 3843 "asn1p_y.c"
    break;

  case 171: /* SimpleValue: TOK_FALSE  */
#line 1806 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 3853 "asn1p_y.c"
    break;

  case 172: /* SimpleValue: TOK_TRUE  */
#line 1811 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 3863 "asn1p_y.c"
    break;

  case 178: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 1830 "asn1p_y.y"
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
#line 3882 "asn1p_y.c"
    break;

  case 179: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 1844 "asn1p_y.y"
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
#line 3901 "asn1p_y.c"
    break;

  case 180: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 1862 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
	}
#line 3910 "asn1p_y.c"
    break;

  case 181: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 1866 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 3920 "asn1p_y.c"
    break;

  case 182: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 1871 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 3930 "asn1p_y.c"
    break;

  case 183: /* Opaque: OpaqueFirstToken  */
#line 1879 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 3944 "asn1p_y.c"
    break;

  case 184: /* Opaque: Opaque TOK_opaque  */
#line 1888 "asn1p_y.y"
                            {
		int newsize = (yyvsp[-1].tv_opaque).len + (yyvsp[0].tv_opaque).len;
		char *p = malloc(newsize + 1);
		checkmem(p);
		memcpy(p         , (yyvsp[-1].tv_opaque).buf, (yyvsp[-1].tv_opaque).len);
		memcpy(p + (yyvsp[-1].tv_opaque).len, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		p[newsize] = '\0';
		free((yyvsp[-1].tv_opaque).buf);
		free((yyvsp[0].tv_opaque).buf);
		(yyval.tv_opaque).buf = p;
		(yyval.tv_opaque).len = newsize;
	}
#line 3961 "asn1p_y.c"
    break;

  case 186: /* OpaqueFirstToken: Identifier  */
#line 1904 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 3970 "asn1p_y.c"
    break;

  case 187: /* BasicTypeId: TOK_BOOLEAN  */
#line 1910 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 3976 "asn1p_y.c"
    break;

  case 188: /* BasicTypeId: TOK_NULL  */
#line 1911 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 3982 "asn1p_y.c"
    break;

  case 189: /* BasicTypeId: TOK_REAL  */
#line 1912 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 3988 "asn1p_y.c"
    break;

  case 190: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 1913 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 3994 "asn1p_y.c"
    break;

  case 191: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 1914 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4000 "asn1p_y.c"
    break;

  case 192: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 1915 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4006 "asn1p_y.c"
    break;

  case 193: /* BasicTypeId: TOK_EXTERNAL  */
#line 1916 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4012 "asn1p_y.c"
    break;

  case 194: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 1917 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4018 "asn1p_y.c"
    break;

  case 195: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 1918 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4024 "asn1p_y.c"
    break;

  case 196: /* BasicTypeId: TOK_UTCTime  */
#line 1919 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4030 "asn1p_y.c"
    break;

  case 197: /* BasicTypeId: TOK_GeneralizedTime  */
#line 1920 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4036 "asn1p_y.c"
    break;

  case 200: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 1929 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4042 "asn1p_y.c"
    break;

  case 201: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 1930 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4048 "asn1p_y.c"
    break;

  case 202: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 1931 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4054 "asn1p_y.c"
    break;

  case 203: /* BuiltinType: BasicTypeId  */
#line 1935 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4065 "asn1p_y.c"
    break;

  case 204: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 1941 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4075 "asn1p_y.c"
    break;

  case 205: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 1946 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4085 "asn1p_y.c"
    break;

  case 206: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 1951 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4095 "asn1p_y.c"
    break;

  case 207: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 1956 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4105 "asn1p_y.c"
    break;

  case 208: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 1961 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4116 "asn1p_y.c"
    break;

  case 209: /* BasicString: TOK_BMPString  */
#line 1970 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4122 "asn1p_y.c"
    break;

  case 210: /* BasicString: TOK_GeneralString  */
#line 1971 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4131 "asn1p_y.c"
    break;

  case 211: /* BasicString: TOK_GraphicString  */
#line 1975 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4140 "asn1p_y.c"
    break;

  case 212: /* BasicString: TOK_IA5String  */
#line 1979 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4146 "asn1p_y.c"
    break;

  case 213: /* BasicString: TOK_ISO646String  */
#line 1980 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4152 "asn1p_y.c"
    break;

  case 214: /* BasicString: TOK_NumericString  */
#line 1981 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4158 "asn1p_y.c"
    break;

  case 215: /* BasicString: TOK_PrintableString  */
#line 1982 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4164 "asn1p_y.c"
    break;

  case 216: /* BasicString: TOK_T61String  */
#line 1983 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4173 "asn1p_y.c"
    break;

  case 217: /* BasicString: TOK_TeletexString  */
#line 1987 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4179 "asn1p_y.c"
    break;

  case 218: /* BasicString: TOK_UniversalString  */
#line 1988 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4185 "asn1p_y.c"
    break;

  case 219: /* BasicString: TOK_UTF8String  */
#line 1989 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4191 "asn1p_y.c"
    break;

  case 220: /* BasicString: TOK_VideotexString  */
#line 1990 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4200 "asn1p_y.c"
    break;

  case 221: /* BasicString: TOK_VisibleString  */
#line 1994 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4206 "asn1p_y.c"
    break;

  case 222: /* BasicString: TOK_ObjectDescriptor  */
#line 1995 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4212 "asn1p_y.c"
    break;

  case 227: /* optConstraint: %empty  */
#line 2007 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4218 "asn1p_y.c"
    break;

  case 229: /* optManyConstraints: %empty  */
#line 2012 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4224 "asn1p_y.c"
    break;

  case 231: /* optSizeOrConstraint: %empty  */
#line 2017 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4230 "asn1p_y.c"
    break;

  case 233: /* optSizeOrConstraint: SizeConstraint  */
#line 2019 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4238 "asn1p_y.c"
    break;

  case 234: /* Constraint: '(' ConstraintSpec ')'  */
#line 2025 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4246 "asn1p_y.c"
    break;

  case 236: /* ManyConstraints: ManyConstraints Constraint  */
#line 2032 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4258 "asn1p_y.c"
    break;

  case 240: /* ElementSetSpecs: "..."  */
#line 2046 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4267 "asn1p_y.c"
    break;

  case 242: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2051 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4278 "asn1p_y.c"
    break;

  case 243: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2057 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4291 "asn1p_y.c"
    break;

  case 245: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2069 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4299 "asn1p_y.c"
    break;

  case 247: /* Unions: Unions UnionMark Intersections  */
#line 2076 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4307 "asn1p_y.c"
    break;

  case 249: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2083 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4315 "asn1p_y.c"
    break;

  case 251: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2091 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4323 "asn1p_y.c"
    break;

  case 253: /* Elements: '(' ElementSetSpec ')'  */
#line 2098 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4336 "asn1p_y.c"
    break;

  case 254: /* SubtypeElements: SingleValue  */
#line 2109 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4347 "asn1p_y.c"
    break;

  case 255: /* SubtypeElements: ContainedSubtype  */
#line 2115 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4358 "asn1p_y.c"
    break;

  case 261: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2131 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4366 "asn1p_y.c"
    break;

  case 262: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2136 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4374 "asn1p_y.c"
    break;

  case 263: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2141 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4384 "asn1p_y.c"
    break;

  case 264: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2146 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4398 "asn1p_y.c"
    break;

  case 265: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2158 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4410 "asn1p_y.c"
    break;

  case 267: /* LowerEndValue: TOK_MIN  */
#line 2168 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4419 "asn1p_y.c"
    break;

  case 269: /* UpperEndValue: TOK_MAX  */
#line 2175 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4428 "asn1p_y.c"
    break;

  case 271: /* BitStringValue: TOK_bstring  */
#line 2183 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4438 "asn1p_y.c"
    break;

  case 272: /* BitStringValue: TOK_hstring  */
#line 2188 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4448 "asn1p_y.c"
    break;

  case 273: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2196 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4458 "asn1p_y.c"
    break;

  case 274: /* ContainedSubtype: DefinedUntaggedType  */
#line 2202 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4468 "asn1p_y.c"
    break;

  case 275: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2214 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4476 "asn1p_y.c"
    break;

  case 276: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2217 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4486 "asn1p_y.c"
    break;

  case 280: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2225 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4492 "asn1p_y.c"
    break;

  case 281: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2227 "asn1p_y.y"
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
#line 4509 "asn1p_y.c"
    break;

  case 282: /* TypeConstraints: NamedConstraint  */
#line 2240 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4519 "asn1p_y.c"
    break;

  case 283: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2245 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4528 "asn1p_y.c"
    break;

  case 284: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2251 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4541 "asn1p_y.c"
    break;

  case 285: /* optPresenceConstraint: %empty  */
#line 2265 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4547 "asn1p_y.c"
    break;

  case 286: /* optPresenceConstraint: PresenceConstraint  */
#line 2266 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4553 "asn1p_y.c"
    break;

  case 287: /* PresenceConstraint: TOK_PRESENT  */
#line 2270 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4561 "asn1p_y.c"
    break;

  case 288: /* PresenceConstraint: TOK_ABSENT  */
#line 2273 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4569 "asn1p_y.c"
    break;

  case 289: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2276 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4577 "asn1p_y.c"
    break;

  case 293: /* $@6: %empty  */
#line 2291 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 4583 "asn1p_y.c"
    break;

  case 294: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@6 Opaque  */
#line 2291 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 4596 "asn1p_y.c"
    break;

  case 295: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2302 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
	}
#line 4607 "asn1p_y.c"
    break;

  case 296: /* ConstraintRangeSpec: ".."  */
#line 2311 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 4613 "asn1p_y.c"
    break;

  case 297: /* ConstraintRangeSpec: ".." '<'  */
#line 2312 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 4619 "asn1p_y.c"
    break;

  case 298: /* ConstraintRangeSpec: '<' ".."  */
#line 2313 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 4625 "asn1p_y.c"
    break;

  case 299: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2314 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 4631 "asn1p_y.c"
    break;

  case 300: /* TableConstraint: SimpleTableConstraint  */
#line 2317 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4639 "asn1p_y.c"
    break;

  case 301: /* TableConstraint: ComponentRelationConstraint  */
#line 2320 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4647 "asn1p_y.c"
    break;

  case 302: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2329 "asn1p_y.y"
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
#line 4665 "asn1p_y.c"
    break;

  case 303: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2345 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 4673 "asn1p_y.c"
    break;

  case 304: /* AtNotationList: AtNotationElement  */
#line 2351 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 4684 "asn1p_y.c"
    break;

  case 305: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2357 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4697 "asn1p_y.c"
    break;

  case 306: /* AtNotationElement: '@' ComponentIdList  */
#line 2371 "asn1p_y.y"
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
#line 4713 "asn1p_y.c"
    break;

  case 307: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2382 "asn1p_y.y"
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
#line 4730 "asn1p_y.c"
    break;

  case 308: /* ComponentIdList: Identifier  */
#line 2398 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 4738 "asn1p_y.c"
    break;

  case 309: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2401 "asn1p_y.y"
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
#line 4754 "asn1p_y.c"
    break;

  case 310: /* optMarker: %empty  */
#line 2421 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 4763 "asn1p_y.c"
    break;

  case 311: /* optMarker: Marker  */
#line 2425 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 4769 "asn1p_y.c"
    break;

  case 312: /* Marker: TOK_OPTIONAL  */
#line 2429 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 4778 "asn1p_y.c"
    break;

  case 313: /* Marker: TOK_DEFAULT Value  */
#line 2433 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 4787 "asn1p_y.c"
    break;

  case 314: /* IdentifierList: IdentifierElement  */
#line 2440 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4797 "asn1p_y.c"
    break;

  case 315: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2445 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 4806 "asn1p_y.c"
    break;

  case 316: /* IdentifierElement: Identifier  */
#line 2451 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 4818 "asn1p_y.c"
    break;

  case 317: /* NamedNumberList: NamedNumber  */
#line 2460 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4828 "asn1p_y.c"
    break;

  case 318: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2465 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4837 "asn1p_y.c"
    break;

  case 319: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2472 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4850 "asn1p_y.c"
    break;

  case 320: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2480 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4863 "asn1p_y.c"
    break;

  case 321: /* NamedBitList: NamedBit  */
#line 2490 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4873 "asn1p_y.c"
    break;

  case 322: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2495 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4882 "asn1p_y.c"
    break;

  case 323: /* NamedBit: Identifier '(' "number" ')'  */
#line 2502 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 4895 "asn1p_y.c"
    break;

  case 324: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2510 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4908 "asn1p_y.c"
    break;

  case 325: /* Enumerations: UniverationList  */
#line 2520 "asn1p_y.y"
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
#line 4926 "asn1p_y.c"
    break;

  case 326: /* UniverationList: UniverationElement  */
#line 2535 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4936 "asn1p_y.c"
    break;

  case 327: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2540 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4945 "asn1p_y.c"
    break;

  case 328: /* UniverationElement: Identifier  */
#line 2547 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 4957 "asn1p_y.c"
    break;

  case 329: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2554 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4970 "asn1p_y.c"
    break;

  case 330: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2562 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 4983 "asn1p_y.c"
    break;

  case 331: /* UniverationElement: SignedNumber  */
#line 2570 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4995 "asn1p_y.c"
    break;

  case 332: /* UniverationElement: "..."  */
#line 2577 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5008 "asn1p_y.c"
    break;

  case 333: /* SignedNumber: "number"  */
#line 2588 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5017 "asn1p_y.c"
    break;

  case 334: /* SignedNumber: "negative number"  */
#line 2592 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5026 "asn1p_y.c"
    break;

  case 335: /* RealValue: TOK_realnumber  */
#line 2599 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5035 "asn1p_y.c"
    break;

  case 336: /* optTag: %empty  */
#line 2630 "asn1p_y.y"
        { memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag))); }
#line 5041 "asn1p_y.c"
    break;

  case 337: /* optTag: Tag  */
#line 2631 "asn1p_y.y"
              { (yyval.a_tag) = (yyvsp[0].a_tag); }
#line 5047 "asn1p_y.c"
    break;

  case 338: /* Tag: TagTypeValue TagPlicit  */
#line 2635 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5056 "asn1p_y.c"
    break;

  case 339: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2642 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5065 "asn1p_y.c"
    break;

  case 340: /* TagClass: %empty  */
#line 2648 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5071 "asn1p_y.c"
    break;

  case 341: /* TagClass: TOK_UNIVERSAL  */
#line 2649 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5077 "asn1p_y.c"
    break;

  case 342: /* TagClass: TOK_APPLICATION  */
#line 2650 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5083 "asn1p_y.c"
    break;

  case 343: /* TagClass: TOK_PRIVATE  */
#line 2651 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5089 "asn1p_y.c"
    break;

  case 344: /* TagPlicit: %empty  */
#line 2655 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5095 "asn1p_y.c"
    break;

  case 345: /* TagPlicit: TOK_IMPLICIT  */
#line 2656 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5101 "asn1p_y.c"
    break;

  case 346: /* TagPlicit: TOK_EXPLICIT  */
#line 2657 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5107 "asn1p_y.c"
    break;

  case 347: /* TypeRefName: TOK_typereference  */
#line 2661 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5116 "asn1p_y.c"
    break;

  case 348: /* TypeRefName: TOK_capitalreference  */
#line 2665 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5125 "asn1p_y.c"
    break;

  case 349: /* optIdentifier: %empty  */
#line 2673 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5131 "asn1p_y.c"
    break;

  case 350: /* optIdentifier: Identifier  */
#line 2674 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5139 "asn1p_y.c"
    break;

  case 351: /* Identifier: "identifier"  */
#line 2680 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5148 "asn1p_y.c"
    break;

  case 352: /* IdentifierAsReference: Identifier  */
#line 2687 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5158 "asn1p_y.c"
    break;

  case 353: /* IdentifierAsValue: IdentifierAsReference  */
#line 2694 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5166 "asn1p_y.c"
    break;


#line 5170 "asn1p_y.c"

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

#line 2698 "asn1p_y.y"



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
			case ' ': case '\r': case '\n':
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
			case ' ': case '\r': case '\n':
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

static int
yyerror(void **param, const char *msg) {
	(void)param;
	return asn1p_report(msg);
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


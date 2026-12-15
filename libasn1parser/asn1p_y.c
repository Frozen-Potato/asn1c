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
  YYSYMBOL_TOK_jer_base64 = 112,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 113,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 114,          /* TOK_jer_control  */
  YYSYMBOL_115_concrete_TypeDeclaration_ = 115, /* "concrete TypeDeclaration"  */
  YYSYMBOL_116_ = 116,                     /* '{'  */
  YYSYMBOL_117_ = 117,                     /* '}'  */
  YYSYMBOL_118_ = 118,                     /* '('  */
  YYSYMBOL_119_ = 119,                     /* ')'  */
  YYSYMBOL_120_ = 120,                     /* ';'  */
  YYSYMBOL_121_ = 121,                     /* ','  */
  YYSYMBOL_122_ = 122,                     /* ':'  */
  YYSYMBOL_123_ = 123,                     /* '['  */
  YYSYMBOL_124_ = 124,                     /* ']'  */
  YYSYMBOL_125_ = 125,                     /* '!'  */
  YYSYMBOL_126_ = 126,                     /* '.'  */
  YYSYMBOL_127_ = 127,                     /* '<'  */
  YYSYMBOL_128_ = 128,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 129,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 130,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 131,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 132,         /* ModuleDefinition  */
  YYSYMBOL_133_1 = 133,                    /* $@1  */
  YYSYMBOL_optObjectIdentifier = 134,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 135,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 136,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 137,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 138, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 139,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 140,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 141,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 142,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 143,           /* AssignmentList  */
  YYSYMBOL_Assignment = 144,               /* Assignment  */
  YYSYMBOL_optImports = 145,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 146,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 147,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 148,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 149,       /* AssignedIdentifier  */
  YYSYMBOL_ImportsBundle = 150,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 151,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 152,           /* ImportsElement  */
  YYSYMBOL_optExports = 153,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 154,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 155,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 156,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 157,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 158,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 159,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 160,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 161,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 162,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 163,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 164,          /* ActualParameter  */
  YYSYMBOL_165_2 = 165,                    /* $@2  */
  YYSYMBOL_optComponentTypeLists = 166,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 167,       /* ComponentTypeLists  */
  YYSYMBOL_ComponentType = 168,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 169,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 170,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 171,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 172,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 173,                /* FieldSpec  */
  YYSYMBOL_ClassField = 174,               /* ClassField  */
  YYSYMBOL_optWithSyntax = 175,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 176,               /* WithSyntax  */
  YYSYMBOL_177_3 = 177,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 178,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 179,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 180,    /* ExtensionAndException  */
  YYSYMBOL_Type = 181,                     /* Type  */
  YYSYMBOL_TaggedType = 182,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 183,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 184,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 185,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 186,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 187, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 188,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 189,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 190,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 191, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 192, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 193,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 194,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 195,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 196,          /* ValueAssignment  */
  YYSYMBOL_Value = 197,                    /* Value  */
  YYSYMBOL_NonContainingValue = 198,       /* NonContainingValue  */
  YYSYMBOL_199_4 = 199,                    /* $@4  */
  YYSYMBOL_SimpleValue = 200,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 201,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 202, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 203,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 204,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 205,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 206, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 207,              /* BuiltinType  */
  YYSYMBOL_BasicString = 208,              /* BasicString  */
  YYSYMBOL_UnionMark = 209,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 210,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 211,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 212,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 213,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 214,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 215,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 216,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 217,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 218,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 219,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 220,                   /* Unions  */
  YYSYMBOL_Intersections = 221,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 222,     /* IntersectionElements  */
  YYSYMBOL_Elements = 223,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 224,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 225,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 226,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 227,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 228,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 229,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 230,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 231,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 232,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 233,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 234,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 235,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 236,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 237,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 238,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 239,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 240,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 241,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 242,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 243,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 244,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 245,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 246,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 247,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 248,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 249,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 250,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 251,    /* UserDefinedConstraint  */
  YYSYMBOL_252_5 = 252,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 253,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 254,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 255,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 256,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 257, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 258,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 259,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 260,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 261,                /* optMarker  */
  YYSYMBOL_Marker = 262,                   /* Marker  */
  YYSYMBOL_IdentifierList = 263,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 264,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 265,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 266,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 267,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 268,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 269,             /* Enumerations  */
  YYSYMBOL_UniverationList = 270,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 271,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 272,             /* SignedNumber  */
  YYSYMBOL_RealValue = 273,                /* RealValue  */
  YYSYMBOL_optTag = 274,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 275,       /* optJerInstructions  */
  YYSYMBOL_Tag = 276,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 277,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 278,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 279,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 280,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 281,            /* optIdentifier  */
  YYSYMBOL_Identifier = 282,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 283,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 284         /* IdentifierAsValue  */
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
#define YYLAST   1241

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  129
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  156
/* YYNRULES -- Number of rules.  */
#define YYNRULES  379
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  594

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   368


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
       2,     2,     2,   125,     2,     2,     2,     2,     2,     2,
     118,   119,     2,     2,   121,     2,   126,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   122,   120,
     127,     2,     2,     2,   128,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   123,     2,   124,   106,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   116,   108,   117,     2,     2,     2,     2,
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
     105,   107,   109,   110,   111,   112,   113,   114,   115
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   462,   462,   465,   471,   476,   493,   493,   523,   524,
     528,   531,   537,   543,   552,   556,   560,   570,   571,   580,
     583,   592,   595,   598,   601,   605,   628,   629,   638,   651,
     654,   671,   678,   692,   699,   705,   717,   730,   731,   734,
     744,   750,   751,   754,   759,   766,   767,   778,   789,   794,
     801,   807,   813,   823,   824,   836,   839,   842,   850,   855,
     862,   868,   874,   883,   886,   893,   922,   932,   940,   966,
     999,  1005,  1021,  1027,  1035,  1046,  1059,  1064,  1069,  1074,
    1080,  1089,  1094,  1101,  1102,  1110,  1118,  1132,  1132,  1160,
    1161,  1164,  1169,  1173,  1183,  1190,  1196,  1203,  1209,  1214,
    1221,  1226,  1229,  1236,  1246,  1247,  1251,  1258,  1268,  1277,
    1287,  1299,  1314,  1339,  1362,  1372,  1383,  1393,  1404,  1426,
    1438,  1439,  1446,  1445,  1454,  1458,  1465,  1469,  1472,  1476,
    1482,  1490,  1499,  1510,  1513,  1522,  1544,  1566,  1591,  1598,
    1617,  1618,  1621,  1622,  1628,  1634,  1640,  1652,  1664,  1670,
    1682,  1697,  1705,  1713,  1724,  1735,  1757,  1765,  1774,  1778,
    1783,  1792,  1797,  1802,  1810,  1833,  1843,  1844,  1853,  1854,
    1855,  1863,  1863,  1871,  1876,  1881,  1886,  1887,  1888,  1889,
    1893,  1900,  1914,  1932,  1936,  1941,  1949,  1958,  1973,  1974,
    1980,  1981,  1982,  1983,  1984,  1985,  1986,  1987,  1988,  1989,
    1990,  1991,  1992,  1999,  2000,  2001,  2005,  2011,  2016,  2021,
    2026,  2031,  2040,  2041,  2045,  2049,  2050,  2051,  2052,  2053,
    2057,  2058,  2059,  2060,  2064,  2065,  2072,  2072,  2073,  2073,
    2077,  2078,  2082,  2083,  2087,  2088,  2089,  2095,  2101,  2102,
    2111,  2111,  2113,  2116,  2120,  2121,  2127,  2138,  2139,  2145,
    2146,  2152,  2153,  2160,  2161,  2167,  2168,  2179,  2185,  2191,
    2192,  2194,  2195,  2196,  2200,  2204,  2205,  2211,  2222,  2223,
    2229,  2230,  2236,  2237,  2243,  2244,  2250,  2251,  2262,  2263,
    2277,  2282,  2287,  2292,  2304,  2313,  2314,  2320,  2321,  2326,
    2329,  2334,  2342,  2348,  2360,  2363,  2369,  2370,  2370,  2371,
    2373,  2386,  2391,  2397,  2411,  2412,  2416,  2419,  2422,  2430,
    2431,  2432,  2437,  2436,  2448,  2456,  2462,  2474,  2475,  2476,
    2477,  2480,  2483,  2492,  2508,  2514,  2520,  2534,  2545,  2561,
    2564,  2584,  2588,  2592,  2596,  2603,  2608,  2614,  2623,  2628,
    2635,  2643,  2653,  2658,  2665,  2673,  2683,  2698,  2703,  2710,
    2717,  2725,  2733,  2740,  2751,  2755,  2762,  2793,  2794,  2798,
    2803,  2811,  2812,  2817,  2825,  2832,  2838,  2839,  2840,  2841,
    2845,  2846,  2847,  2851,  2855,  2863,  2864,  2870,  2877,  2884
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
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_jer_base64",
  "TOK_jer_instruction", "TOK_jer_control", "\"concrete TypeDeclaration\"",
  "'{'", "'}'", "'('", "')'", "';'", "','", "':'", "'['", "']'", "'!'",
  "'.'", "'<'", "'@'", "$accept", "ParsedGrammar", "ModuleList",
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
  "ComponentTypeLists", "ComponentType", "AlternativeTypeLists",
  "AlternativeType", "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField",
  "optWithSyntax", "WithSyntax", "$@3", "WithSyntaxList",
  "WithSyntaxToken", "ExtensionAndException", "Type", "TaggedType",
  "DefinedUntaggedType", "UntaggedType", "MaybeIndirectTaggedType",
  "NSTD_IndirectMarker", "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "NonContainingValue", "$@4", "SimpleValue",
  "DefinedValue", "RestrictedCharacterStringValue", "Opaque",
  "OpaqueFirstToken", "BasicTypeId", "BasicTypeId_UniverationCompatible",
  "BuiltinType", "BasicString", "UnionMark", "IntersectionMark",
  "optConstraint", "optManyConstraints", "optSizeOrConstraint",
  "Constraint", "ManyConstraints", "ConstraintSpec", "SubtypeConstraint",
  "ElementSetSpecs", "ElementSetSpec", "Unions", "Intersections",
  "IntersectionElements", "Elements", "SubtypeElements",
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
  "optJerInstructions", "Tag", "TagTypeValue", "TagClass", "TagPlicit",
  "TypeRefName", "optIdentifier", "Identifier", "IdentifierAsReference",
  "IdentifierAsValue", YY_NULLPTR
};

static const char *
yysymbol_name (yysymbol_kind_t yysymbol)
{
  return yytname[yysymbol];
}
#endif

#define YYPACT_NINF (-394)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-375)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     104,  -394,  -394,   281,   139,   281,  -394,  -394,   281,  -394,
    -394,    39,    27,   156,  -394,  -394,  -394,  -394,    44,  -394,
      63,   266,  -394,  -394,   197,   154,   143,   169,   176,   178,
     278,   266,  -394,   168,  -394,  -394,  -394,  -394,  -394,   271,
    -394,  -394,   107,    87,   242,  -394,   246,  -394,   198,  -394,
     190,  -394,   207,  -394,  -394,   213,  1062,  -394,  -394,  -394,
     319,   196,  -394,   215,   319,  -394,   -13,  -394,   227,  -394,
    -394,   335,  -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,
    -394,  -394,  -394,  -394,  -394,  1062,  -394,  -394,  -394,  -394,
    -394,    29,   152,  -394,  -394,  -394,  -394,   281,   319,   244,
     268,  -394,    15,   152,   152,  1003,    79,   356,  -394,  1139,
     208,     4,   400,    39,  -394,  -394,  -394,   298,  -394,  -394,
    -394,  -394,   165,   175,   303,   362,   336,  -394,   342,   332,
     371,   333,  -394,  -394,   375,   338,  -394,   393,   367,  -394,
    -394,   -19,    -3,  -394,  -394,    46,  -394,   339,   345,  -394,
      56,  -394,  -394,  -394,  -394,  1139,  -394,  -394,  -394,  -394,
     445,   344,   340,   341,  -394,   208,   208,  -394,  -394,  -394,
    -394,   934,  -394,  -394,   314,   281,   349,    36,   431,   353,
    -394,   121,  -394,   261,   370,   454,  -394,  -394,   345,   145,
     384,   392,  -394,  -394,   145,   394,    37,  1003,   319,  -394,
    -394,   345,  -394,  -394,   839,   354,   347,   495,  -394,  -394,
    -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,   348,
     351,   934,  -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,
    -394,  -394,  -394,  -394,   357,  -394,  -394,   309,   193,   142,
    -394,  -394,  -394,  -394,   355,  -394,  -394,  -394,  -394,   223,
    -394,  -394,   454,   454,   350,   243,  -394,  -394,  -394,  -394,
     152,  -394,   363,   361,  -394,  -394,   366,  -394,   258,  -394,
     368,  -394,   409,   372,   369,  -394,  -394,     1,   152,   365,
     373,   383,   459,   152,   460,   345,   152,  -394,   192,   352,
    -394,   281,   626,   345,  -394,  -394,   377,  -394,  -394,   376,
     325,   321,  -394,   389,  -394,  -394,  -394,  -394,  -394,   -43,
     128,  -394,  -394,  -394,  -394,  -394,  -394,   385,  -394,   454,
     397,   454,    15,   512,  -394,  -394,  -394,  -394,   398,  -394,
     259,  -394,  -394,  -394,  -394,   395,   319,  -394,   413,   934,
    -394,   606,  -394,   402,   401,   325,   321,  -394,   418,  -394,
     454,   454,  -394,   374,   934,   345,  -394,   152,  -394,     1,
      48,     1,   -16,   425,    48,     1,   421,   314,   416,  -394,
     454,  -394,   287,  -394,   407,   334,  -394,   121,  1139,   345,
    -394,  -394,   261,   334,  -394,   454,   334,   152,  -394,   105,
     934,  -394,  -394,  -394,     1,   319,   260,   742,   410,   482,
     934,  -394,  -394,  -394,  -394,   345,   412,   414,   411,  -394,
    -394,   422,  -394,  -394,   742,  -394,  -394,   742,   742,   405,
     424,   948,   408,   152,  -394,  -394,   152,  -394,  -394,   344,
     374,  -394,   839,   934,  -394,  -394,   722,  -394,   419,  -394,
     428,   722,   722,   722,  -394,  -394,  -394,   533,  -394,  -394,
    -394,   127,  -394,  -394,   420,  -394,  -394,     1,    -8,  -394,
       1,  -394,  -394,   451,  -394,  -394,  -394,  -394,  -394,  -394,
     454,   337,  -394,  -394,  -394,  -394,  -394,  -394,  -394,   423,
     426,  -394,   427,   432,  -394,   191,  -394,  -394,  -394,  -394,
    -394,   510,  -394,  -394,  -394,    24,  -394,  -394,  -394,  -394,
    -394,   429,   321,  -394,  -394,  -394,   417,  -394,  -394,  -394,
      25,   289,  -394,  -394,  -394,  -394,   533,  -394,  -394,  -394,
    -394,   434,   321,  -394,  -394,  -394,  -394,  -394,  -394,  -394,
       1,  -394,   437,  -394,   438,   441,  -394,  -394,  -394,  -394,
      19,   374,   934,   435,   294,  -394,   345,   626,  -394,   454,
     436,  -394,  -394,   408,  -394,  -394,   606,  -394,  -394,  -394,
    -394,  -394,   533,  -394,   454,  -394,   454,   110,  -394,  -394,
     436,   454,  -394,  -394,    62,   295,  -394,  -394,  -394,  -394,
    -394,  -394,  -394,  -394,  -394,    62,    71,  -394,  -394,  -394,
      55,  -394,  -394,  -394
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   373,   374,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   377,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     212,     0,   213,   214,   215,   216,   217,   225,   218,   219,
     220,   221,   222,   223,   224,    28,    29,    33,    31,    32,
      36,   357,   357,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   357,   357,   357,     0,   366,     0,   133,     0,
     361,   370,     0,    45,    49,    51,    34,     0,    71,    70,
     359,   360,   151,   152,     0,   148,     0,   190,     0,     0,
       0,   204,   196,   200,     0,   203,   191,     0,     0,   192,
     195,   234,   234,   199,   141,     0,    74,     0,   232,   140,
      66,   206,   202,   142,   201,     0,    76,   368,   369,   367,
       0,     0,   151,   152,   134,   361,   361,   358,   372,   371,
     364,     0,    46,    47,     0,     0,     0,     0,     0,   205,
     198,   357,   197,     0,     0,     0,   194,   193,     0,   357,
       0,     0,   235,   236,   357,     0,   357,     0,     0,   136,
     238,   233,    68,    69,     0,     0,     0,     0,    64,   362,
     363,   290,   183,   291,   354,   355,   356,   184,   185,     0,
       0,     0,   174,   173,   175,   171,   165,   166,   168,   169,
     178,   179,   176,   177,   378,   379,   180,   357,   357,     0,
     106,   153,   159,   160,   155,   156,   158,   154,   211,     0,
     335,   337,     0,     0,   130,     0,    98,   101,   102,   138,
     357,   353,     0,   346,   347,   352,   349,   150,     0,   338,
       0,   281,     0,     0,    90,    91,    97,   331,   357,   151,
     152,     0,     0,   357,     0,     0,   357,   286,     0,     0,
     243,   171,     0,   232,   293,   289,     0,   240,   242,   244,
     247,   249,   251,   253,   255,   259,   260,   262,   263,     0,
     257,   258,   261,   241,   309,   311,   310,   321,   322,   375,
       0,   375,   357,     0,    75,    78,    77,   239,   173,    87,
       0,    81,    83,    84,    85,   378,     0,   365,     0,     0,
     264,     0,   278,     0,   265,   268,   270,   272,   274,   276,
       0,     0,   167,     0,     0,   164,   161,   357,   109,   331,
     331,   331,   164,   104,   331,   331,   120,     0,     0,   210,
       0,   149,     0,   342,     0,     0,   143,   357,     0,   232,
     100,   208,     0,     0,   207,     0,     0,   357,   144,   357,
       0,   333,    95,   332,   331,     0,     0,     0,     0,   314,
       0,   280,   292,   282,   283,     0,     0,     0,     0,   135,
     237,     0,   226,   227,     0,   228,   229,     0,     0,   317,
       0,     0,     0,   357,   376,   145,   357,    73,    72,     0,
       0,    67,     0,     0,    80,    79,     0,   279,     0,    63,
       0,     0,     0,     0,   181,   182,   188,   172,   186,   189,
     170,   331,   110,   117,     0,   116,   119,   331,   104,   105,
     331,   114,   115,     0,   103,   121,   107,   157,   336,   209,
       0,     0,   131,   132,   378,    99,   139,   137,   348,     0,
       0,   339,     0,     0,    96,   357,    92,   334,    94,   248,
     312,     0,   315,   296,   294,     0,   295,   297,   298,   323,
     256,   245,   250,   252,   254,   318,   319,   288,   284,   287,
       0,     0,   325,   138,   138,    65,    88,    82,    86,   269,
     277,   266,   271,   273,   275,   187,   118,   162,   163,   112,
     331,   111,     0,   343,     0,     0,   351,   350,   341,   340,
       0,     0,     0,     0,     0,   301,   230,     0,   320,     0,
     327,   329,   324,     0,   146,   147,     0,   113,   122,   344,
     345,    93,   313,   316,     0,   299,     0,   304,   231,   246,
     328,     0,   326,   267,     0,     0,   302,   307,   308,   306,
     303,   305,   330,   126,   127,     0,     0,   124,   128,   300,
       0,   123,   125,   129
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -394,  -394,   544,   245,  -394,  -394,   448,  -394,   545,  -394,
    -394,   534,  -394,  -394,  -394,   483,  -394,  -394,  -394,  -394,
    -394,   503,  -394,   471,  -394,  -394,  -394,   511,   141,  -394,
     -90,  -394,  -394,   378,  -394,   140,  -394,   380,    91,   188,
    -394,   201,   257,   122,  -394,   214,  -394,  -394,  -394,    -1,
    -173,  -154,   -32,  -394,  -394,  -101,  -167,  -394,   -72,   204,
    -394,   403,  -394,   217,  -153,   358,   359,  -394,  -220,  -164,
    -394,  -193,  -186,  -394,  -393,  -394,  -394,  -394,  -394,    -6,
     241,  -326,  -394,  -248,   446,  -139,  -261,  -394,  -394,  -394,
    -287,  -394,   177,   173,  -301,  -194,  -394,  -329,  -394,   151,
     153,  -313,  -394,  -394,   302,  -394,  -394,  -394,  -394,   172,
    -394,  -394,  -394,  -394,  -394,  -394,  -394,    30,    33,  -394,
    -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,  -394,
      47,    52,  -331,  -394,  -394,   232,  -394,   218,  -394,   134,
    -394,  -394,   225,  -161,  -394,   -94,   280,   -79,  -394,  -394,
    -394,   -39,   284,   -12,  -394,  -371
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     173,    65,    66,    67,    46,    47,    50,    51,   208,    87,
     293,    88,   145,   146,   330,   331,   430,   273,   274,   275,
     255,   256,   118,   460,   239,   240,   464,   465,   574,   586,
     587,   276,   107,   108,   294,   147,   277,   378,   379,   148,
     149,   150,   244,   245,   588,   360,   361,    89,   226,   295,
     353,   228,   229,   230,   447,   448,   151,   152,   153,   154,
     414,   417,   567,   199,   191,   200,   201,   296,   297,   298,
     299,   300,   301,   302,   303,   304,   343,   344,   345,   346,
     347,   348,   349,   305,   306,   307,   308,   309,   508,   310,
     231,   311,   312,   494,   496,   497,   498,   544,   545,   580,
     581,   313,   314,   541,   315,   421,   316,   317,   318,   511,
     512,   550,   392,   393,   249,   250,   268,   269,   372,   373,
     262,   263,   264,   232,   233,   109,   167,   110,   111,   160,
     170,     7,   423,   234,   235,   236
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   352,   192,   192,    52,   408,    20,   227,   164,   120,
     121,   333,   438,   342,   258,   144,    68,    91,   334,   144,
     442,    52,   265,   246,   561,    68,   155,   257,   453,   455,
     456,    53,   102,   461,   462,    15,    15,   516,    15,    16,
     322,    97,   390,    69,    92,   409,    91,    15,    53,   271,
      90,   117,    69,   168,   205,    15,    16,   227,   113,    68,
     112,   583,   327,   488,   169,   144,   156,   419,   583,   188,
     119,   202,   203,    92,   242,   243,   584,   583,   391,    90,
     457,   242,   243,   584,   420,   188,    69,   259,   459,   390,
     242,   243,   584,   380,   451,   259,   489,   189,    15,   190,
     259,   458,   190,   332,     1,     2,   157,   144,    98,   485,
     190,   394,    48,   194,   144,   190,    15,   504,   155,   437,
     526,     1,     2,   519,   546,   391,   529,   103,   104,   531,
     524,   477,    15,   577,   450,   543,   241,   247,   106,     9,
     389,   103,   104,   272,    17,   105,   401,   342,   562,   103,
     104,   549,   106,   248,   -26,    12,    15,    43,   156,   325,
     106,    22,   158,   196,   323,   251,   259,   197,   390,   260,
     487,   266,   204,   270,   454,   227,   159,   278,   585,   593,
     492,    24,   278,   272,   259,   585,   326,   578,   591,   472,
     227,   579,   335,   546,   585,   546,   442,   479,    21,   557,
     482,   403,    15,    15,   391,   359,   363,    49,     3,    33,
     258,   362,   356,   518,   473,   246,   254,   103,   104,    34,
     484,   265,   480,   257,    15,   483,   227,   573,   106,   272,
       1,     2,   254,   103,   104,    35,   227,    37,  -285,   333,
     371,   374,   342,   246,   106,   190,   334,   342,   342,   342,
      10,   399,   407,    10,   402,  -285,   254,   103,   104,   366,
     569,    36,   -89,   367,   103,   104,   493,    62,   106,   227,
      38,    15,    15,   214,   215,   106,   404,     1,     2,   242,
     243,    39,  -373,   259,    25,   535,  -373,    41,   144,    54,
     428,   175,  -374,   259,    26,   259,  -374,   434,     1,     2,
      42,   176,   254,   103,   104,   103,   104,   424,    55,   424,
      59,    60,   327,    94,   106,    27,   106,    28,    58,   327,
     165,   166,   563,    61,   435,   452,    29,   355,   356,   513,
      15,   332,   514,   237,   238,    95,     1,     2,   444,   445,
     369,   449,   144,    99,   370,    15,   214,   215,    15,   534,
     357,   219,   220,   100,   219,   220,   241,   247,   251,   161,
     376,   115,   342,   474,   377,   260,     1,     2,   242,   243,
     266,   474,   261,   270,   474,   384,   431,   278,   227,   385,
     432,   446,   116,   444,   445,    15,   358,   162,   163,   405,
     406,   259,   211,   212,   213,    15,   214,   215,   216,   217,
     218,   279,   280,   171,   469,   178,   552,   568,   470,   281,
     553,   565,   589,   592,   174,   566,   566,   592,   449,   177,
     335,   103,   104,   282,   283,   179,  -108,   415,   416,   284,
    -108,   180,   106,   412,   413,   242,   243,   222,   285,   527,
     528,   554,   555,   193,   193,   209,   210,   286,   181,   183,
     182,   184,   186,   287,   185,   223,   187,   206,   374,   474,
     207,   198,   288,   190,   252,    15,   175,   176,   319,   253,
     321,   337,   188,   278,   350,   375,   336,   351,   224,   354,
     381,   368,   382,   474,   383,   387,   386,   289,   397,   388,
     389,   395,   398,   400,   418,   290,   410,   411,   551,   396,
     291,   422,   292,   211,   212,   213,    15,   214,   215,   216,
     217,   218,   279,   280,   425,   429,  -191,   433,   436,   439,
     338,   459,   440,   443,   463,   471,   490,   491,   495,   449,
     500,   499,   505,   501,   506,   339,   510,   551,   520,   521,
     525,   532,   536,   542,   548,   537,   538,     8,   222,   285,
     547,   539,   474,   558,   474,   556,   564,   559,   286,   582,
     560,   172,   571,    23,   287,    40,   223,    96,   101,   114,
     515,    93,   517,   288,   320,   324,   540,   486,   475,   427,
     530,   466,   476,   188,   590,   467,   441,   267,   195,   224,
     503,   502,   522,   509,   575,   523,   364,   365,   289,   576,
     572,   570,   468,   481,   533,   426,   340,   478,     0,     0,
       0,   225,     0,   341,   211,   212,   213,    15,   214,   215,
     216,   217,   218,   279,   280,     0,     0,     0,     0,     0,
       0,   338,     0,     0,   211,   212,   213,    15,   214,   215,
     216,   217,   218,   279,   280,     0,   339,     0,     0,     0,
       0,   281,     0,     0,     0,     0,     0,     0,     0,   222,
     285,     0,     0,     0,     0,     0,     0,     0,     0,   286,
       0,     0,     0,     0,     0,   287,     0,   223,     0,   222,
     285,     0,     0,     0,   288,     0,     0,     0,     0,   286,
       0,     0,     0,     0,   188,   287,     0,   223,     0,     0,
     224,     0,     0,     0,   288,     0,     0,     0,     0,   289,
       0,     0,     0,     0,   188,     0,     0,     0,     0,     0,
     224,     0,   225,     0,   341,     0,     0,     0,     0,   289,
     211,   212,   213,    15,   214,   215,   216,   217,   218,   279,
     280,     0,   225,     0,   292,     0,     0,     0,     0,     0,
     211,   212,   213,    15,   214,   215,   216,   217,   218,   279,
     280,     0,   339,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   222,   285,     0,     0,     0,
       0,     0,     0,     0,     0,   286,     0,     0,     0,     0,
       0,   287,     0,   223,     0,   222,   285,     0,     0,     0,
     288,     0,     0,     0,     0,   286,     0,     0,     0,     0,
     188,   287,     0,   223,     0,     0,   224,     0,     0,     0,
     288,     0,     0,     0,     0,   289,     0,     0,     0,     0,
     188,     0,     0,     0,     0,     0,   224,     0,   225,     0,
     341,     0,     0,     0,     0,   289,     0,   211,   212,   213,
      15,   214,   215,   216,   217,   218,   279,   280,   225,     0,
     292,   124,     0,     0,     0,   125,     0,     0,     0,   126,
      70,   127,     0,   128,   129,     0,     0,     0,     0,     0,
       0,     0,     0,   130,     0,     0,     0,   131,     0,     0,
       0,   132,   222,     0,   133,    72,    73,    74,     0,     0,
       0,     0,     0,   134,     0,   135,    75,     0,     0,     0,
     328,    76,   137,    77,   138,     0,     0,     0,     0,     0,
       0,    78,     0,   139,   140,   141,   142,     0,     0,     0,
      79,     0,    80,   224,     0,     0,     0,    81,   143,    82,
      83,    84,   211,   212,   213,    15,   214,   215,   216,   217,
     218,   219,   220,     0,     0,   329,   211,   212,   213,    15,
     214,   215,   216,   217,   218,   219,   220,     0,     0,     0,
       0,     0,     0,     0,   221,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   222,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   222,     0,     0,     0,   223,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   507,     0,     0,   223,
     122,   123,     0,     0,     0,   124,     0,     0,   224,   125,
       0,     0,     0,   126,    70,   127,     0,   128,   129,     0,
       0,     0,   224,     0,     0,     0,     0,   130,     0,     0,
     225,   131,     0,     0,     0,   132,     0,     0,   133,    72,
      73,    74,     0,     0,   225,     0,     0,   134,     0,   135,
      75,     0,     0,    15,   136,    76,   137,    77,   138,     1,
       2,     0,     0,     0,     0,    78,     0,   139,   140,   141,
     142,     0,     0,    70,    79,     0,    80,     0,     0,     0,
       0,    81,   143,    82,    83,    84,     0,     0,    71,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    72,    73,
      74,     0,     0,     0,     0,     0,   106,     0,     0,    75,
       0,     0,     0,     0,    76,     0,    77,     0,     0,     0,
       0,     0,     0,     0,    78,     0,     0,     0,     0,     0,
       0,     0,     0,    79,     0,    80,   162,   163,     0,     0,
      81,   124,    82,    83,    84,   125,     0,     0,     0,   126,
      70,   127,     0,   128,   129,     0,     0,     0,     0,     0,
       0,     0,     0,   130,     0,     0,     0,   131,     0,     0,
       0,   132,     0,     0,   133,    72,    73,    74,     0,     0,
       0,     0,     0,   134,     0,   135,    75,     0,     0,     0,
     136,    76,   137,    77,   138,     0,     0,     0,     0,     0,
       0,    78,     0,   139,   140,   141,   142,     0,     0,     0,
      79,     0,    80,     0,     0,     0,     0,    81,   143,    82,
      83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   221,   141,   142,    43,   292,    18,   171,   109,   103,
     104,   204,   341,   207,   181,   105,    55,    56,   204,   109,
     346,    60,   183,   176,     5,    64,   105,   181,   359,   360,
     361,    43,     3,   364,   365,    11,    11,   430,    11,    12,
       3,    54,    41,    55,    56,   293,    85,    11,    60,   188,
      56,    36,    64,    49,   155,    11,    12,   221,    97,    98,
      92,     6,   201,   394,    60,   155,   105,   110,     6,    88,
     102,    15,    16,    85,    19,    20,    21,     6,    77,    85,
      96,    19,    20,    21,   127,    88,    98,   181,    96,    41,
      19,    20,    21,   260,   355,   189,   397,   116,    11,   118,
     194,   362,   118,   204,    17,    18,    27,   197,   121,     4,
     118,   278,    25,   116,   204,   118,    11,   418,   197,   339,
     451,    17,    18,   436,   495,    77,   457,   112,   113,   460,
     443,   379,    11,    23,   354,   111,   175,   176,   123,     0,
     121,   112,   113,    38,   117,   116,   285,   341,   541,   112,
     113,   126,   123,   117,    47,   116,    11,    50,   197,   198,
     123,   117,    83,   117,   196,   177,   260,   121,    41,   181,
     390,   183,   116,   185,   126,   339,    97,   189,   123,   124,
     400,   118,   194,    38,   278,   123,   198,    77,   117,   375,
     354,    81,   204,   564,   123,   566,   522,   383,    42,   530,
     386,     9,    11,    11,    77,   237,   238,   120,   104,    12,
     377,    18,    19,   433,   375,   368,   111,   112,   113,    65,
     387,   382,   383,   377,    11,   386,   390,   556,   123,    38,
      17,    18,   111,   112,   113,    92,   400,    61,   110,   432,
     252,   253,   436,   396,   123,   118,   432,   441,   442,   443,
       5,   283,   291,     8,   286,   127,   111,   112,   113,   117,
     547,    92,   117,   121,   112,   113,   405,    54,   123,   433,
      92,    11,    11,    12,    13,   123,   288,    17,    18,    19,
      20,     3,   117,   377,    18,   471,   121,   119,   378,    47,
     322,   126,   117,   387,    28,   389,   121,   336,    17,    18,
      29,   126,   111,   112,   113,   112,   113,   319,    62,   321,
     120,   121,   451,   117,   123,    49,   123,    51,   120,   458,
     112,   113,   542,   116,   336,   357,    60,    18,    19,   423,
      11,   432,   426,    19,    20,   120,    17,    18,   350,   351,
     117,   353,   432,   116,   121,    11,    12,    13,    11,    12,
      41,    17,    18,    18,    17,    18,   395,   396,   370,     3,
     117,   117,   556,   375,   121,   377,    17,    18,    19,    20,
     382,   383,   111,   385,   386,   117,   117,   389,   542,   121,
     121,     7,   114,   395,   396,    11,    77,    17,    18,    37,
      38,   485,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,     3,   117,    43,   117,   546,   121,    25,
     121,   117,   117,   586,   116,   121,   121,   590,   430,   116,
     432,   112,   113,    39,    40,    89,   117,   106,   107,    45,
     121,    89,   123,   108,   109,    19,    20,    53,    54,    19,
      20,   513,   514,   141,   142,   165,   166,    63,   116,   116,
      79,    76,    59,    69,   116,    71,    89,    12,   470,   471,
     116,   122,    78,   118,    33,    11,   126,   126,    76,   116,
      76,   124,    88,   485,   126,   125,   122,   126,    94,   122,
     117,   126,   121,   495,   118,    76,   118,   103,   105,   117,
     121,   126,    33,    33,   105,   111,   119,   121,   510,   126,
     116,   116,   118,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,   117,     3,   118,   122,   105,   117,
      25,    96,   121,   105,   103,   118,   116,    45,   116,   541,
     119,   117,   127,   111,   110,    40,   128,   549,   119,   111,
       7,    90,   119,    33,   127,   119,   119,     3,    53,    54,
     121,   119,   564,   116,   566,   121,   121,   119,    63,   571,
     119,   113,   126,    18,    69,    31,    71,    64,    85,    98,
     429,    60,   432,    78,   194,   197,   485,   389,   377,   322,
     458,   367,   378,    88,   585,   368,   345,   184,   142,    94,
     417,   414,   441,   421,   564,   442,   238,   238,   103,   566,
     553,   549,   370,   385,   470,   321,   111,   382,    -1,    -1,
      -1,   116,    -1,   118,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    -1,    -1,    -1,    -1,    -1,
      -1,    25,    -1,    -1,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    -1,    40,    -1,    -1,    -1,
      -1,    25,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,
      54,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    63,
      -1,    -1,    -1,    -1,    -1,    69,    -1,    71,    -1,    53,
      54,    -1,    -1,    -1,    78,    -1,    -1,    -1,    -1,    63,
      -1,    -1,    -1,    -1,    88,    69,    -1,    71,    -1,    -1,
      94,    -1,    -1,    -1,    78,    -1,    -1,    -1,    -1,   103,
      -1,    -1,    -1,    -1,    88,    -1,    -1,    -1,    -1,    -1,
      94,    -1,   116,    -1,   118,    -1,    -1,    -1,    -1,   103,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,   116,    -1,   118,    -1,    -1,    -1,    -1,    -1,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,    40,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    53,    54,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    63,    -1,    -1,    -1,    -1,
      -1,    69,    -1,    71,    -1,    53,    54,    -1,    -1,    -1,
      78,    -1,    -1,    -1,    -1,    63,    -1,    -1,    -1,    -1,
      88,    69,    -1,    71,    -1,    -1,    94,    -1,    -1,    -1,
      78,    -1,    -1,    -1,    -1,   103,    -1,    -1,    -1,    -1,
      88,    -1,    -1,    -1,    -1,    -1,    94,    -1,   116,    -1,
     118,    -1,    -1,    -1,    -1,   103,    -1,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,   116,    -1,
     118,    22,    -1,    -1,    -1,    26,    -1,    -1,    -1,    30,
      31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    44,    -1,    -1,    -1,    48,    -1,    -1,
      -1,    52,    53,    -1,    55,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    64,    -1,    66,    67,    -1,    -1,    -1,
      71,    72,    73,    74,    75,    -1,    -1,    -1,    -1,    -1,
      -1,    82,    -1,    84,    85,    86,    87,    -1,    -1,    -1,
      91,    -1,    93,    94,    -1,    -1,    -1,    98,    99,   100,
     101,   102,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,    -1,   116,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    40,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    53,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    53,    -1,    -1,    -1,    71,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,
      17,    18,    -1,    -1,    -1,    22,    -1,    -1,    94,    26,
      -1,    -1,    -1,    30,    31,    32,    -1,    34,    35,    -1,
      -1,    -1,    94,    -1,    -1,    -1,    -1,    44,    -1,    -1,
     116,    48,    -1,    -1,    -1,    52,    -1,    -1,    55,    56,
      57,    58,    -1,    -1,   116,    -1,    -1,    64,    -1,    66,
      67,    -1,    -1,    11,    71,    72,    73,    74,    75,    17,
      18,    -1,    -1,    -1,    -1,    82,    -1,    84,    85,    86,
      87,    -1,    -1,    31,    91,    -1,    93,    -1,    -1,    -1,
      -1,    98,    99,   100,   101,   102,    -1,    -1,    46,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    56,    57,
      58,    -1,    -1,    -1,    -1,    -1,   123,    -1,    -1,    67,
      -1,    -1,    -1,    -1,    72,    -1,    74,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    82,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    91,    -1,    93,    17,    18,    -1,    -1,
      98,    22,   100,   101,   102,    26,    -1,    -1,    -1,    30,
      31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    44,    -1,    -1,    -1,    48,    -1,    -1,
      -1,    52,    -1,    -1,    55,    56,    57,    58,    -1,    -1,
      -1,    -1,    -1,    64,    -1,    66,    67,    -1,    -1,    -1,
      71,    72,    73,    74,    75,    -1,    -1,    -1,    -1,    -1,
      -1,    82,    -1,    84,    85,    86,    87,    -1,    -1,    -1,
      91,    -1,    93,    -1,    -1,    -1,    -1,    98,    99,   100,
     101,   102
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   104,   130,   131,   132,   280,   131,     0,
     132,   133,   116,   134,   135,    11,    12,   117,   136,   137,
     282,    42,   117,   137,   118,    18,    28,    49,    51,    60,
     138,   139,   140,    12,    65,    92,    92,    61,    92,     3,
     140,   119,    29,    50,   141,   142,   153,   154,    25,   120,
     155,   156,   280,   282,    47,    62,   145,   146,   120,   120,
     121,   116,    54,   147,   148,   150,   151,   152,   280,   282,
      31,    46,    56,    57,    58,    67,    72,    74,    82,    91,
      93,    98,   100,   101,   102,   143,   144,   158,   160,   196,
     208,   280,   282,   156,   117,   120,   150,    54,   121,   116,
      18,   144,     3,   112,   113,   116,   123,   181,   182,   274,
     276,   277,   181,   280,   152,   117,   114,    36,   171,   181,
     274,   274,    17,    18,    22,    26,    30,    32,    34,    35,
      44,    48,    52,    55,    64,    66,    71,    73,    75,    84,
      85,    86,    87,    99,   159,   161,   162,   184,   188,   189,
     190,   205,   206,   207,   208,   276,   280,    27,    83,    97,
     278,     3,    17,    18,   184,   112,   113,   275,    49,    60,
     279,     3,   135,   149,   116,   126,   126,   116,    43,    89,
      89,   116,    79,   116,    76,   116,    59,    89,    88,   116,
     118,   213,   214,   233,   116,   213,   117,   121,   122,   212,
     214,   215,    15,    16,   116,   184,    12,   116,   157,   275,
     275,     8,     9,    10,    12,    13,    14,    15,    16,    17,
      18,    40,    53,    71,    94,   116,   197,   198,   200,   201,
     202,   239,   272,   273,   282,   283,   284,    19,    20,   173,
     174,   280,    19,    20,   191,   192,   193,   280,   117,   263,
     264,   282,    33,   116,   111,   169,   170,   180,   185,   274,
     282,   111,   269,   270,   271,   272,   282,   190,   265,   266,
     282,   214,    38,   166,   167,   168,   180,   185,   282,    17,
      18,    25,    39,    40,    45,    54,    63,    69,    78,   103,
     111,   116,   118,   159,   183,   198,   216,   217,   218,   219,
     220,   221,   222,   223,   224,   232,   233,   234,   235,   236,
     238,   240,   241,   250,   251,   253,   255,   256,   257,    76,
     166,    76,     3,   181,   162,   280,   282,   214,    71,   116,
     163,   164,   184,   200,   201,   282,   122,   124,    25,    40,
     111,   118,   224,   225,   226,   227,   228,   229,   230,   231,
     126,   126,   197,   199,   122,    18,    19,    41,    77,   181,
     194,   195,    18,   181,   194,   195,   117,   121,   126,   117,
     121,   282,   267,   268,   282,   125,   117,   121,   186,   187,
     185,   117,   121,   118,   117,   121,   118,    76,   117,   121,
      41,    77,   261,   262,   185,   126,   126,   105,    33,   181,
      33,   214,   181,     9,   282,    37,    38,   280,   219,   212,
     119,   121,   108,   109,   209,   106,   107,   210,   105,   110,
     127,   254,   116,   281,   282,   117,   281,   171,   181,     3,
     165,   117,   121,   122,   280,   282,   105,   197,   226,   117,
     121,   209,   210,   105,   282,   282,     7,   203,   204,   282,
     197,   215,   181,   261,   126,   261,   261,    96,   215,    96,
     172,   261,   261,   103,   175,   176,   174,   192,   264,   117,
     121,   118,   201,   272,   282,   170,   188,   212,   271,   201,
     272,   266,   201,   272,   185,     4,   168,   197,   261,   223,
     116,    45,   197,   214,   242,   116,   243,   244,   245,   117,
     119,   111,   221,   222,   223,   127,   110,    68,   237,   238,
     128,   258,   259,   274,   274,   157,   203,   164,   197,   230,
     119,   111,   228,   229,   230,     7,   261,    19,    20,   261,
     172,   261,    90,   268,    12,   201,   119,   119,   119,   119,
     167,   252,    33,   111,   246,   247,   284,   121,   127,   126,
     260,   282,   117,   121,   187,   187,   121,   261,   116,   119,
     119,     5,   203,   197,   121,   117,   121,   211,   214,   219,
     260,   126,   259,   226,   177,   246,   247,    23,    77,    81,
     248,   249,   282,     6,    21,   123,   178,   179,   193,   117,
     178,   117,   179,   124
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   129,   130,   130,   131,   131,   133,   132,   134,   134,
     135,   135,   136,   136,   137,   137,   137,   138,   138,   139,
     139,   140,   140,   140,   140,   140,   141,   141,   142,   143,
     143,   144,   144,   144,   144,   144,   144,   145,   145,   146,
     146,   147,   147,   148,   148,   149,   149,   150,   151,   151,
     152,   152,   152,   153,   153,   154,   154,   154,   155,   155,
     156,   156,   156,   157,   158,   158,   159,   159,   159,   159,
     160,   160,   160,   160,   161,   161,   162,   162,   162,   162,
     162,   163,   163,   164,   164,   164,   164,   165,   164,   166,
     166,   167,   167,   167,   168,   168,   168,   168,   169,   169,
     170,   170,   170,   171,   172,   172,   173,   173,   174,   174,
     174,   174,   174,   174,   174,   174,   174,   174,   174,   174,
     175,   175,   177,   176,   178,   178,   179,   179,   179,   179,
     180,   180,   180,   181,   182,   183,   184,   185,   186,   187,
     188,   188,   189,   189,   189,   189,   189,   189,   189,   189,
     189,   190,   190,   190,   190,   190,   191,   191,   192,   193,
     193,   194,   194,   194,   195,   196,   197,   197,   198,   198,
     198,   199,   198,   200,   200,   200,   200,   200,   200,   200,
     201,   201,   201,   202,   202,   202,   203,   203,   204,   204,
     205,   205,   205,   205,   205,   205,   205,   205,   205,   205,
     205,   205,   205,   206,   206,   206,   207,   207,   207,   207,
     207,   207,   208,   208,   208,   208,   208,   208,   208,   208,
     208,   208,   208,   208,   208,   208,   209,   209,   210,   210,
     211,   211,   212,   212,   213,   213,   213,   214,   215,   215,
     216,   216,   217,   218,   218,   218,   218,   219,   219,   220,
     220,   221,   221,   222,   222,   223,   223,   224,   224,   224,
     224,   224,   224,   224,   225,   225,   225,   225,   226,   226,
     227,   227,   228,   228,   229,   229,   230,   230,   231,   231,
     232,   233,   234,   234,   235,   236,   236,   237,   237,   238,
     239,   239,   240,   240,   241,   241,   242,   243,   243,   244,
     245,   246,   246,   247,   248,   248,   249,   249,   249,   250,
     250,   250,   252,   251,   253,   253,   253,   254,   254,   254,
     254,   255,   255,   256,   257,   258,   258,   259,   259,   260,
     260,   261,   261,   262,   262,   263,   263,   264,   265,   265,
     266,   266,   267,   267,   268,   268,   269,   270,   270,   271,
     271,   271,   271,   271,   272,   272,   273,   274,   274,   274,
     274,   275,   275,   275,   276,   277,   278,   278,   278,   278,
     279,   279,   279,   280,   280,   281,   281,   282,   283,   284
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
       4,     1,     3,     1,     1,     1,     3,     0,     3,     0,
       1,     1,     3,     5,     3,     2,     3,     1,     1,     3,
       2,     1,     1,     5,     0,     1,     1,     3,     1,     2,
       3,     4,     4,     5,     3,     3,     3,     3,     4,     3,
       0,     1,     0,     6,     1,     2,     1,     1,     1,     3,
       1,     3,     3,     1,     2,     2,     2,     3,     0,     2,
       1,     1,     1,     4,     4,     4,     6,     6,     1,     4,
       3,     1,     1,     3,     3,     3,     1,     3,     1,     1,
       1,     1,     3,     3,     1,     4,     1,     2,     1,     1,
       3,     0,     3,     1,     1,     1,     1,     1,     1,     1,
       1,     3,     3,     1,     1,     1,     1,     2,     1,     1,
       1,     1,     1,     2,     2,     1,     1,     2,     2,     1,
       1,     1,     1,     1,     1,     2,     1,     4,     4,     5,
       4,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     1,     0,     1,     0,     1,     1,     3,     1,     2,
       1,     1,     1,     1,     1,     3,     5,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     3,     5,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     3,     1,     2,
       2,     2,     2,     2,     3,     1,     1,     1,     1,     1,
       1,     1,     2,     1,     3,     3,     1,     1,     1,     3,
       5,     1,     3,     3,     0,     1,     1,     1,     1,     1,
       1,     1,     0,     5,     2,     3,     5,     1,     2,     2,
       3,     1,     1,     3,     4,     1,     3,     2,     3,     1,
       3,     0,     1,     1,     2,     1,     3,     1,     1,     3,
       4,     4,     1,     3,     4,     4,     1,     1,     3,     1,
       4,     4,     1,     1,     1,     1,     1,     0,     2,     2,
       2,     0,     2,     2,     2,     4,     0,     1,     1,     1,
       0,     1,     1,     1,     1,     0,     1,     1,     1,     1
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
#line 305 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 1860 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 308 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 1866 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 306 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1872 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 306 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1878 "asn1p_y.c"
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
#line 462 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2150 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 465 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2158 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 471 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2168 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 476 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2177 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 493 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2183 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 498 "asn1p_y.y"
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
#line 2206 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 523 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2212 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 524 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2218 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 528 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2226 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 531 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2234 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 537 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2245 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 543 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2256 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 552 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2265 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 556 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2274 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 560 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2283 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 570 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2289 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 571 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2297 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 580 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2305 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 583 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2313 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 592 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2321 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 595 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2329 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 598 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2337 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 601 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2345 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 605 "asn1p_y.y"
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
#line 2367 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 628 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2373 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 629 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2381 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 638 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2396 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 651 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2404 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 654 "asn1p_y.y"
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
#line 2419 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 671 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2431 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 678 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2443 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 692 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2455 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 699 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2466 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 705 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2479 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 717 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2489 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 730 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2495 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 734 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2507 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 744 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2515 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 750 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2521 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 754 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2531 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 759 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2540 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 766 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2546 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 767 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2559 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 778 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2572 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 789 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2582 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 794 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2591 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 801 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2602 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 807 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2613 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 813 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2624 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 823 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2630 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 824 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2644 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 836 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2652 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 839 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2660 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 842 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2670 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 850 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2680 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 855 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2689 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 862 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2700 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 868 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2711 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 874 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2722 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 883 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2728 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 886 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2740 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 893 "asn1p_y.y"
                                                                           {
		/* X.680 16.8: the value set is a subtype constraint on Type. */
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->_mark |= TM_VALUESET_TEMPLATE;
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
#line 2761 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 922 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2773 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 932 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2786 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 940 "asn1p_y.y"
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
#line 2817 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 966 "asn1p_y.y"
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
#line 2843 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 999 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2854 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1005 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2865 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1021 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2875 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1027 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2885 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1035 "asn1p_y.y"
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
#line 2901 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1046 "asn1p_y.y"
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
#line 2916 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1059 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2926 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1064 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2936 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1069 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2946 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1074 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2957 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1080 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2968 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1089 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2978 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1094 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 2987 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: SimpleValue  */
#line 1102 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3000 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: DefinedValue  */
#line 1110 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3013 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: Identifier ':' Value  */
#line 1118 "asn1p_y.y"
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
#line 3032 "asn1p_y.c"
    break;

  case 87: /* $@2: %empty  */
#line 1132 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3038 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: '{' $@2 Opaque  */
#line 1132 "asn1p_y.y"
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
#line 3054 "asn1p_y.c"
    break;

  case 89: /* optComponentTypeLists: %empty  */
#line 1160 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3060 "asn1p_y.c"
    break;

  case 90: /* optComponentTypeLists: ComponentTypeLists  */
#line 1161 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3066 "asn1p_y.c"
    break;

  case 91: /* ComponentTypeLists: ComponentType  */
#line 1164 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3076 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1169 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3085 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1173 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3097 "asn1p_y.c"
    break;

  case 94: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1183 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3109 "asn1p_y.c"
    break;

  case 95: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1190 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3120 "asn1p_y.c"
    break;

  case 96: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1196 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3132 "asn1p_y.c"
    break;

  case 97: /* ComponentType: ExtensionAndException  */
#line 1203 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3140 "asn1p_y.c"
    break;

  case 98: /* AlternativeTypeLists: AlternativeType  */
#line 1209 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3150 "asn1p_y.c"
    break;

  case 99: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1214 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3159 "asn1p_y.c"
    break;

  case 100: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1221 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3169 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: ExtensionAndException  */
#line 1226 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3177 "asn1p_y.c"
    break;

  case 102: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1229 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3186 "asn1p_y.c"
    break;

  case 103: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1236 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3198 "asn1p_y.c"
    break;

  case 104: /* optUNIQUE: %empty  */
#line 1246 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3204 "asn1p_y.c"
    break;

  case 105: /* optUNIQUE: TOK_UNIQUE  */
#line 1247 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3210 "asn1p_y.c"
    break;

  case 106: /* FieldSpec: ClassField  */
#line 1251 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3222 "asn1p_y.c"
    break;

  case 107: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1258 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3231 "asn1p_y.c"
    break;

  case 108: /* ClassField: TOK_typefieldreference  */
#line 1268 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3245 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1277 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3259 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1287 "asn1p_y.y"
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
#line 3274 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1299 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3288 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1314 "asn1p_y.y"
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
#line 3313 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1339 "asn1p_y.y"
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
#line 3339 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1362 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3352 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1372 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3366 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1383 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3379 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1393 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3393 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1404 "asn1p_y.y"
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
#line 3418 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1426 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3432 "asn1p_y.c"
    break;

  case 120: /* optWithSyntax: %empty  */
#line 1438 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3438 "asn1p_y.c"
    break;

  case 121: /* optWithSyntax: WithSyntax  */
#line 1439 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3446 "asn1p_y.c"
    break;

  case 122: /* $@3: %empty  */
#line 1446 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3452 "asn1p_y.c"
    break;

  case 123: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1448 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3460 "asn1p_y.c"
    break;

  case 124: /* WithSyntaxList: WithSyntaxToken  */
#line 1454 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3469 "asn1p_y.c"
    break;

  case 125: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1458 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3478 "asn1p_y.c"
    break;

  case 126: /* WithSyntaxToken: TOK_whitespace  */
#line 1465 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3487 "asn1p_y.c"
    break;

  case 127: /* WithSyntaxToken: TOK_Literal  */
#line 1469 "asn1p_y.y"
                      {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3495 "asn1p_y.c"
    break;

  case 128: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1472 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3504 "asn1p_y.c"
    break;

  case 129: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1476 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3512 "asn1p_y.c"
    break;

  case 130: /* ExtensionAndException: "..."  */
#line 1482 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3525 "asn1p_y.c"
    break;

  case 131: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1490 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3539 "asn1p_y.c"
    break;

  case 132: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1499 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3553 "asn1p_y.c"
    break;

  case 134: /* TaggedType: optTag UntaggedType  */
#line 1513 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3564 "asn1p_y.c"
    break;

  case 135: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1522 "asn1p_y.y"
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
#line 3588 "asn1p_y.c"
    break;

  case 136: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1544 "asn1p_y.y"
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
#line 3612 "asn1p_y.c"
    break;

  case 137: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1566 "asn1p_y.y"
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
#line 3639 "asn1p_y.c"
    break;

  case 138: /* NSTD_IndirectMarker: %empty  */
#line 1591 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3648 "asn1p_y.c"
    break;

  case 139: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1598 "asn1p_y.y"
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
#line 3669 "asn1p_y.c"
    break;

  case 143: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1622 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3680 "asn1p_y.c"
    break;

  case 144: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1628 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3691 "asn1p_y.c"
    break;

  case 145: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1634 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3702 "asn1p_y.c"
    break;

  case 146: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1640 "asn1p_y.y"
                                                                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3719 "asn1p_y.c"
    break;

  case 147: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1652 "asn1p_y.y"
                                                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-4].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3736 "asn1p_y.c"
    break;

  case 148: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1664 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3747 "asn1p_y.c"
    break;

  case 149: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1670 "asn1p_y.y"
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
#line 3764 "asn1p_y.c"
    break;

  case 150: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1682 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3776 "asn1p_y.c"
    break;

  case 151: /* ComplexTypeReference: TOK_typereference  */
#line 1697 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3789 "asn1p_y.c"
    break;

  case 152: /* ComplexTypeReference: TOK_capitalreference  */
#line 1705 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3802 "asn1p_y.c"
    break;

  case 153: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1713 "asn1p_y.y"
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
#line 3818 "asn1p_y.c"
    break;

  case 154: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1724 "asn1p_y.y"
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
#line 3834 "asn1p_y.c"
    break;

  case 155: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1735 "asn1p_y.y"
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
#line 3858 "asn1p_y.c"
    break;

  case 156: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1757 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3871 "asn1p_y.c"
    break;

  case 157: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1765 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3883 "asn1p_y.c"
    break;

  case 159: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1778 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3892 "asn1p_y.c"
    break;

  case 160: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1783 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3901 "asn1p_y.c"
    break;

  case 161: /* FieldName: TOK_typefieldreference  */
#line 1792 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3911 "asn1p_y.c"
    break;

  case 162: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1797 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3921 "asn1p_y.c"
    break;

  case 163: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1802 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3931 "asn1p_y.c"
    break;

  case 164: /* DefinedObjectClass: TOK_capitalreference  */
#line 1810 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3941 "asn1p_y.c"
    break;

  case 165: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1833 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3953 "asn1p_y.c"
    break;

  case 167: /* Value: TOK_CONTAINING Value  */
#line 1844 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 3964 "asn1p_y.c"
    break;

  case 170: /* NonContainingValue: Identifier ':' Value  */
#line 1855 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 3977 "asn1p_y.c"
    break;

  case 171: /* $@4: %empty  */
#line 1863 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3983 "asn1p_y.c"
    break;

  case 172: /* NonContainingValue: '{' $@4 Opaque  */
#line 1863 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 3993 "asn1p_y.c"
    break;

  case 173: /* SimpleValue: TOK_NULL  */
#line 1871 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4003 "asn1p_y.c"
    break;

  case 174: /* SimpleValue: TOK_FALSE  */
#line 1876 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4013 "asn1p_y.c"
    break;

  case 175: /* SimpleValue: TOK_TRUE  */
#line 1881 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4023 "asn1p_y.c"
    break;

  case 181: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 1900 "asn1p_y.y"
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
#line 4042 "asn1p_y.c"
    break;

  case 182: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 1914 "asn1p_y.y"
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
#line 4061 "asn1p_y.c"
    break;

  case 183: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 1932 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
	}
#line 4070 "asn1p_y.c"
    break;

  case 184: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 1936 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4080 "asn1p_y.c"
    break;

  case 185: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 1941 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4090 "asn1p_y.c"
    break;

  case 186: /* Opaque: OpaqueFirstToken  */
#line 1949 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 4104 "asn1p_y.c"
    break;

  case 187: /* Opaque: Opaque TOK_opaque  */
#line 1958 "asn1p_y.y"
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
#line 4121 "asn1p_y.c"
    break;

  case 189: /* OpaqueFirstToken: Identifier  */
#line 1974 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4130 "asn1p_y.c"
    break;

  case 190: /* BasicTypeId: TOK_BOOLEAN  */
#line 1980 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4136 "asn1p_y.c"
    break;

  case 191: /* BasicTypeId: TOK_NULL  */
#line 1981 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4142 "asn1p_y.c"
    break;

  case 192: /* BasicTypeId: TOK_REAL  */
#line 1982 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4148 "asn1p_y.c"
    break;

  case 193: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 1983 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4154 "asn1p_y.c"
    break;

  case 194: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 1984 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4160 "asn1p_y.c"
    break;

  case 195: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 1985 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4166 "asn1p_y.c"
    break;

  case 196: /* BasicTypeId: TOK_EXTERNAL  */
#line 1986 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4172 "asn1p_y.c"
    break;

  case 197: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 1987 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4178 "asn1p_y.c"
    break;

  case 198: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 1988 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4184 "asn1p_y.c"
    break;

  case 199: /* BasicTypeId: TOK_UTCTime  */
#line 1989 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4190 "asn1p_y.c"
    break;

  case 200: /* BasicTypeId: TOK_GeneralizedTime  */
#line 1990 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4196 "asn1p_y.c"
    break;

  case 203: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 1999 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4202 "asn1p_y.c"
    break;

  case 204: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2000 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4208 "asn1p_y.c"
    break;

  case 205: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2001 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4214 "asn1p_y.c"
    break;

  case 206: /* BuiltinType: BasicTypeId  */
#line 2005 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4225 "asn1p_y.c"
    break;

  case 207: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2011 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4235 "asn1p_y.c"
    break;

  case 208: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2016 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4245 "asn1p_y.c"
    break;

  case 209: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2021 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4255 "asn1p_y.c"
    break;

  case 210: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2026 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4265 "asn1p_y.c"
    break;

  case 211: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2031 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4276 "asn1p_y.c"
    break;

  case 212: /* BasicString: TOK_BMPString  */
#line 2040 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4282 "asn1p_y.c"
    break;

  case 213: /* BasicString: TOK_GeneralString  */
#line 2041 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4291 "asn1p_y.c"
    break;

  case 214: /* BasicString: TOK_GraphicString  */
#line 2045 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4300 "asn1p_y.c"
    break;

  case 215: /* BasicString: TOK_IA5String  */
#line 2049 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4306 "asn1p_y.c"
    break;

  case 216: /* BasicString: TOK_ISO646String  */
#line 2050 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4312 "asn1p_y.c"
    break;

  case 217: /* BasicString: TOK_NumericString  */
#line 2051 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4318 "asn1p_y.c"
    break;

  case 218: /* BasicString: TOK_PrintableString  */
#line 2052 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4324 "asn1p_y.c"
    break;

  case 219: /* BasicString: TOK_T61String  */
#line 2053 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4333 "asn1p_y.c"
    break;

  case 220: /* BasicString: TOK_TeletexString  */
#line 2057 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4339 "asn1p_y.c"
    break;

  case 221: /* BasicString: TOK_UniversalString  */
#line 2058 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4345 "asn1p_y.c"
    break;

  case 222: /* BasicString: TOK_UTF8String  */
#line 2059 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4351 "asn1p_y.c"
    break;

  case 223: /* BasicString: TOK_VideotexString  */
#line 2060 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4360 "asn1p_y.c"
    break;

  case 224: /* BasicString: TOK_VisibleString  */
#line 2064 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4366 "asn1p_y.c"
    break;

  case 225: /* BasicString: TOK_ObjectDescriptor  */
#line 2065 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4372 "asn1p_y.c"
    break;

  case 230: /* optConstraint: %empty  */
#line 2077 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4378 "asn1p_y.c"
    break;

  case 232: /* optManyConstraints: %empty  */
#line 2082 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4384 "asn1p_y.c"
    break;

  case 234: /* optSizeOrConstraint: %empty  */
#line 2087 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4390 "asn1p_y.c"
    break;

  case 236: /* optSizeOrConstraint: SizeConstraint  */
#line 2089 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4398 "asn1p_y.c"
    break;

  case 237: /* Constraint: '(' ConstraintSpec ')'  */
#line 2095 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4406 "asn1p_y.c"
    break;

  case 239: /* ManyConstraints: ManyConstraints Constraint  */
#line 2102 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4418 "asn1p_y.c"
    break;

  case 243: /* ElementSetSpecs: "..."  */
#line 2116 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4427 "asn1p_y.c"
    break;

  case 245: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2121 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4438 "asn1p_y.c"
    break;

  case 246: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2127 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4451 "asn1p_y.c"
    break;

  case 248: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2139 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4459 "asn1p_y.c"
    break;

  case 250: /* Unions: Unions UnionMark Intersections  */
#line 2146 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4467 "asn1p_y.c"
    break;

  case 252: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2153 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4475 "asn1p_y.c"
    break;

  case 254: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2161 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4483 "asn1p_y.c"
    break;

  case 256: /* Elements: '(' ElementSetSpec ')'  */
#line 2168 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4496 "asn1p_y.c"
    break;

  case 257: /* SubtypeElements: SingleValue  */
#line 2179 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4507 "asn1p_y.c"
    break;

  case 258: /* SubtypeElements: ContainedSubtype  */
#line 2185 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4518 "asn1p_y.c"
    break;

  case 264: /* VSElementSetSpecs: "..."  */
#line 2200 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4527 "asn1p_y.c"
    break;

  case 266: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2205 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4538 "asn1p_y.c"
    break;

  case 267: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2211 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 4551 "asn1p_y.c"
    break;

  case 269: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2223 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4559 "asn1p_y.c"
    break;

  case 271: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2230 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4567 "asn1p_y.c"
    break;

  case 273: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2237 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4575 "asn1p_y.c"
    break;

  case 275: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2244 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4583 "asn1p_y.c"
    break;

  case 277: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2251 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 4596 "asn1p_y.c"
    break;

  case 279: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2263 "asn1p_y.y"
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
#line 4611 "asn1p_y.c"
    break;

  case 280: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2277 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4619 "asn1p_y.c"
    break;

  case 281: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2282 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4627 "asn1p_y.c"
    break;

  case 282: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2287 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4637 "asn1p_y.c"
    break;

  case 283: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2292 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4651 "asn1p_y.c"
    break;

  case 284: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2304 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4663 "asn1p_y.c"
    break;

  case 286: /* LowerEndValue: TOK_MIN  */
#line 2314 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4672 "asn1p_y.c"
    break;

  case 288: /* UpperEndValue: TOK_MAX  */
#line 2321 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4681 "asn1p_y.c"
    break;

  case 290: /* BitStringValue: TOK_bstring  */
#line 2329 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4691 "asn1p_y.c"
    break;

  case 291: /* BitStringValue: TOK_hstring  */
#line 2334 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4701 "asn1p_y.c"
    break;

  case 292: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2342 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4711 "asn1p_y.c"
    break;

  case 293: /* ContainedSubtype: DefinedUntaggedType  */
#line 2348 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4721 "asn1p_y.c"
    break;

  case 294: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2360 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4729 "asn1p_y.c"
    break;

  case 295: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2363 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4739 "asn1p_y.c"
    break;

  case 299: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2371 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4745 "asn1p_y.c"
    break;

  case 300: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2373 "asn1p_y.y"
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
#line 4762 "asn1p_y.c"
    break;

  case 301: /* TypeConstraints: NamedConstraint  */
#line 2386 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4772 "asn1p_y.c"
    break;

  case 302: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2391 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4781 "asn1p_y.c"
    break;

  case 303: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2397 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4794 "asn1p_y.c"
    break;

  case 304: /* optPresenceConstraint: %empty  */
#line 2411 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4800 "asn1p_y.c"
    break;

  case 305: /* optPresenceConstraint: PresenceConstraint  */
#line 2412 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4806 "asn1p_y.c"
    break;

  case 306: /* PresenceConstraint: TOK_PRESENT  */
#line 2416 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4814 "asn1p_y.c"
    break;

  case 307: /* PresenceConstraint: TOK_ABSENT  */
#line 2419 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4822 "asn1p_y.c"
    break;

  case 308: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2422 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4830 "asn1p_y.c"
    break;

  case 312: /* $@5: %empty  */
#line 2437 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 4836 "asn1p_y.c"
    break;

  case 313: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2437 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 4849 "asn1p_y.c"
    break;

  case 314: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2448 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 4862 "asn1p_y.c"
    break;

  case 315: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2456 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4873 "asn1p_y.c"
    break;

  case 316: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2462 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 4887 "asn1p_y.c"
    break;

  case 317: /* ConstraintRangeSpec: ".."  */
#line 2474 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 4893 "asn1p_y.c"
    break;

  case 318: /* ConstraintRangeSpec: ".." '<'  */
#line 2475 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 4899 "asn1p_y.c"
    break;

  case 319: /* ConstraintRangeSpec: '<' ".."  */
#line 2476 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 4905 "asn1p_y.c"
    break;

  case 320: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2477 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 4911 "asn1p_y.c"
    break;

  case 321: /* TableConstraint: SimpleTableConstraint  */
#line 2480 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4919 "asn1p_y.c"
    break;

  case 322: /* TableConstraint: ComponentRelationConstraint  */
#line 2483 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4927 "asn1p_y.c"
    break;

  case 323: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2492 "asn1p_y.y"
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
#line 4945 "asn1p_y.c"
    break;

  case 324: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2508 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 4953 "asn1p_y.c"
    break;

  case 325: /* AtNotationList: AtNotationElement  */
#line 2514 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 4964 "asn1p_y.c"
    break;

  case 326: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2520 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4977 "asn1p_y.c"
    break;

  case 327: /* AtNotationElement: '@' ComponentIdList  */
#line 2534 "asn1p_y.y"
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
#line 4993 "asn1p_y.c"
    break;

  case 328: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2545 "asn1p_y.y"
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
#line 5010 "asn1p_y.c"
    break;

  case 329: /* ComponentIdList: Identifier  */
#line 2561 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5018 "asn1p_y.c"
    break;

  case 330: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2564 "asn1p_y.y"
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
#line 5034 "asn1p_y.c"
    break;

  case 331: /* optMarker: %empty  */
#line 2584 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5043 "asn1p_y.c"
    break;

  case 332: /* optMarker: Marker  */
#line 2588 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5049 "asn1p_y.c"
    break;

  case 333: /* Marker: TOK_OPTIONAL  */
#line 2592 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5058 "asn1p_y.c"
    break;

  case 334: /* Marker: TOK_DEFAULT Value  */
#line 2596 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5067 "asn1p_y.c"
    break;

  case 335: /* IdentifierList: IdentifierElement  */
#line 2603 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5077 "asn1p_y.c"
    break;

  case 336: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2608 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5086 "asn1p_y.c"
    break;

  case 337: /* IdentifierElement: Identifier  */
#line 2614 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5098 "asn1p_y.c"
    break;

  case 338: /* NamedNumberList: NamedNumber  */
#line 2623 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5108 "asn1p_y.c"
    break;

  case 339: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2628 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5117 "asn1p_y.c"
    break;

  case 340: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2635 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5130 "asn1p_y.c"
    break;

  case 341: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2643 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5143 "asn1p_y.c"
    break;

  case 342: /* NamedBitList: NamedBit  */
#line 2653 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5153 "asn1p_y.c"
    break;

  case 343: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2658 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5162 "asn1p_y.c"
    break;

  case 344: /* NamedBit: Identifier '(' "number" ')'  */
#line 2665 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5175 "asn1p_y.c"
    break;

  case 345: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2673 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5188 "asn1p_y.c"
    break;

  case 346: /* Enumerations: UniverationList  */
#line 2683 "asn1p_y.y"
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
#line 5206 "asn1p_y.c"
    break;

  case 347: /* UniverationList: UniverationElement  */
#line 2698 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5216 "asn1p_y.c"
    break;

  case 348: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2703 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5225 "asn1p_y.c"
    break;

  case 349: /* UniverationElement: Identifier  */
#line 2710 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5237 "asn1p_y.c"
    break;

  case 350: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2717 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5250 "asn1p_y.c"
    break;

  case 351: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2725 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5263 "asn1p_y.c"
    break;

  case 352: /* UniverationElement: SignedNumber  */
#line 2733 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5275 "asn1p_y.c"
    break;

  case 353: /* UniverationElement: "..."  */
#line 2740 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5288 "asn1p_y.c"
    break;

  case 354: /* SignedNumber: "number"  */
#line 2751 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5297 "asn1p_y.c"
    break;

  case 355: /* SignedNumber: "negative number"  */
#line 2755 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5306 "asn1p_y.c"
    break;

  case 356: /* RealValue: TOK_realnumber  */
#line 2762 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5315 "asn1p_y.c"
    break;

  case 357: /* optTag: %empty  */
#line 2793 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5321 "asn1p_y.c"
    break;

  case 358: /* optTag: Tag optJerInstructions  */
#line 2794 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5330 "asn1p_y.c"
    break;

  case 359: /* optTag: TOK_jer_base64 optTag  */
#line 2798 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5340 "asn1p_y.c"
    break;

  case 360: /* optTag: TOK_jer_instruction optTag  */
#line 2803 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5350 "asn1p_y.c"
    break;

  case 361: /* optJerInstructions: %empty  */
#line 2811 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5356 "asn1p_y.c"
    break;

  case 362: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 2812 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5366 "asn1p_y.c"
    break;

  case 363: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 2817 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5376 "asn1p_y.c"
    break;

  case 364: /* Tag: TagTypeValue TagPlicit  */
#line 2825 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5385 "asn1p_y.c"
    break;

  case 365: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2832 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5394 "asn1p_y.c"
    break;

  case 366: /* TagClass: %empty  */
#line 2838 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5400 "asn1p_y.c"
    break;

  case 367: /* TagClass: TOK_UNIVERSAL  */
#line 2839 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5406 "asn1p_y.c"
    break;

  case 368: /* TagClass: TOK_APPLICATION  */
#line 2840 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5412 "asn1p_y.c"
    break;

  case 369: /* TagClass: TOK_PRIVATE  */
#line 2841 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5418 "asn1p_y.c"
    break;

  case 370: /* TagPlicit: %empty  */
#line 2845 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5424 "asn1p_y.c"
    break;

  case 371: /* TagPlicit: TOK_IMPLICIT  */
#line 2846 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5430 "asn1p_y.c"
    break;

  case 372: /* TagPlicit: TOK_EXPLICIT  */
#line 2847 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5436 "asn1p_y.c"
    break;

  case 373: /* TypeRefName: TOK_typereference  */
#line 2851 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5445 "asn1p_y.c"
    break;

  case 374: /* TypeRefName: TOK_capitalreference  */
#line 2855 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5454 "asn1p_y.c"
    break;

  case 375: /* optIdentifier: %empty  */
#line 2863 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5460 "asn1p_y.c"
    break;

  case 376: /* optIdentifier: Identifier  */
#line 2864 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5468 "asn1p_y.c"
    break;

  case 377: /* Identifier: "identifier"  */
#line 2870 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5477 "asn1p_y.c"
    break;

  case 378: /* IdentifierAsReference: Identifier  */
#line 2877 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5487 "asn1p_y.c"
    break;

  case 379: /* IdentifierAsValue: IdentifierAsReference  */
#line 2884 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5495 "asn1p_y.c"
    break;


#line 5499 "asn1p_y.c"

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

#line 2888 "asn1p_y.y"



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


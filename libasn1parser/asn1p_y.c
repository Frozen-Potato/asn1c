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
static int wsyntx_reserved_word(const char *word);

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


#line 211 "asn1p_y.c"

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
  YYSYMBOL_129_ = 129,                     /* '['  */
  YYSYMBOL_130_ = 130,                     /* ']'  */
  YYSYMBOL_131_ = 131,                     /* '!'  */
  YYSYMBOL_132_ = 132,                     /* '.'  */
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
  YYSYMBOL_ComponentType = 174,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 175,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 176,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 177,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 178,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 179,                /* FieldSpec  */
  YYSYMBOL_ClassField = 180,               /* ClassField  */
  YYSYMBOL_optWithSyntax = 181,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 182,               /* WithSyntax  */
  YYSYMBOL_183_3 = 183,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 184,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 185,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 186,    /* ExtensionAndException  */
  YYSYMBOL_Type = 187,                     /* Type  */
  YYSYMBOL_TaggedType = 188,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 189,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 190,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 191,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 192,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 193, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 194,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 195,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 196,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 197, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 198, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 199,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 200,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 201,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 202,          /* ValueAssignment  */
  YYSYMBOL_Value = 203,                    /* Value  */
  YYSYMBOL_NonContainingValue = 204,       /* NonContainingValue  */
  YYSYMBOL_205_4 = 205,                    /* $@4  */
  YYSYMBOL_SimpleValue = 206,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 207,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 208, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 209,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 210,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 211,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 212, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 213,              /* BuiltinType  */
  YYSYMBOL_BasicString = 214,              /* BasicString  */
  YYSYMBOL_UnionMark = 215,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 216,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 217,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 218,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 219,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 220,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 221,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 222,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 223,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 224,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 225,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 226,                   /* Unions  */
  YYSYMBOL_Intersections = 227,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 228,     /* IntersectionElements  */
  YYSYMBOL_Elements = 229,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 230,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 231,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 232,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 233,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 234,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 235,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 236,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 237,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 238,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 239,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 240,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 241,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 242,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 243,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 244,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 245,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 246,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 247,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 248,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 249,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 250,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 251,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 252,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 253,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 254,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 255,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 256,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 257,    /* UserDefinedConstraint  */
  YYSYMBOL_258_5 = 258,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 259,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 260,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 261,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 262,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 263, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 264,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 265,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 266,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 267,                /* optMarker  */
  YYSYMBOL_Marker = 268,                   /* Marker  */
  YYSYMBOL_IdentifierList = 269,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 270,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 271,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 272,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 273,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 274,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 275,             /* Enumerations  */
  YYSYMBOL_UniverationList = 276,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 277,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 278,             /* SignedNumber  */
  YYSYMBOL_RealValue = 279,                /* RealValue  */
  YYSYMBOL_optTag = 280,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 281,       /* optJerInstructions  */
  YYSYMBOL_Tag = 282,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 283,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 284,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 285,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 286,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 287,            /* optIdentifier  */
  YYSYMBOL_Identifier = 288,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 289,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 290         /* IdentifierAsValue  */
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
#define YYLAST   1322

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  135
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  156
/* YYNRULES -- Number of rules.  */
#define YYNRULES  390
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  616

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
       2,     2,     2,   131,     2,     2,     2,     2,     2,     2,
     124,   125,     2,     2,   127,     2,   132,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   128,   126,
     133,     2,     2,     2,   134,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   129,     2,   130,   112,     2,     2,     2,     2,     2,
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
       0,   470,   470,   473,   479,   484,   501,   501,   531,   532,
     536,   539,   545,   551,   560,   564,   568,   578,   579,   588,
     591,   600,   603,   606,   609,   613,   636,   637,   646,   659,
     662,   679,   686,   700,   707,   713,   725,   738,   739,   742,
     752,   758,   759,   762,   767,   774,   775,   786,   797,   802,
     809,   815,   821,   831,   832,   844,   847,   850,   858,   863,
     870,   876,   882,   891,   894,   901,   930,   940,   948,   974,
    1007,  1013,  1029,  1035,  1043,  1054,  1067,  1072,  1077,  1082,
    1088,  1097,  1102,  1109,  1110,  1116,  1124,  1132,  1146,  1146,
    1174,  1175,  1178,  1183,  1187,  1197,  1204,  1210,  1217,  1223,
    1228,  1235,  1240,  1243,  1250,  1260,  1261,  1265,  1272,  1282,
    1291,  1301,  1313,  1328,  1353,  1376,  1386,  1397,  1407,  1418,
    1440,  1452,  1453,  1460,  1459,  1468,  1472,  1479,  1483,  1492,
    1496,  1502,  1510,  1519,  1530,  1533,  1542,  1564,  1586,  1611,
    1618,  1637,  1638,  1641,  1642,  1648,  1654,  1660,  1672,  1684,
    1690,  1702,  1717,  1725,  1733,  1744,  1755,  1777,  1785,  1794,
    1798,  1803,  1812,  1817,  1822,  1830,  1853,  1861,  1872,  1873,
    1882,  1883,  1884,  1892,  1892,  1900,  1905,  1910,  1915,  1916,
    1917,  1918,  1922,  1924,  1930,  1948,  1972,  1986,  2004,  2009,
    2014,  2022,  2031,  2046,  2047,  2053,  2054,  2055,  2056,  2057,
    2058,  2059,  2060,  2061,  2062,  2063,  2064,  2065,  2066,  2067,
    2068,  2069,  2070,  2077,  2078,  2079,  2083,  2089,  2094,  2099,
    2104,  2109,  2118,  2119,  2123,  2127,  2128,  2129,  2130,  2131,
    2135,  2136,  2137,  2138,  2142,  2143,  2150,  2150,  2151,  2151,
    2155,  2156,  2160,  2161,  2165,  2166,  2167,  2173,  2179,  2180,
    2189,  2189,  2191,  2194,  2198,  2199,  2205,  2216,  2217,  2223,
    2224,  2230,  2231,  2238,  2239,  2245,  2246,  2257,  2263,  2269,
    2270,  2272,  2273,  2274,  2276,  2286,  2290,  2291,  2297,  2308,
    2309,  2315,  2316,  2322,  2323,  2329,  2330,  2336,  2337,  2348,
    2349,  2363,  2368,  2373,  2378,  2390,  2399,  2400,  2406,  2407,
    2412,  2415,  2420,  2428,  2434,  2446,  2449,  2455,  2456,  2456,
    2457,  2459,  2472,  2477,  2483,  2497,  2498,  2502,  2505,  2508,
    2516,  2517,  2518,  2523,  2522,  2534,  2542,  2548,  2560,  2561,
    2562,  2563,  2566,  2569,  2578,  2594,  2600,  2606,  2620,  2631,
    2647,  2650,  2670,  2674,  2678,  2682,  2689,  2694,  2700,  2709,
    2714,  2721,  2729,  2739,  2744,  2751,  2759,  2769,  2784,  2789,
    2796,  2803,  2811,  2819,  2826,  2837,  2841,  2848,  2879,  2880,
    2884,  2889,  2897,  2898,  2903,  2911,  2918,  2924,  2925,  2926,
    2927,  2931,  2932,  2933,  2937,  2941,  2949,  2950,  2956,  2963,
    2970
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

#define YYPACT_NINF (-418)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-386)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      15,  -418,  -418,   173,    35,   173,  -418,  -418,   173,  -418,
    -418,   -20,    43,    66,  -418,  -418,  -418,  -418,    54,  -418,
       5,   279,  -418,  -418,   260,   174,   213,   215,   256,   221,
     323,   279,  -418,   203,  -418,  -418,  -418,  -418,  -418,   319,
    -418,  -418,     8,   249,   301,  -418,   302,  -418,   227,  -418,
      31,  -418,   259,  -418,  -418,   304,  1131,  -418,  -418,  -418,
     328,   266,  -418,   257,   328,  -418,     3,  -418,   270,  -418,
    -418,   384,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,
    -418,  -418,  -418,  -418,  -418,  1131,  -418,  -418,  -418,  -418,
    -418,    24,   218,  -418,  -418,  -418,  -418,   173,   328,   281,
     289,  -418,   114,   152,   152,  1069,    95,   416,  -418,  1214,
     313,    -7,  1069,   422,   -20,  -418,  -418,  -418,   305,  -418,
    -418,  -418,  -418,   160,   166,   314,   426,   341,  -418,   375,
     351,  -418,  -418,  -418,   392,   353,  -418,  -418,   399,   357,
    -418,   418,   389,  -418,  -418,   -29,   164,  -418,  -418,  -418,
    -418,    69,  -418,   355,   360,  -418,    90,  -418,  -418,  -418,
    -418,  1214,  -418,  -418,  -418,  -418,   469,   364,   356,   358,
    -418,   313,   313,  -418,  -418,  -418,  -418,   235,   429,  -418,
    -418,   433,   173,   431,    29,   454,   367,  -418,   140,  -418,
     122,   437,   481,  -418,  -418,   360,   177,   611,   414,  -418,
    -418,   177,   415,    18,  1069,   328,  -418,  -418,   360,  -418,
    -418,   510,   368,   365,   728,  -418,  -418,  -418,   152,  -418,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,   366,   370,   429,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,
    -418,  -418,   369,    94,  -418,   294,   144,   236,  -418,  -418,
    -418,  -418,   372,  -418,  -418,  -418,  -418,   237,  -418,  -418,
     481,   481,   374,   243,  -418,  -418,  -418,  -418,   152,  -418,
     376,   373,  -418,  -418,   382,  -418,   246,  -418,   385,  -418,
     428,   387,   381,  -418,  -418,   -11,   152,   379,   380,   402,
     482,   152,   484,   360,   152,  -418,    73,   505,   419,  -418,
     173,   851,   360,  -418,  -418,   405,  -418,  -418,   404,   344,
     348,  -418,   423,  -418,  -418,  -418,  -418,  -418,   -46,   -44,
    -418,  -418,  -418,  -418,  -418,  -418,   411,  -418,   481,   412,
     481,   114,   534,  -418,  -418,  -418,  -418,   424,  -418,   253,
    -418,  -418,  -418,  -418,   313,   410,   328,  -418,   432,   429,
    -418,   749,  -418,   435,   420,   344,   348,  -418,   438,  -418,
     536,   481,   481,  -418,   371,   429,  -418,  -418,   510,   360,
    -418,   152,  -418,   -11,   123,   -11,   -21,   444,   123,   -11,
     447,   433,   443,  -418,   481,  -418,   263,  -418,   436,   383,
    -418,   140,  1214,   360,  -418,  -418,   122,   383,  -418,   481,
     383,   152,  -418,    42,   429,  -418,  -418,  -418,   -11,   328,
     388,   974,   430,   514,   429,  -418,  -418,  -418,  -418,  -418,
     360,   441,   449,   439,  -418,  -418,   450,  -418,  -418,   974,
    -418,  -418,   974,   974,   440,   459,   989,   448,   152,  -418,
    -418,   152,  -418,  -418,   364,   371,  -418,   510,  1214,   429,
    -418,  -418,   872,  -418,   453,  -418,   466,   872,   872,   872,
     429,  -418,  -418,  -418,   582,  -418,  -418,  -418,   287,   181,
    -418,  -418,   445,  -418,  -418,   -11,    63,  -418,   -11,  -418,
    -418,   496,  -418,  -418,  -418,  -418,  -418,  -418,   481,   312,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,   467,   468,  -418,
     471,   476,  -418,    56,  -418,  -418,  -418,  -418,  -418,   558,
    -418,  -418,  -418,    39,  -418,  -418,  -418,  -418,  -418,   475,
     348,  -418,  -418,  -418,   461,  -418,  -418,  -418,     7,   288,
    -418,  -418,  -418,  -418,   582,  -418,  -418,  -418,  -418,  -418,
     477,   348,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,
    -418,   -11,  -418,   489,  -418,   478,   487,  -418,  -418,  -418,
    -418,    21,   371,   429,   479,   293,  -418,  -418,   360,   851,
    -418,   481,   498,  -418,  -418,   448,  -418,  -418,   749,  -418,
    -418,  -418,  -418,  -418,   582,  -418,   481,  -418,   481,   230,
    -418,  -418,   498,   481,  -418,  -418,    79,   295,  -418,  -418,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,    79,    71,  -418,
    -418,  -418,   107,  -418,  -418,  -418
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   384,   385,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   388,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     222,     0,   223,   224,   225,   226,   227,   235,   228,   229,
     230,   231,   232,   233,   234,    28,    29,    33,    31,    32,
      36,   368,   368,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   368,   368,   368,     0,   377,     0,   134,     0,
     372,   381,     0,     0,    45,    49,    51,    34,     0,    71,
      70,   370,   371,   152,   153,     0,   149,     0,   195,     0,
       0,   207,   209,   210,     0,   214,   201,   205,     0,   213,
     196,     0,     0,   197,   200,   244,   244,   206,   208,   204,
     142,     0,    74,     0,   242,   141,    66,   216,   212,   143,
     211,     0,    76,   379,   380,   378,     0,     0,   152,   153,
     135,   372,   372,   369,   383,   382,   375,     0,     0,    46,
      47,     0,     0,     0,     0,     0,   215,   203,   368,   202,
       0,     0,     0,   199,   198,     0,   368,     0,     0,   245,
     246,   368,     0,   368,     0,     0,   137,   248,   243,    68,
      69,     0,     0,     0,     0,    64,   373,   374,   368,   301,
     188,   302,   365,   366,   367,   189,   190,     0,     0,     0,
     176,   175,   177,   173,   166,   168,   170,   171,   180,   181,
     178,   179,   389,   390,   182,   368,   368,     0,   107,   154,
     160,   161,   156,   157,   159,   155,   221,     0,   346,   348,
       0,     0,   131,     0,    99,   102,   103,   139,   368,   364,
       0,   357,   358,   363,   360,   151,     0,   349,     0,   292,
       0,     0,    91,    92,    98,   342,   368,   152,   153,     0,
       0,   368,     0,     0,   368,   297,     0,     0,     0,   253,
     173,     0,   242,   304,   300,     0,   250,   252,   254,   257,
     259,   261,   263,   265,   269,   270,   272,   273,     0,   267,
     268,   271,   251,   320,   322,   321,   332,   333,   386,     0,
     386,   368,     0,    75,    78,    77,   249,   175,    88,     0,
      81,    83,    85,    86,   372,   389,     0,   376,     0,     0,
     275,     0,   289,     0,   276,   279,   281,   283,   285,   287,
       0,     0,     0,   169,     0,     0,   184,   185,     0,   165,
     162,   368,   110,   342,   342,   342,   165,   105,   342,   342,
     121,     0,     0,   220,     0,   150,     0,   353,     0,     0,
     144,   368,     0,   242,   101,   218,     0,     0,   217,     0,
       0,   368,   145,   368,     0,   344,    96,   343,   342,     0,
       0,     0,     0,   325,     0,   291,   303,   293,   294,   274,
       0,     0,     0,     0,   136,   247,     0,   236,   237,     0,
     238,   239,     0,     0,   328,     0,     0,     0,   368,   387,
     146,   368,    73,    72,     0,     0,    67,     0,     0,     0,
      80,    79,     0,   290,     0,    63,     0,     0,     0,     0,
       0,   186,   187,   193,   174,   191,   194,   172,     0,   342,
     111,   118,     0,   117,   120,   342,   105,   106,   342,   115,
     116,     0,   104,   122,   108,   158,   347,   219,     0,     0,
     132,   133,   389,   100,   140,   138,   359,     0,     0,   350,
       0,     0,    97,   368,    93,   345,    95,   258,   323,     0,
     326,   307,   305,     0,   306,   308,   309,   334,   266,   255,
     260,   262,   264,   329,   330,   299,   295,   298,     0,     0,
     336,   139,   139,    65,    89,    82,    84,    87,   280,   288,
     277,   282,   284,   286,   167,   192,   183,   119,   163,   164,
     113,   342,   112,     0,   354,     0,     0,   362,   361,   352,
     351,     0,     0,     0,     0,     0,   312,   390,   240,     0,
     331,     0,   338,   340,   335,     0,   147,   148,     0,   114,
     123,   355,   356,    94,   324,   327,     0,   310,     0,   315,
     241,   256,   339,     0,   337,   278,     0,     0,   313,   318,
     319,   317,   314,   316,   341,   127,   128,     0,     0,   125,
     129,   311,     0,   124,   126,   130
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -418,  -418,   610,   115,  -418,  -418,   517,  -418,   615,  -418,
    -418,   603,  -418,  -418,  -418,   550,  -418,  -418,  -418,  -418,
    -418,   573,  -418,   540,  -418,  -418,  -418,   580,   197,  -418,
     -93,  -418,   530,   442,   275,   198,  -418,   446,   141,   245,
    -418,   258,   321,   178,  -418,   272,  -418,  -418,  -418,    48,
    -182,  -165,   -63,  -418,  -418,  -104,  -171,  -418,   -65,   264,
    -418,   470,  -418,   276,  -169,   417,   425,  -418,  -195,  -170,
    -418,  -201,  -162,  -418,  -417,  -418,  -418,  -418,  -418,    -9,
     307,  -336,  -418,  -224,   511,  -144,  -257,  -418,  -418,  -418,
    -292,  -418,   231,   232,  -186,  -207,  -418,  -338,  -418,   208,
     211,  -248,  -418,  -418,   325,  -418,  -418,  -418,  -418,   234,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,    80,    84,  -418,
    -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,  -418,
      98,   103,  -337,  -418,  -418,   291,  -418,   277,  -418,   190,
    -418,  -418,   283,  -179,  -418,  -100,  -147,   -90,  -418,  -418,
    -418,    19,   350,   -12,  -306,  -284
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     180,    65,    66,    67,    46,    47,    50,    51,   215,    87,
     302,    88,   151,   152,   339,   340,   445,   281,   282,   283,
     263,   264,   119,   478,   247,   248,   482,   483,   596,   608,
     609,   284,   107,   108,   303,   153,   285,   392,   393,   154,
     155,   156,   252,   253,   610,   374,   375,    89,   234,   304,
     364,   236,   237,   238,   464,   465,   157,   158,   159,   160,
     429,   432,   589,   206,   198,   207,   208,   305,   306,   307,
     308,   309,   310,   311,   312,   313,   353,   354,   355,   356,
     357,   358,   359,   314,   315,   316,   317,   318,   526,   319,
     239,   320,   321,   512,   514,   515,   516,   565,   566,   602,
     603,   322,   323,   562,   324,   436,   325,   326,   327,   529,
     530,   572,   406,   407,   257,   258,   276,   277,   386,   387,
     270,   271,   272,   240,   241,   109,   173,   110,   111,   166,
     176,     7,   438,   242,   243,   244
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   199,   199,   121,   122,   170,    20,   352,   235,   423,
     342,   273,   150,   454,   254,   161,   150,   266,    15,   150,
     458,   331,   161,   265,   216,   217,   583,   102,   534,   113,
     404,    53,     1,     2,   363,     9,   471,   473,   474,   120,
      15,   479,   480,    69,    92,   174,   503,    90,    53,   343,
      15,   279,    69,    15,    15,    16,   175,   212,   -26,   235,
      97,    43,    52,   195,   336,    15,    16,    15,   150,   405,
     434,   506,  -296,    92,    68,    91,    90,   605,   424,    52,
     280,   475,   417,    68,    15,   605,    69,   435,   267,  -296,
     250,   251,   606,   196,   280,   197,   267,   394,   250,   251,
     606,   267,    12,   197,    91,   209,   210,   341,    21,   366,
     367,   150,   469,   605,   161,   408,   114,    68,   150,   476,
      10,   344,   163,    10,   162,     3,   250,   251,   606,    24,
      98,   162,   547,    15,   222,   223,   103,   104,   550,   571,
     332,   552,   103,   104,   352,   584,   105,   106,   403,   415,
     118,    15,   256,   106,   453,   360,   564,    59,    60,   262,
     103,   104,   376,   370,   404,   477,    17,   342,   267,   495,
     467,   106,   259,   262,   103,   104,   268,    22,   274,   235,
     278,   164,   373,   377,   286,   106,   267,   197,    15,   286,
       1,     2,   203,   335,   613,   235,   204,   448,   165,   345,
     607,   249,   255,   405,   538,   458,   343,   567,   607,   505,
     491,   543,   211,   254,   579,   280,   368,   273,   498,   510,
     266,   501,   404,   162,   334,   507,   265,   490,   413,   568,
     502,   416,   103,   104,   235,   497,   607,   615,   500,   269,
     595,   254,    34,   106,   235,   352,   342,   522,   385,   388,
     352,   352,   352,   599,   537,   472,   195,   262,   103,   104,
      15,   405,   103,   104,   341,   544,     1,     2,   443,   106,
     103,   104,    33,   106,    48,   150,   511,   591,   344,   235,
     567,   106,   567,  -384,   418,   343,   201,  -384,   197,  -385,
     235,   267,   182,  -385,   262,   103,   104,    25,   183,   150,
     -90,   267,   568,   267,   568,   197,   106,    26,   470,    35,
     600,    36,   369,   370,   601,    15,   439,    38,   439,   422,
      37,     1,     2,    15,   555,   336,    39,   556,    41,   227,
     228,    27,   336,    28,   451,   371,   103,   104,   531,    15,
     112,   532,    29,   341,   536,     1,     2,   106,    42,   461,
     462,    54,   466,    58,   150,   150,   345,   344,   218,   380,
     383,    62,   204,   381,   384,   450,   390,    55,   585,   398,
     391,   352,   259,   399,   372,    49,   446,   492,   463,   268,
     447,    61,    15,    95,   274,   492,   487,   278,   492,    94,
     488,   286,    99,   235,    15,   222,   223,   461,   462,    15,
     227,   228,   100,   267,   116,     1,     2,   250,   251,   117,
     546,   574,   103,   104,   447,   575,   587,  -109,   611,   167,
     588,  -109,   588,   106,   590,   178,   614,   181,   249,   255,
     614,   171,   172,   466,   186,   345,   184,   219,   220,   221,
      15,   222,   223,   224,   225,   226,   227,   228,     1,     2,
     250,   251,   245,   246,   168,   169,   420,   421,   427,   428,
     430,   431,   250,   251,   548,   549,   576,   577,   187,   229,
     200,   200,   185,   188,   189,   190,   388,   492,   191,   192,
     193,   213,   194,   205,   197,   230,   214,   260,   182,   261,
     183,   286,    15,   328,   330,   347,   346,   365,   361,   395,
     396,   492,   362,   231,   382,   389,   397,   401,   403,   400,
     402,   409,   410,   411,   419,   412,   573,   414,   219,   220,
     221,    15,   222,   223,   224,   225,   226,   287,   288,   232,
     425,   426,   125,   437,   433,   440,   126,   444,   449,   460,
     127,    70,   128,   452,   129,   130,   477,   456,  -196,   459,
     466,   233,   508,   131,   132,   133,   481,   134,   455,   573,
     489,   135,   509,   513,   518,   136,   230,   519,   137,    72,
      73,    74,   517,   523,   492,   524,   492,   138,   539,   139,
      75,   604,   528,   540,   337,    76,   141,    77,   142,   545,
     553,   563,   557,   558,   570,    78,   559,   143,   144,   145,
     146,   560,   569,   581,   578,    79,   586,    80,   147,   148,
     232,   580,   582,     8,    81,   149,    82,    83,    84,   219,
     220,   221,    15,   222,   223,   224,   225,   226,   287,   288,
     593,   179,   338,    23,    40,   101,   289,    96,   115,   106,
      93,   533,   177,   468,   561,   535,   333,   329,   504,   493,
     290,   291,   442,   484,   551,   612,   494,   202,   485,   292,
     520,   275,   457,   378,   521,   541,   597,   230,   293,   542,
     527,   379,   598,   594,   592,   486,   499,   294,   554,   496,
     441,     0,     0,   295,     0,   231,     0,     0,     0,     0,
       0,     0,   296,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   297,   195,     0,     0,     0,     0,     0,     0,
       0,   232,     0,     0,     0,     0,     0,     0,     0,     0,
     298,     0,     0,     0,     0,     0,     0,     0,   299,     0,
       0,     0,     0,   300,     0,   301,   219,   220,   221,    15,
     222,   223,   224,   225,   226,   287,   288,     0,     0,     0,
       0,     0,     0,   348,     0,     0,     0,   219,   220,   221,
      15,   222,   223,   224,   225,   226,   287,   288,   349,     0,
       0,     0,     0,     0,   348,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   230,   293,     0,     0,     0,   349,
       0,     0,     0,     0,   294,     0,     0,     0,     0,     0,
     295,     0,   231,     0,     0,   230,   293,     0,     0,   296,
       0,     0,     0,     0,     0,   294,     0,     0,     0,   297,
     195,   295,     0,   231,     0,     0,     0,     0,   232,     0,
     296,     0,     0,     0,     0,     0,     0,   298,     0,     0,
     297,   195,     0,     0,     0,   350,     0,     0,     0,   232,
     233,     0,   351,     0,     0,     0,     0,     0,   298,   219,
     220,   221,    15,   222,   223,   224,   225,   226,   287,   288,
       0,   233,     0,   351,     0,     0,   289,     0,     0,     0,
     219,   220,   221,    15,   222,   223,   224,   225,   226,   287,
     288,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   230,   293,     0,
       0,     0,   349,     0,     0,     0,     0,   294,     0,     0,
       0,     0,     0,   295,     0,   231,     0,     0,   230,   293,
       0,     0,   296,     0,     0,     0,     0,     0,   294,     0,
       0,     0,   297,   195,   295,     0,   231,     0,     0,     0,
       0,   232,     0,   296,     0,     0,     0,     0,     0,     0,
     298,     0,     0,   297,   195,     0,     0,     0,     0,     0,
       0,     0,   232,   233,     0,   301,     0,     0,     0,     0,
       0,   298,   219,   220,   221,    15,   222,   223,   224,   225,
     226,   287,   288,     0,   233,     0,   351,   219,   220,   221,
      15,   222,   223,   224,   225,   226,   227,   228,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     230,   293,     0,     0,     0,     0,     0,     0,     0,     0,
     294,     0,     0,     0,     0,   230,   295,     0,   231,     0,
       0,     0,     0,     0,     0,   296,     0,     0,     0,     0,
     525,     0,     0,   231,     0,   297,   195,     0,     0,     0,
       0,     0,     0,     0,   232,     0,     0,     0,     0,     0,
       0,     0,     0,   298,     0,     0,   123,   124,     0,   232,
       0,   125,     0,     0,     0,   126,   233,     0,   301,   127,
      70,   128,     0,   129,   130,     0,     0,     0,     0,     0,
       0,   233,   131,   132,   133,     0,   134,     0,     0,     0,
     135,     0,     0,     0,   136,     0,     0,   137,    72,    73,
      74,     0,     0,     0,     0,     0,   138,     0,   139,    75,
       0,     0,    15,   140,    76,   141,    77,   142,     1,     2,
       0,     0,     0,     0,    78,     0,   143,   144,   145,   146,
       0,     0,    70,     0,    79,     0,    80,   147,   148,     0,
       0,     0,     0,    81,   149,    82,    83,    84,     0,     0,
      71,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      72,    73,    74,     0,     0,     0,     0,     0,   106,     0,
       0,    75,     0,     0,     0,     0,    76,     0,    77,     0,
       0,     0,     0,     0,     0,     0,    78,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    79,     0,    80,     0,
       0,   168,   169,     0,     0,    81,   125,    82,    83,    84,
     126,     0,     0,     0,   127,    70,   128,     0,   129,   130,
       0,     0,     0,     0,     0,     0,     0,   131,   132,   133,
       0,   134,     0,     0,     0,   135,     0,     0,     0,   136,
       0,     0,   137,    72,    73,    74,     0,     0,     0,     0,
       0,   138,     0,   139,    75,     0,     0,     0,   140,    76,
     141,    77,   142,     0,     0,     0,     0,     0,     0,    78,
       0,   143,   144,   145,   146,     0,     0,     0,     0,    79,
       0,    80,   147,   148,     0,     0,     0,     0,    81,   149,
      82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   145,   146,   103,   104,   109,    18,   214,   178,   301,
     211,   190,   105,   351,   183,   105,   109,   188,    11,   112,
     356,     3,   112,   188,   171,   172,     5,     3,   445,    92,
      41,    43,    17,    18,   229,     0,   373,   374,   375,   102,
      11,   378,   379,    55,    56,    52,     4,    56,    60,   211,
      11,   195,    64,    11,    11,    12,    63,   161,    50,   229,
      57,    53,    43,    92,   208,    11,    12,    11,   161,    80,
     116,   408,   116,    85,    55,    56,    85,     6,   302,    60,
      38,   102,     9,    64,    11,     6,    98,   133,   188,   133,
      19,    20,    21,   122,    38,   124,   196,   268,    19,    20,
      21,   201,   122,   124,    85,    15,    16,   211,    42,    15,
      16,   204,   369,     6,   204,   286,    97,    98,   211,   376,
       5,   211,    27,     8,   105,   110,    19,    20,    21,   124,
     127,   112,   469,    11,    12,    13,   118,   119,   475,   132,
     203,   478,   118,   119,   351,   562,   122,   129,   127,   293,
      36,    11,   123,   129,   349,   218,   117,   126,   127,   117,
     118,   119,    18,    19,    41,   102,   123,   368,   268,   393,
     365,   129,   184,   117,   118,   119,   188,   123,   190,   349,
     192,    86,   245,   246,   196,   129,   286,   124,    11,   201,
      17,    18,   123,   205,   123,   365,   127,   344,   103,   211,
     129,   182,   183,    80,   452,   541,   368,   513,   129,   404,
     389,   459,   122,   382,   551,    38,   122,   396,   397,   414,
     391,   400,    41,   204,   205,   411,   391,   389,   291,   513,
     401,   294,   118,   119,   404,   397,   129,   130,   400,   117,
     578,   410,    68,   129,   414,   452,   447,   433,   260,   261,
     457,   458,   459,    23,   449,   132,    92,   117,   118,   119,
      11,    80,   118,   119,   368,   460,    17,    18,   331,   129,
     118,   119,    12,   129,    25,   368,   420,   569,   368,   449,
     586,   129,   588,   123,   296,   447,   122,   127,   124,   123,
     460,   391,   132,   127,   117,   118,   119,    18,   132,   392,
     123,   401,   586,   403,   588,   124,   129,    28,   371,    96,
      80,    96,    18,    19,    84,    11,   328,    96,   330,   300,
      64,    17,    18,    11,    12,   469,     3,   489,   125,    17,
      18,    52,   476,    54,   346,    41,   118,   119,   438,    11,
     122,   441,    63,   447,   448,    17,    18,   129,    29,   361,
     362,    50,   364,   126,   447,   448,   368,   447,   123,   123,
     123,    57,   127,   127,   127,   346,   123,    65,   563,   123,
     127,   578,   384,   127,    80,   126,   123,   389,     7,   391,
     127,   122,    11,   126,   396,   397,   123,   399,   400,   123,
     127,   403,   122,   563,    11,    12,    13,   409,   410,    11,
      17,    18,    18,   503,   123,    17,    18,    19,    20,   120,
     123,   123,   118,   119,   127,   127,   123,   123,   123,     3,
     127,   127,   127,   129,   568,     3,   608,   122,   409,   410,
     612,   118,   119,   445,    93,   447,   122,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    17,    18,
      19,    20,    19,    20,    17,    18,    37,    38,   114,   115,
     112,   113,    19,    20,    19,    20,   531,   532,    93,    40,
     145,   146,    46,   122,    82,   122,   488,   489,    79,   122,
      62,    12,    93,   128,   124,    56,   122,    33,   132,   122,
     132,   503,    11,    79,    79,   130,   128,   128,   132,   123,
     127,   513,   132,    74,   132,   131,   124,    79,   127,   124,
     123,   132,   132,   111,     9,    33,   528,    33,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,   100,
     125,   127,    22,   122,   111,   123,    26,     3,   128,     3,
      30,    31,    32,   111,    34,    35,   102,   127,   124,   111,
     562,   122,   122,    43,    44,    45,   109,    47,   123,   571,
     124,    51,    48,   122,   125,    55,    56,   117,    58,    59,
      60,    61,   123,   133,   586,   116,   588,    67,   125,    69,
      70,   593,   134,   117,    74,    75,    76,    77,    78,     7,
      94,    33,   125,   125,   133,    85,   125,    87,    88,    89,
      90,   125,   127,   125,   127,    95,   127,    97,    98,    99,
     100,   122,   125,     3,   104,   105,   106,   107,   108,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
     132,   114,   122,    18,    31,    85,    25,    64,    98,   129,
      60,   444,   112,   368,   503,   447,   204,   201,   403,   391,
      39,    40,   331,   381,   476,   607,   392,   146,   382,    48,
     429,   191,   355,   246,   432,   457,   586,    56,    57,   458,
     436,   246,   588,   575,   571,   384,   399,    66,   488,   396,
     330,    -1,    -1,    72,    -1,    74,    -1,    -1,    -1,    -1,
      -1,    -1,    81,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    91,    92,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   100,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     109,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   117,    -1,
      -1,    -1,    -1,   122,    -1,   124,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,    -1,    -1,
      -1,    -1,    -1,    25,    -1,    -1,    -1,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    40,    -1,
      -1,    -1,    -1,    -1,    25,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    56,    57,    -1,    -1,    -1,    40,
      -1,    -1,    -1,    -1,    66,    -1,    -1,    -1,    -1,    -1,
      72,    -1,    74,    -1,    -1,    56,    57,    -1,    -1,    81,
      -1,    -1,    -1,    -1,    -1,    66,    -1,    -1,    -1,    91,
      92,    72,    -1,    74,    -1,    -1,    -1,    -1,   100,    -1,
      81,    -1,    -1,    -1,    -1,    -1,    -1,   109,    -1,    -1,
      91,    92,    -1,    -1,    -1,   117,    -1,    -1,    -1,   100,
     122,    -1,   124,    -1,    -1,    -1,    -1,    -1,   109,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,   122,    -1,   124,    -1,    -1,    25,    -1,    -1,    -1,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    56,    57,    -1,
      -1,    -1,    40,    -1,    -1,    -1,    -1,    66,    -1,    -1,
      -1,    -1,    -1,    72,    -1,    74,    -1,    -1,    56,    57,
      -1,    -1,    81,    -1,    -1,    -1,    -1,    -1,    66,    -1,
      -1,    -1,    91,    92,    72,    -1,    74,    -1,    -1,    -1,
      -1,   100,    -1,    81,    -1,    -1,    -1,    -1,    -1,    -1,
     109,    -1,    -1,    91,    92,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   100,   122,    -1,   124,    -1,    -1,    -1,    -1,
      -1,   109,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,   122,    -1,   124,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      56,    57,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      66,    -1,    -1,    -1,    -1,    56,    72,    -1,    74,    -1,
      -1,    -1,    -1,    -1,    -1,    81,    -1,    -1,    -1,    -1,
      71,    -1,    -1,    74,    -1,    91,    92,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   100,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   109,    -1,    -1,    17,    18,    -1,   100,
      -1,    22,    -1,    -1,    -1,    26,   122,    -1,   124,    30,
      31,    32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,
      -1,   122,    43,    44,    45,    -1,    47,    -1,    -1,    -1,
      51,    -1,    -1,    -1,    55,    -1,    -1,    58,    59,    60,
      61,    -1,    -1,    -1,    -1,    -1,    67,    -1,    69,    70,
      -1,    -1,    11,    74,    75,    76,    77,    78,    17,    18,
      -1,    -1,    -1,    -1,    85,    -1,    87,    88,    89,    90,
      -1,    -1,    31,    -1,    95,    -1,    97,    98,    99,    -1,
      -1,    -1,    -1,   104,   105,   106,   107,   108,    -1,    -1,
      49,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      59,    60,    61,    -1,    -1,    -1,    -1,    -1,   129,    -1,
      -1,    70,    -1,    -1,    -1,    -1,    75,    -1,    77,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    85,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    95,    -1,    97,    -1,
      -1,    17,    18,    -1,    -1,   104,    22,   106,   107,   108,
      26,    -1,    -1,    -1,    30,    31,    32,    -1,    34,    35,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    43,    44,    45,
      -1,    47,    -1,    -1,    -1,    51,    -1,    -1,    -1,    55,
      -1,    -1,    58,    59,    60,    61,    -1,    -1,    -1,    -1,
      -1,    67,    -1,    69,    70,    -1,    -1,    -1,    74,    75,
      76,    77,    78,    -1,    -1,    -1,    -1,    -1,    -1,    85,
      -1,    87,    88,    89,    90,    -1,    -1,    -1,    -1,    95,
      -1,    97,    98,    99,    -1,    -1,    -1,    -1,   104,   105,
     106,   107,   108
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   110,   136,   137,   138,   286,   137,     0,
     138,   139,   122,   140,   141,    11,    12,   123,   142,   143,
     288,    42,   123,   143,   124,    18,    28,    52,    54,    63,
     144,   145,   146,    12,    68,    96,    96,    64,    96,     3,
     146,   125,    29,    53,   147,   148,   159,   160,    25,   126,
     161,   162,   286,   288,    50,    65,   151,   152,   126,   126,
     127,   122,    57,   153,   154,   156,   157,   158,   286,   288,
      31,    49,    59,    60,    61,    70,    75,    77,    85,    95,
      97,   104,   106,   107,   108,   149,   150,   164,   166,   202,
     214,   286,   288,   162,   123,   126,   156,    57,   127,   122,
      18,   150,     3,   118,   119,   122,   129,   187,   188,   280,
     282,   283,   122,   187,   286,   158,   123,   120,    36,   177,
     187,   280,   280,    17,    18,    22,    26,    30,    32,    34,
      35,    43,    44,    45,    47,    51,    55,    58,    67,    69,
      74,    76,    78,    87,    88,    89,    90,    98,    99,   105,
     165,   167,   168,   190,   194,   195,   196,   211,   212,   213,
     214,   282,   286,    27,    86,   103,   284,     3,    17,    18,
     190,   118,   119,   281,    52,    63,   285,   167,     3,   141,
     155,   122,   132,   132,   122,    46,    93,    93,   122,    82,
     122,    79,   122,    62,    93,    92,   122,   124,   219,   220,
     239,   122,   219,   123,   127,   128,   218,   220,   221,    15,
      16,   122,   190,    12,   122,   163,   281,   281,   123,     8,
       9,    10,    12,    13,    14,    15,    16,    17,    18,    40,
      56,    74,   100,   122,   203,   204,   206,   207,   208,   245,
     278,   279,   288,   289,   290,    19,    20,   179,   180,   286,
      19,    20,   197,   198,   199,   286,   123,   269,   270,   288,
      33,   122,   117,   175,   176,   186,   191,   280,   288,   117,
     275,   276,   277,   278,   288,   196,   271,   272,   288,   220,
      38,   172,   173,   174,   186,   191,   288,    17,    18,    25,
      39,    40,    48,    57,    66,    72,    81,    91,   109,   117,
     122,   124,   165,   189,   204,   222,   223,   224,   225,   226,
     227,   228,   229,   230,   238,   239,   240,   241,   242,   244,
     246,   247,   256,   257,   259,   261,   262,   263,    79,   172,
      79,     3,   187,   168,   286,   288,   220,    74,   122,   169,
     170,   190,   206,   207,   282,   288,   128,   130,    25,    40,
     117,   124,   230,   231,   232,   233,   234,   235,   236,   237,
     187,   132,   132,   203,   205,   128,    15,    16,   122,    18,
      19,    41,    80,   187,   200,   201,    18,   187,   200,   201,
     123,   127,   132,   123,   127,   288,   273,   274,   288,   131,
     123,   127,   192,   193,   191,   123,   127,   124,   123,   127,
     124,    79,   123,   127,    41,    80,   267,   268,   191,   132,
     132,   111,    33,   187,    33,   220,   187,     9,   288,     9,
      37,    38,   286,   225,   218,   125,   127,   114,   115,   215,
     112,   113,   216,   111,   116,   133,   260,   122,   287,   288,
     123,   287,   177,   187,     3,   171,   123,   127,   281,   128,
     286,   288,   111,   203,   232,   123,   127,   215,   216,   111,
       3,   288,   288,     7,   209,   210,   288,   203,   169,   221,
     187,   267,   132,   267,   267,   102,   221,   102,   178,   267,
     267,   109,   181,   182,   180,   198,   270,   123,   127,   124,
     207,   278,   288,   176,   194,   218,   277,   207,   278,   272,
     207,   278,   191,     4,   174,   203,   267,   229,   122,    48,
     203,   220,   248,   122,   249,   250,   251,   123,   125,   117,
     227,   228,   229,   133,   116,    71,   243,   244,   134,   264,
     265,   280,   280,   163,   209,   170,   190,   203,   236,   125,
     117,   234,   235,   236,   203,     7,   123,   267,    19,    20,
     267,   178,   267,    94,   274,    12,   207,   125,   125,   125,
     125,   173,   258,    33,   117,   252,   253,   289,   290,   127,
     133,   132,   266,   288,   123,   127,   193,   193,   127,   267,
     122,   125,   125,     5,   209,   203,   127,   123,   127,   217,
     220,   225,   266,   132,   265,   232,   183,   252,   253,    23,
      80,    84,   254,   255,   288,     6,    21,   129,   184,   185,
     199,   123,   184,   123,   185,   130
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
     168,   169,   169,   170,   170,   170,   170,   170,   171,   170,
     172,   172,   173,   173,   173,   174,   174,   174,   174,   175,
     175,   176,   176,   176,   177,   178,   178,   179,   179,   180,
     180,   180,   180,   180,   180,   180,   180,   180,   180,   180,
     180,   181,   181,   183,   182,   184,   184,   185,   185,   185,
     185,   186,   186,   186,   187,   188,   189,   190,   191,   192,
     193,   194,   194,   195,   195,   195,   195,   195,   195,   195,
     195,   195,   196,   196,   196,   196,   196,   197,   197,   198,
     199,   199,   200,   200,   200,   201,   202,   202,   203,   203,
     204,   204,   204,   205,   204,   206,   206,   206,   206,   206,
     206,   206,   207,   207,   207,   207,   207,   207,   208,   208,
     208,   209,   209,   210,   210,   211,   211,   211,   211,   211,
     211,   211,   211,   211,   211,   211,   211,   211,   211,   211,
     211,   211,   211,   212,   212,   212,   213,   213,   213,   213,
     213,   213,   214,   214,   214,   214,   214,   214,   214,   214,
     214,   214,   214,   214,   214,   214,   215,   215,   216,   216,
     217,   217,   218,   218,   219,   219,   219,   220,   221,   221,
     222,   222,   223,   224,   224,   224,   224,   225,   225,   226,
     226,   227,   227,   228,   228,   229,   229,   230,   230,   230,
     230,   230,   230,   230,   230,   231,   231,   231,   231,   232,
     232,   233,   233,   234,   234,   235,   235,   236,   236,   237,
     237,   238,   239,   240,   240,   241,   242,   242,   243,   243,
     244,   245,   245,   246,   246,   247,   247,   248,   249,   249,
     250,   251,   252,   252,   253,   254,   254,   255,   255,   255,
     256,   256,   256,   258,   257,   259,   259,   259,   260,   260,
     260,   260,   261,   261,   262,   263,   264,   264,   265,   265,
     266,   266,   267,   267,   268,   268,   269,   269,   270,   271,
     271,   272,   272,   273,   273,   274,   274,   275,   276,   276,
     277,   277,   277,   277,   277,   278,   278,   279,   280,   280,
     280,   280,   281,   281,   281,   282,   283,   284,   284,   284,
     284,   285,   285,   285,   286,   286,   287,   287,   288,   289,
     290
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
       4,     1,     3,     1,     3,     1,     1,     3,     0,     3,
       0,     1,     1,     3,     5,     3,     2,     3,     1,     1,
       3,     2,     1,     1,     5,     0,     1,     1,     3,     1,
       2,     3,     4,     4,     5,     3,     3,     3,     3,     4,
       3,     0,     1,     0,     6,     1,     2,     1,     1,     1,
       3,     1,     3,     3,     1,     2,     2,     2,     3,     0,
       2,     1,     1,     1,     4,     4,     4,     6,     6,     1,
       4,     3,     1,     1,     3,     3,     3,     1,     3,     1,
       1,     1,     1,     3,     3,     1,     4,     7,     1,     2,
       1,     1,     3,     0,     3,     1,     1,     1,     1,     1,
       1,     1,     1,     4,     2,     2,     3,     3,     1,     1,
       1,     1,     2,     1,     1,     1,     1,     1,     2,     2,
       1,     1,     2,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     2,     1,     4,     4,     5,
       4,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     1,     0,     1,     0,     1,     1,     3,     1,     2,
       1,     1,     1,     1,     1,     3,     5,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     1,     1,
       1,     1,     1,     1,     2,     1,     1,     3,     5,     1,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       2,     2,     2,     2,     2,     3,     1,     1,     1,     1,
       1,     1,     1,     2,     1,     3,     3,     1,     1,     1,
       3,     5,     1,     3,     3,     0,     1,     1,     1,     1,
       1,     1,     1,     0,     5,     2,     3,     5,     1,     2,
       2,     3,     1,     1,     3,     4,     1,     3,     2,     3,
       1,     3,     0,     1,     1,     2,     1,     3,     1,     1,
       3,     4,     4,     1,     3,     4,     4,     1,     1,     3,
       1,     4,     4,     1,     1,     1,     1,     1,     0,     2,
       2,     2,     0,     2,     2,     2,     4,     0,     1,     1,
       1,     0,     1,     1,     1,     1,     0,     1,     1,     1,
       1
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
#line 313 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 1897 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 316 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 1903 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 314 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1909 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 314 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1915 "asn1p_y.c"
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
#line 470 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2187 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 473 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2195 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 479 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2205 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 484 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2214 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 501 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2220 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 506 "asn1p_y.y"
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
#line 2243 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 531 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2249 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 532 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2255 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 536 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2263 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 539 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2271 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 545 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2282 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 551 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2293 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 560 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2302 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 564 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2311 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 568 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2320 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 578 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2326 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 579 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2334 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 588 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2342 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 591 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2350 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 600 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2358 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 603 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2366 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 606 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2374 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 609 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2382 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 613 "asn1p_y.y"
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
#line 2404 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 636 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2410 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 637 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2418 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 646 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2433 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 659 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2441 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 662 "asn1p_y.y"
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
#line 2456 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 679 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2468 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 686 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2480 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 700 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2492 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 707 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2503 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 713 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2516 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 725 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2526 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 738 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2532 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 742 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2544 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 752 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2552 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 758 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2558 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 762 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2568 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 767 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2577 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 774 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2583 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 775 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2596 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 786 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2609 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 797 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2619 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 802 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2628 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 809 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2639 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 815 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2650 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 821 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2661 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 831 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2667 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 832 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2681 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 844 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2689 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 847 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2697 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 850 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2707 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 858 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2717 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 863 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2726 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 870 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2737 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 876 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2748 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 882 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2759 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 891 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2765 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 894 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2777 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 901 "asn1p_y.y"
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
#line 2798 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 930 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2810 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 940 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2823 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 948 "asn1p_y.y"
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
#line 2854 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 974 "asn1p_y.y"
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
#line 2880 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1007 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
	}
#line 2891 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1013 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2902 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1029 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2912 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1035 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2922 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1043 "asn1p_y.y"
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
#line 2938 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1054 "asn1p_y.y"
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
#line 2953 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1067 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2963 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1072 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2973 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1077 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2983 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1082 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2994 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1088 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3005 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1097 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3015 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1102 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3024 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1110 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3035 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: SimpleValue  */
#line 1116 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3048 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: DefinedValue  */
#line 1124 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3061 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: Identifier ':' Value  */
#line 1132 "asn1p_y.y"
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
#line 3080 "asn1p_y.c"
    break;

  case 88: /* $@2: %empty  */
#line 1146 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3086 "asn1p_y.c"
    break;

  case 89: /* ActualParameter: '{' $@2 Opaque  */
#line 1146 "asn1p_y.y"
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
#line 3102 "asn1p_y.c"
    break;

  case 90: /* optComponentTypeLists: %empty  */
#line 1174 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3108 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: ComponentTypeLists  */
#line 1175 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3114 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentType  */
#line 1178 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3124 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1183 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3133 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1187 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3145 "asn1p_y.c"
    break;

  case 95: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1197 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3157 "asn1p_y.c"
    break;

  case 96: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1204 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3168 "asn1p_y.c"
    break;

  case 97: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1210 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3180 "asn1p_y.c"
    break;

  case 98: /* ComponentType: ExtensionAndException  */
#line 1217 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3188 "asn1p_y.c"
    break;

  case 99: /* AlternativeTypeLists: AlternativeType  */
#line 1223 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3198 "asn1p_y.c"
    break;

  case 100: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1228 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3207 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1235 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3217 "asn1p_y.c"
    break;

  case 102: /* AlternativeType: ExtensionAndException  */
#line 1240 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3225 "asn1p_y.c"
    break;

  case 103: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1243 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3234 "asn1p_y.c"
    break;

  case 104: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1250 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3246 "asn1p_y.c"
    break;

  case 105: /* optUNIQUE: %empty  */
#line 1260 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3252 "asn1p_y.c"
    break;

  case 106: /* optUNIQUE: TOK_UNIQUE  */
#line 1261 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3258 "asn1p_y.c"
    break;

  case 107: /* FieldSpec: ClassField  */
#line 1265 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3270 "asn1p_y.c"
    break;

  case 108: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1272 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3279 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference  */
#line 1282 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3293 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1291 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3307 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1301 "asn1p_y.y"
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
#line 3322 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1313 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3336 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1328 "asn1p_y.y"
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
#line 3361 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1353 "asn1p_y.y"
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
#line 3387 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1376 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3400 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1386 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3414 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1397 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3427 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1407 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3441 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1418 "asn1p_y.y"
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
#line 3466 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1440 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3480 "asn1p_y.c"
    break;

  case 121: /* optWithSyntax: %empty  */
#line 1452 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3486 "asn1p_y.c"
    break;

  case 122: /* optWithSyntax: WithSyntax  */
#line 1453 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3494 "asn1p_y.c"
    break;

  case 123: /* $@3: %empty  */
#line 1460 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3500 "asn1p_y.c"
    break;

  case 124: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1462 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3508 "asn1p_y.c"
    break;

  case 125: /* WithSyntaxList: WithSyntaxToken  */
#line 1468 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3517 "asn1p_y.c"
    break;

  case 126: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1472 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3526 "asn1p_y.c"
    break;

  case 127: /* WithSyntaxToken: TOK_whitespace  */
#line 1479 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3535 "asn1p_y.c"
    break;

  case 128: /* WithSyntaxToken: TOK_Literal  */
#line 1483 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3549 "asn1p_y.c"
    break;

  case 129: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1492 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3558 "asn1p_y.c"
    break;

  case 130: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1496 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3566 "asn1p_y.c"
    break;

  case 131: /* ExtensionAndException: "..."  */
#line 1502 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3579 "asn1p_y.c"
    break;

  case 132: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1510 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3593 "asn1p_y.c"
    break;

  case 133: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1519 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3607 "asn1p_y.c"
    break;

  case 135: /* TaggedType: optTag UntaggedType  */
#line 1533 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3618 "asn1p_y.c"
    break;

  case 136: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1542 "asn1p_y.y"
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
#line 3642 "asn1p_y.c"
    break;

  case 137: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1564 "asn1p_y.y"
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
#line 3666 "asn1p_y.c"
    break;

  case 138: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1586 "asn1p_y.y"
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
#line 3693 "asn1p_y.c"
    break;

  case 139: /* NSTD_IndirectMarker: %empty  */
#line 1611 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3702 "asn1p_y.c"
    break;

  case 140: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1618 "asn1p_y.y"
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
#line 3723 "asn1p_y.c"
    break;

  case 144: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1642 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3734 "asn1p_y.c"
    break;

  case 145: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1648 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3745 "asn1p_y.c"
    break;

  case 146: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1654 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3756 "asn1p_y.c"
    break;

  case 147: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1660 "asn1p_y.y"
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
#line 3773 "asn1p_y.c"
    break;

  case 148: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1672 "asn1p_y.y"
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
#line 3790 "asn1p_y.c"
    break;

  case 149: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1684 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3801 "asn1p_y.c"
    break;

  case 150: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1690 "asn1p_y.y"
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
#line 3818 "asn1p_y.c"
    break;

  case 151: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1702 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3830 "asn1p_y.c"
    break;

  case 152: /* ComplexTypeReference: TOK_typereference  */
#line 1717 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3843 "asn1p_y.c"
    break;

  case 153: /* ComplexTypeReference: TOK_capitalreference  */
#line 1725 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3856 "asn1p_y.c"
    break;

  case 154: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1733 "asn1p_y.y"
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
#line 3872 "asn1p_y.c"
    break;

  case 155: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1744 "asn1p_y.y"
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
#line 3888 "asn1p_y.c"
    break;

  case 156: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1755 "asn1p_y.y"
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
#line 3912 "asn1p_y.c"
    break;

  case 157: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1777 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3925 "asn1p_y.c"
    break;

  case 158: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1785 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 3937 "asn1p_y.c"
    break;

  case 160: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1798 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3946 "asn1p_y.c"
    break;

  case 161: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1803 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 3955 "asn1p_y.c"
    break;

  case 162: /* FieldName: TOK_typefieldreference  */
#line 1812 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3965 "asn1p_y.c"
    break;

  case 163: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1817 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 3975 "asn1p_y.c"
    break;

  case 164: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1822 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 3985 "asn1p_y.c"
    break;

  case 165: /* DefinedObjectClass: TOK_capitalreference  */
#line 1830 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 3995 "asn1p_y.c"
    break;

  case 166: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1853 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4007 "asn1p_y.c"
    break;

  case 167: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 1861 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4020 "asn1p_y.c"
    break;

  case 169: /* Value: TOK_CONTAINING Value  */
#line 1873 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4031 "asn1p_y.c"
    break;

  case 172: /* NonContainingValue: Identifier ':' Value  */
#line 1884 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4044 "asn1p_y.c"
    break;

  case 173: /* $@4: %empty  */
#line 1892 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4050 "asn1p_y.c"
    break;

  case 174: /* NonContainingValue: '{' $@4 Opaque  */
#line 1892 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 4060 "asn1p_y.c"
    break;

  case 175: /* SimpleValue: TOK_NULL  */
#line 1900 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4070 "asn1p_y.c"
    break;

  case 176: /* SimpleValue: TOK_FALSE  */
#line 1905 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4080 "asn1p_y.c"
    break;

  case 177: /* SimpleValue: TOK_TRUE  */
#line 1910 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4090 "asn1p_y.c"
    break;

  case 183: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 1924 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4100 "asn1p_y.c"
    break;

  case 184: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 1930 "asn1p_y.y"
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
#line 4123 "asn1p_y.c"
    break;

  case 185: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 1948 "asn1p_y.y"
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
#line 4146 "asn1p_y.c"
    break;

  case 186: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 1972 "asn1p_y.y"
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
#line 4165 "asn1p_y.c"
    break;

  case 187: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 1986 "asn1p_y.y"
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
#line 4184 "asn1p_y.c"
    break;

  case 188: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2004 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4194 "asn1p_y.c"
    break;

  case 189: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2009 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4204 "asn1p_y.c"
    break;

  case 190: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2014 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4214 "asn1p_y.c"
    break;

  case 191: /* Opaque: OpaqueFirstToken  */
#line 2022 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 4228 "asn1p_y.c"
    break;

  case 192: /* Opaque: Opaque TOK_opaque  */
#line 2031 "asn1p_y.y"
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
#line 4245 "asn1p_y.c"
    break;

  case 194: /* OpaqueFirstToken: Identifier  */
#line 2047 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4254 "asn1p_y.c"
    break;

  case 195: /* BasicTypeId: TOK_BOOLEAN  */
#line 2053 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4260 "asn1p_y.c"
    break;

  case 196: /* BasicTypeId: TOK_NULL  */
#line 2054 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4266 "asn1p_y.c"
    break;

  case 197: /* BasicTypeId: TOK_REAL  */
#line 2055 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4272 "asn1p_y.c"
    break;

  case 198: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 2056 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4278 "asn1p_y.c"
    break;

  case 199: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 2057 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4284 "asn1p_y.c"
    break;

  case 200: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 2058 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4290 "asn1p_y.c"
    break;

  case 201: /* BasicTypeId: TOK_EXTERNAL  */
#line 2059 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4296 "asn1p_y.c"
    break;

  case 202: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 2060 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4302 "asn1p_y.c"
    break;

  case 203: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 2061 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4308 "asn1p_y.c"
    break;

  case 204: /* BasicTypeId: TOK_UTCTime  */
#line 2062 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4314 "asn1p_y.c"
    break;

  case 205: /* BasicTypeId: TOK_GeneralizedTime  */
#line 2063 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4320 "asn1p_y.c"
    break;

  case 206: /* BasicTypeId: TOK_TIME  */
#line 2064 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4326 "asn1p_y.c"
    break;

  case 207: /* BasicTypeId: TOK_DATE  */
#line 2065 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4332 "asn1p_y.c"
    break;

  case 208: /* BasicTypeId: TOK_TIME_OF_DAY  */
#line 2066 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4338 "asn1p_y.c"
    break;

  case 209: /* BasicTypeId: TOK_DATE_TIME  */
#line 2067 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4344 "asn1p_y.c"
    break;

  case 210: /* BasicTypeId: TOK_DURATION  */
#line 2068 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4350 "asn1p_y.c"
    break;

  case 213: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2077 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4356 "asn1p_y.c"
    break;

  case 214: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2078 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4362 "asn1p_y.c"
    break;

  case 215: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2079 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4368 "asn1p_y.c"
    break;

  case 216: /* BuiltinType: BasicTypeId  */
#line 2083 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4379 "asn1p_y.c"
    break;

  case 217: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2089 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4389 "asn1p_y.c"
    break;

  case 218: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2094 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4399 "asn1p_y.c"
    break;

  case 219: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2099 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4409 "asn1p_y.c"
    break;

  case 220: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2104 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4419 "asn1p_y.c"
    break;

  case 221: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2109 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4430 "asn1p_y.c"
    break;

  case 222: /* BasicString: TOK_BMPString  */
#line 2118 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4436 "asn1p_y.c"
    break;

  case 223: /* BasicString: TOK_GeneralString  */
#line 2119 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4445 "asn1p_y.c"
    break;

  case 224: /* BasicString: TOK_GraphicString  */
#line 2123 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4454 "asn1p_y.c"
    break;

  case 225: /* BasicString: TOK_IA5String  */
#line 2127 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4460 "asn1p_y.c"
    break;

  case 226: /* BasicString: TOK_ISO646String  */
#line 2128 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4466 "asn1p_y.c"
    break;

  case 227: /* BasicString: TOK_NumericString  */
#line 2129 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4472 "asn1p_y.c"
    break;

  case 228: /* BasicString: TOK_PrintableString  */
#line 2130 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4478 "asn1p_y.c"
    break;

  case 229: /* BasicString: TOK_T61String  */
#line 2131 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4487 "asn1p_y.c"
    break;

  case 230: /* BasicString: TOK_TeletexString  */
#line 2135 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4493 "asn1p_y.c"
    break;

  case 231: /* BasicString: TOK_UniversalString  */
#line 2136 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4499 "asn1p_y.c"
    break;

  case 232: /* BasicString: TOK_UTF8String  */
#line 2137 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4505 "asn1p_y.c"
    break;

  case 233: /* BasicString: TOK_VideotexString  */
#line 2138 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4514 "asn1p_y.c"
    break;

  case 234: /* BasicString: TOK_VisibleString  */
#line 2142 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4520 "asn1p_y.c"
    break;

  case 235: /* BasicString: TOK_ObjectDescriptor  */
#line 2143 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4526 "asn1p_y.c"
    break;

  case 240: /* optConstraint: %empty  */
#line 2155 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4532 "asn1p_y.c"
    break;

  case 242: /* optManyConstraints: %empty  */
#line 2160 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4538 "asn1p_y.c"
    break;

  case 244: /* optSizeOrConstraint: %empty  */
#line 2165 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4544 "asn1p_y.c"
    break;

  case 246: /* optSizeOrConstraint: SizeConstraint  */
#line 2167 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4552 "asn1p_y.c"
    break;

  case 247: /* Constraint: '(' ConstraintSpec ')'  */
#line 2173 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4560 "asn1p_y.c"
    break;

  case 249: /* ManyConstraints: ManyConstraints Constraint  */
#line 2180 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4572 "asn1p_y.c"
    break;

  case 253: /* ElementSetSpecs: "..."  */
#line 2194 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4581 "asn1p_y.c"
    break;

  case 255: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2199 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4592 "asn1p_y.c"
    break;

  case 256: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2205 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4605 "asn1p_y.c"
    break;

  case 258: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2217 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4613 "asn1p_y.c"
    break;

  case 260: /* Unions: Unions UnionMark Intersections  */
#line 2224 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4621 "asn1p_y.c"
    break;

  case 262: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2231 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4629 "asn1p_y.c"
    break;

  case 264: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2239 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4637 "asn1p_y.c"
    break;

  case 266: /* Elements: '(' ElementSetSpec ')'  */
#line 2246 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4650 "asn1p_y.c"
    break;

  case 267: /* SubtypeElements: SingleValue  */
#line 2257 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4661 "asn1p_y.c"
    break;

  case 268: /* SubtypeElements: ContainedSubtype  */
#line 2263 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4672 "asn1p_y.c"
    break;

  case 274: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2276 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 4684 "asn1p_y.c"
    break;

  case 275: /* VSElementSetSpecs: "..."  */
#line 2286 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4693 "asn1p_y.c"
    break;

  case 277: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2291 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4704 "asn1p_y.c"
    break;

  case 278: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2297 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 4717 "asn1p_y.c"
    break;

  case 280: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2309 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4725 "asn1p_y.c"
    break;

  case 282: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2316 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4733 "asn1p_y.c"
    break;

  case 284: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2323 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4741 "asn1p_y.c"
    break;

  case 286: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2330 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4749 "asn1p_y.c"
    break;

  case 288: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2337 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 4762 "asn1p_y.c"
    break;

  case 290: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2349 "asn1p_y.y"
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
#line 4777 "asn1p_y.c"
    break;

  case 291: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2363 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4785 "asn1p_y.c"
    break;

  case 292: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2368 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4793 "asn1p_y.c"
    break;

  case 293: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2373 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4803 "asn1p_y.c"
    break;

  case 294: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2378 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4817 "asn1p_y.c"
    break;

  case 295: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2390 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4829 "asn1p_y.c"
    break;

  case 297: /* LowerEndValue: TOK_MIN  */
#line 2400 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4838 "asn1p_y.c"
    break;

  case 299: /* UpperEndValue: TOK_MAX  */
#line 2407 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4847 "asn1p_y.c"
    break;

  case 301: /* BitStringValue: TOK_bstring  */
#line 2415 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4857 "asn1p_y.c"
    break;

  case 302: /* BitStringValue: TOK_hstring  */
#line 2420 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4867 "asn1p_y.c"
    break;

  case 303: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2428 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4877 "asn1p_y.c"
    break;

  case 304: /* ContainedSubtype: DefinedUntaggedType  */
#line 2434 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4887 "asn1p_y.c"
    break;

  case 305: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2446 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 4895 "asn1p_y.c"
    break;

  case 306: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2449 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 4905 "asn1p_y.c"
    break;

  case 310: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2457 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 4911 "asn1p_y.c"
    break;

  case 311: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2459 "asn1p_y.y"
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
#line 4928 "asn1p_y.c"
    break;

  case 312: /* TypeConstraints: NamedConstraint  */
#line 2472 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 4938 "asn1p_y.c"
    break;

  case 313: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2477 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 4947 "asn1p_y.c"
    break;

  case 314: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2483 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 4960 "asn1p_y.c"
    break;

  case 315: /* optPresenceConstraint: %empty  */
#line 2497 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 4966 "asn1p_y.c"
    break;

  case 316: /* optPresenceConstraint: PresenceConstraint  */
#line 2498 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 4972 "asn1p_y.c"
    break;

  case 317: /* PresenceConstraint: TOK_PRESENT  */
#line 2502 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 4980 "asn1p_y.c"
    break;

  case 318: /* PresenceConstraint: TOK_ABSENT  */
#line 2505 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 4988 "asn1p_y.c"
    break;

  case 319: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2508 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 4996 "asn1p_y.c"
    break;

  case 323: /* $@5: %empty  */
#line 2523 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5002 "asn1p_y.c"
    break;

  case 324: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2523 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5015 "asn1p_y.c"
    break;

  case 325: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2534 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5028 "asn1p_y.c"
    break;

  case 326: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2542 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5039 "asn1p_y.c"
    break;

  case 327: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2548 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5053 "asn1p_y.c"
    break;

  case 328: /* ConstraintRangeSpec: ".."  */
#line 2560 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5059 "asn1p_y.c"
    break;

  case 329: /* ConstraintRangeSpec: ".." '<'  */
#line 2561 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5065 "asn1p_y.c"
    break;

  case 330: /* ConstraintRangeSpec: '<' ".."  */
#line 2562 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5071 "asn1p_y.c"
    break;

  case 331: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2563 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5077 "asn1p_y.c"
    break;

  case 332: /* TableConstraint: SimpleTableConstraint  */
#line 2566 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5085 "asn1p_y.c"
    break;

  case 333: /* TableConstraint: ComponentRelationConstraint  */
#line 2569 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5093 "asn1p_y.c"
    break;

  case 334: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2578 "asn1p_y.y"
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
#line 5111 "asn1p_y.c"
    break;

  case 335: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2594 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5119 "asn1p_y.c"
    break;

  case 336: /* AtNotationList: AtNotationElement  */
#line 2600 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5130 "asn1p_y.c"
    break;

  case 337: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2606 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5143 "asn1p_y.c"
    break;

  case 338: /* AtNotationElement: '@' ComponentIdList  */
#line 2620 "asn1p_y.y"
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
#line 5159 "asn1p_y.c"
    break;

  case 339: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2631 "asn1p_y.y"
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
#line 5176 "asn1p_y.c"
    break;

  case 340: /* ComponentIdList: Identifier  */
#line 2647 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5184 "asn1p_y.c"
    break;

  case 341: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2650 "asn1p_y.y"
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
#line 5200 "asn1p_y.c"
    break;

  case 342: /* optMarker: %empty  */
#line 2670 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5209 "asn1p_y.c"
    break;

  case 343: /* optMarker: Marker  */
#line 2674 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5215 "asn1p_y.c"
    break;

  case 344: /* Marker: TOK_OPTIONAL  */
#line 2678 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5224 "asn1p_y.c"
    break;

  case 345: /* Marker: TOK_DEFAULT Value  */
#line 2682 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5233 "asn1p_y.c"
    break;

  case 346: /* IdentifierList: IdentifierElement  */
#line 2689 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5243 "asn1p_y.c"
    break;

  case 347: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2694 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5252 "asn1p_y.c"
    break;

  case 348: /* IdentifierElement: Identifier  */
#line 2700 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5264 "asn1p_y.c"
    break;

  case 349: /* NamedNumberList: NamedNumber  */
#line 2709 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5274 "asn1p_y.c"
    break;

  case 350: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2714 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5283 "asn1p_y.c"
    break;

  case 351: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2721 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5296 "asn1p_y.c"
    break;

  case 352: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2729 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5309 "asn1p_y.c"
    break;

  case 353: /* NamedBitList: NamedBit  */
#line 2739 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5319 "asn1p_y.c"
    break;

  case 354: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2744 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5328 "asn1p_y.c"
    break;

  case 355: /* NamedBit: Identifier '(' "number" ')'  */
#line 2751 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5341 "asn1p_y.c"
    break;

  case 356: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2759 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5354 "asn1p_y.c"
    break;

  case 357: /* Enumerations: UniverationList  */
#line 2769 "asn1p_y.y"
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
#line 5372 "asn1p_y.c"
    break;

  case 358: /* UniverationList: UniverationElement  */
#line 2784 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5382 "asn1p_y.c"
    break;

  case 359: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2789 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5391 "asn1p_y.c"
    break;

  case 360: /* UniverationElement: Identifier  */
#line 2796 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5403 "asn1p_y.c"
    break;

  case 361: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2803 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5416 "asn1p_y.c"
    break;

  case 362: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2811 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5429 "asn1p_y.c"
    break;

  case 363: /* UniverationElement: SignedNumber  */
#line 2819 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5441 "asn1p_y.c"
    break;

  case 364: /* UniverationElement: "..."  */
#line 2826 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5454 "asn1p_y.c"
    break;

  case 365: /* SignedNumber: "number"  */
#line 2837 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5463 "asn1p_y.c"
    break;

  case 366: /* SignedNumber: "negative number"  */
#line 2841 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5472 "asn1p_y.c"
    break;

  case 367: /* RealValue: TOK_realnumber  */
#line 2848 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5481 "asn1p_y.c"
    break;

  case 368: /* optTag: %empty  */
#line 2879 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5487 "asn1p_y.c"
    break;

  case 369: /* optTag: Tag optJerInstructions  */
#line 2880 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5496 "asn1p_y.c"
    break;

  case 370: /* optTag: TOK_jer_base64 optTag  */
#line 2884 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5506 "asn1p_y.c"
    break;

  case 371: /* optTag: TOK_jer_instruction optTag  */
#line 2889 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5516 "asn1p_y.c"
    break;

  case 372: /* optJerInstructions: %empty  */
#line 2897 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5522 "asn1p_y.c"
    break;

  case 373: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 2898 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5532 "asn1p_y.c"
    break;

  case 374: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 2903 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5542 "asn1p_y.c"
    break;

  case 375: /* Tag: TagTypeValue TagPlicit  */
#line 2911 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5551 "asn1p_y.c"
    break;

  case 376: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 2918 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5560 "asn1p_y.c"
    break;

  case 377: /* TagClass: %empty  */
#line 2924 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5566 "asn1p_y.c"
    break;

  case 378: /* TagClass: TOK_UNIVERSAL  */
#line 2925 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5572 "asn1p_y.c"
    break;

  case 379: /* TagClass: TOK_APPLICATION  */
#line 2926 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5578 "asn1p_y.c"
    break;

  case 380: /* TagClass: TOK_PRIVATE  */
#line 2927 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5584 "asn1p_y.c"
    break;

  case 381: /* TagPlicit: %empty  */
#line 2931 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5590 "asn1p_y.c"
    break;

  case 382: /* TagPlicit: TOK_IMPLICIT  */
#line 2932 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5596 "asn1p_y.c"
    break;

  case 383: /* TagPlicit: TOK_EXPLICIT  */
#line 2933 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5602 "asn1p_y.c"
    break;

  case 384: /* TypeRefName: TOK_typereference  */
#line 2937 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5611 "asn1p_y.c"
    break;

  case 385: /* TypeRefName: TOK_capitalreference  */
#line 2941 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5620 "asn1p_y.c"
    break;

  case 386: /* optIdentifier: %empty  */
#line 2949 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5626 "asn1p_y.c"
    break;

  case 387: /* optIdentifier: Identifier  */
#line 2950 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5634 "asn1p_y.c"
    break;

  case 388: /* Identifier: "identifier"  */
#line 2956 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5643 "asn1p_y.c"
    break;

  case 389: /* IdentifierAsReference: Identifier  */
#line 2963 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5653 "asn1p_y.c"
    break;

  case 390: /* IdentifierAsValue: IdentifierAsReference  */
#line 2970 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5661 "asn1p_y.c"
    break;


#line 5665 "asn1p_y.c"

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

#line 2974 "asn1p_y.y"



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


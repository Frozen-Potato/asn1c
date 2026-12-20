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

extern int asn1p_name_line(const char *);
/*
 * The expression of an assignment that only names another type (CE, W { Q })
 * is made after the token that follows it is read: its line is the one of the
 * assignment (the name of the left side).
 */
static void
assignment_line(asn1p_expr_t *expr, const char *name) {
	int line = asn1p_name_line(name);
	if(line > 0 && expr->expr_type == A1TC_REFERENCE
	   && expr->meta_type == AMT_TYPEREF && !expr->constraints
	   && expr->tag.tag_class == TC_NOCLASS)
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


#line 226 "asn1p_y.c"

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
  YYSYMBOL_ComponentType = 174,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 175,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeType = 176,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 177,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 178,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 179,                /* FieldSpec  */
  YYSYMBOL_ClassField = 180,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 181,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 182,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 183,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 184,               /* WithSyntax  */
  YYSYMBOL_185_3 = 185,                    /* $@3  */
  YYSYMBOL_WithSyntaxList = 186,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 187,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 188,    /* ExtensionAndException  */
  YYSYMBOL_Type = 189,                     /* Type  */
  YYSYMBOL_TaggedType = 190,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 191,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 192,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 193,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 194,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 195, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 196,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 197,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 198,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 199, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 200, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 201,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 202,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 203,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 204,          /* ValueAssignment  */
  YYSYMBOL_Value = 205,                    /* Value  */
  YYSYMBOL_NonContainingValue = 206,       /* NonContainingValue  */
  YYSYMBOL_207_4 = 207,                    /* $@4  */
  YYSYMBOL_SimpleValue = 208,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 209,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 210, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 211,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 212,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 213,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 214, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 215,              /* BuiltinType  */
  YYSYMBOL_BasicString = 216,              /* BasicString  */
  YYSYMBOL_UnionMark = 217,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 218,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 219,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 220,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 221,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 222,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 223,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 224,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 225,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 226,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 227,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 228,                   /* Unions  */
  YYSYMBOL_Intersections = 229,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 230,     /* IntersectionElements  */
  YYSYMBOL_Elements = 231,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 232,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 233,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 234,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 235,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 236,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 237,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 238,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 239,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 240,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 241,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 242,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 243,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 244,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 245,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 246,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 247,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 248,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 249,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 250,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 251,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 252,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 253,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 254,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 255,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 256,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 257,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 258,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 259,    /* UserDefinedConstraint  */
  YYSYMBOL_260_5 = 260,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 261,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 262,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 263,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 264,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 265, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 266,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 267,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 268,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 269,                /* optMarker  */
  YYSYMBOL_Marker = 270,                   /* Marker  */
  YYSYMBOL_IdentifierList = 271,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 272,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 273,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 274,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 275,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 276,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 277,             /* Enumerations  */
  YYSYMBOL_UniverationList = 278,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 279,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 280,             /* SignedNumber  */
  YYSYMBOL_RealValue = 281,                /* RealValue  */
  YYSYMBOL_optTag = 282,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 283,       /* optJerInstructions  */
  YYSYMBOL_Tag = 284,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 285,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 286,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 287,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 288,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 289,            /* optIdentifier  */
  YYSYMBOL_Identifier = 290,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 291,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 292         /* IdentifierAsValue  */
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
#define YYLAST   1276

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  135
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  158
/* YYNRULES -- Number of rules.  */
#define YYNRULES  397
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  630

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
       0,   487,   487,   490,   496,   501,   518,   518,   548,   549,
     553,   556,   562,   568,   577,   581,   585,   595,   596,   605,
     608,   617,   620,   623,   626,   630,   653,   654,   663,   676,
     679,   696,   703,   717,   724,   730,   742,   755,   756,   759,
     769,   775,   776,   779,   784,   791,   792,   803,   814,   819,
     826,   832,   838,   848,   849,   861,   864,   867,   875,   880,
     887,   893,   899,   908,   911,   918,   947,   957,   965,   991,
    1024,  1031,  1047,  1054,  1062,  1073,  1086,  1091,  1096,  1101,
    1107,  1116,  1121,  1128,  1129,  1135,  1143,  1151,  1165,  1165,
    1193,  1194,  1197,  1202,  1206,  1216,  1223,  1229,  1236,  1242,
    1247,  1254,  1259,  1262,  1269,  1279,  1280,  1284,  1291,  1301,
    1310,  1320,  1332,  1347,  1372,  1400,  1412,  1422,  1433,  1443,
    1454,  1476,  1487,  1499,  1500,  1507,  1527,  1544,  1545,  1552,
    1551,  1560,  1564,  1571,  1575,  1584,  1588,  1594,  1602,  1611,
    1622,  1625,  1634,  1656,  1678,  1703,  1710,  1729,  1730,  1733,
    1734,  1740,  1746,  1752,  1764,  1776,  1782,  1794,  1809,  1817,
    1825,  1836,  1847,  1869,  1877,  1886,  1890,  1895,  1904,  1909,
    1914,  1922,  1945,  1953,  1964,  1965,  1974,  1975,  1976,  1984,
    1984,  1992,  1997,  2002,  2007,  2008,  2009,  2010,  2014,  2016,
    2022,  2040,  2064,  2078,  2096,  2101,  2106,  2114,  2123,  2138,
    2139,  2145,  2146,  2147,  2148,  2149,  2150,  2151,  2152,  2153,
    2154,  2155,  2156,  2157,  2158,  2159,  2160,  2161,  2162,  2169,
    2170,  2171,  2175,  2181,  2186,  2191,  2196,  2201,  2210,  2211,
    2215,  2219,  2220,  2221,  2222,  2223,  2227,  2228,  2229,  2230,
    2234,  2235,  2242,  2242,  2243,  2243,  2247,  2248,  2252,  2253,
    2257,  2258,  2259,  2265,  2271,  2272,  2281,  2281,  2283,  2286,
    2290,  2291,  2297,  2308,  2309,  2315,  2316,  2322,  2323,  2330,
    2331,  2337,  2338,  2349,  2355,  2361,  2362,  2364,  2365,  2366,
    2368,  2378,  2382,  2383,  2389,  2398,  2407,  2408,  2414,  2415,
    2421,  2422,  2428,  2429,  2435,  2436,  2447,  2448,  2462,  2467,
    2472,  2477,  2489,  2498,  2499,  2505,  2506,  2511,  2514,  2519,
    2527,  2533,  2545,  2548,  2554,  2555,  2555,  2556,  2558,  2571,
    2576,  2582,  2596,  2597,  2601,  2604,  2607,  2615,  2616,  2617,
    2622,  2621,  2633,  2641,  2647,  2659,  2660,  2661,  2662,  2665,
    2668,  2677,  2693,  2699,  2705,  2719,  2730,  2746,  2749,  2769,
    2773,  2777,  2781,  2788,  2793,  2799,  2808,  2813,  2820,  2828,
    2838,  2843,  2850,  2858,  2868,  2883,  2888,  2895,  2902,  2910,
    2918,  2925,  2936,  2940,  2947,  2978,  2979,  2983,  2988,  2996,
    2997,  3002,  3010,  3017,  3023,  3024,  3025,  3026,  3030,  3031,
    3032,  3036,  3040,  3048,  3049,  3055,  3062,  3069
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
  "ComponentTypeLists", "ComponentType", "AlternativeTypeLists",
  "AlternativeType", "ObjectClass", "optUNIQUE", "FieldSpec", "ClassField",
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

#define YYPACT_NINF (-417)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-393)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     110,  -417,  -417,   288,    61,   288,  -417,  -417,   288,  -417,
    -417,   -48,    44,    -2,  -417,  -417,  -417,  -417,    58,  -417,
     -35,   261,  -417,  -417,    97,    74,    75,   125,   169,   142,
     268,   261,  -417,   151,  -417,  -417,  -417,  -417,  -417,   262,
    -417,  -417,    76,    79,   248,  -417,   272,  -417,   191,  -417,
     201,  -417,   200,  -417,  -417,   257,  1085,  -417,  -417,  -417,
     346,   222,  -417,   233,   346,  -417,   -10,  -417,   240,  -417,
    -417,   352,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,
    -417,  -417,  -417,  -417,  -417,  1085,  -417,  -417,  -417,  -417,
    -417,    25,   249,  -417,  -417,  -417,  -417,   288,   346,   255,
     308,  -417,   147,   177,   177,  1023,   148,   383,  -417,  1168,
     221,    12,  1023,   427,   -48,  -417,  -417,  -417,   318,  -417,
    -417,  -417,  -417,   266,   280,   360,   456,   421,  -417,   425,
     410,  -417,  -417,  -417,   451,   412,  -417,  -417,   465,   423,
    -417,   485,   459,  -417,  -417,   130,   188,  -417,  -417,  -417,
    -417,   132,  -417,   426,   429,  -417,    52,  -417,  -417,  -417,
    -417,  1168,  -417,  -417,  -417,  -417,   543,   435,   433,   441,
    -417,   221,   221,  -417,  -417,  -417,  -417,   281,   407,  -417,
    -417,   353,   288,   523,    34,   531,   449,  -417,   139,  -417,
     112,   367,   562,  -417,  -417,   429,    22,   588,   495,  -417,
    -417,    22,   496,    16,  1023,   346,  -417,  -417,   429,  -417,
    -417,   461,   450,   445,   705,  -417,  -417,  -417,   177,  -417,
    -417,  -417,  -417,  -417,  -417,  -417,  -417,   452,   453,   407,
    -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,
    -417,  -417,   457,    78,  -417,   325,   113,   304,  -417,  -417,
    -417,  -417,   455,  -417,  -417,  -417,  -417,   314,  -417,  -417,
     562,   562,   454,   319,  -417,  -417,  -417,  -417,   177,  -417,
     464,   462,  -417,  -417,   468,  -417,   322,  -417,   470,  -417,
     498,   484,   466,  -417,  -417,    40,   177,   479,   480,   499,
     546,   177,   547,   429,   177,  -417,   279,   602,   359,  -417,
     288,   828,   429,  -417,  -417,   487,  -417,  -417,   502,   297,
     341,  -417,   503,  -417,  -417,  -417,  -417,  -417,   -34,   -21,
    -417,  -417,  -417,  -417,  -417,  -417,   504,  -417,   562,   507,
     562,   147,   628,  -417,  -417,  -417,  -417,   508,  -417,   339,
    -417,  -417,  -417,  -417,   221,   505,   346,  -417,   524,   407,
     510,   726,  -417,   511,   512,   297,   341,  -417,   527,  -417,
     637,   562,   562,  -417,   228,   407,  -417,  -417,   461,   252,
    -417,   177,  -417,    40,   429,    40,     8,    40,   224,   539,
     539,     8,    40,   533,   353,   448,  -417,   562,  -417,   357,
    -417,   519,   447,  -417,   139,  1168,   429,  -417,  -417,   112,
     447,  -417,   562,   447,   177,  -417,    47,   407,  -417,  -417,
    -417,    40,   346,   415,   951,   525,   598,   407,  -417,  -417,
    -417,  -417,  -417,   429,   526,   528,   530,  -417,  -417,   532,
    -417,  -417,   951,  -417,  -417,   951,   951,   517,   536,   607,
     522,   177,  -417,  -417,   177,  -417,  -417,   435,   228,  -417,
     461,  1168,   407,  -417,  -417,   849,  -417,   726,   534,  -417,
     540,   849,   849,   849,   407,  -417,  -417,  -417,   646,  -417,
    -417,  -417,   371,   461,   448,    39,  -417,  -417,   429,  -417,
     469,  -417,  -417,    40,    68,  -417,    40,    40,  -417,  -417,
     564,  -417,  -417,  -417,  -417,  -417,  -417,   562,   439,  -417,
    -417,  -417,  -417,  -417,  -417,  -417,   541,   542,  -417,   545,
     548,  -417,    95,  -417,  -417,  -417,  -417,  -417,   631,  -417,
    -417,  -417,    43,  -417,  -417,  -417,  -417,  -417,   538,   341,
    -417,  -417,  -417,   535,  -417,  -417,  -417,    24,   374,  -417,
    -417,  -417,  -417,   646,  -417,  -417,  -417,  -417,  -417,  -417,
     544,   341,  -417,  -417,  -417,  -417,  -417,   376,   455,  -417,
    -417,  -417,  -417,    40,  -417,  -417,   550,  -417,   549,   551,
    -417,  -417,  -417,  -417,    29,   228,   407,   555,   386,  -417,
    -417,   429,   828,  -417,   562,   554,  -417,  -417,   522,  -417,
    -417,   726,  -417,  -417,  -417,  -417,  -417,  -417,   646,  -417,
     562,  -417,   562,   213,  -417,  -417,   554,   562,  -417,  -417,
      57,   388,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,
    -417,    57,    81,  -417,  -417,  -417,    18,  -417,  -417,  -417
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   391,   392,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   395,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     228,     0,   229,   230,   231,   232,   233,   241,   234,   235,
     236,   237,   238,   239,   240,    28,    29,    33,    31,    32,
      36,   375,   375,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   375,   375,   375,     0,   384,     0,   140,     0,
     379,   388,     0,     0,    45,    49,    51,    34,     0,    71,
      70,   377,   378,   158,   159,     0,   155,     0,   201,     0,
       0,   213,   215,   216,     0,   220,   207,   211,     0,   219,
     202,     0,     0,   203,   206,   250,   250,   212,   214,   210,
     148,     0,    74,     0,   248,   147,    66,   222,   218,   149,
     217,     0,    76,   386,   387,   385,     0,     0,   158,   159,
     141,   379,   379,   376,   390,   389,   382,     0,     0,    46,
      47,     0,     0,     0,     0,     0,   221,   209,   375,   208,
       0,     0,     0,   205,   204,     0,   375,     0,     0,   251,
     252,   375,     0,   375,     0,     0,   143,   254,   249,    68,
      69,     0,     0,     0,     0,    64,   380,   381,   375,   308,
     194,   309,   372,   373,   374,   195,   196,     0,     0,     0,
     182,   181,   183,   179,   172,   174,   176,   177,   186,   187,
     184,   185,   396,   397,   188,   375,   375,     0,   107,   160,
     166,   167,   162,   163,   165,   161,   227,     0,   353,   355,
       0,     0,   137,     0,    99,   102,   103,   145,   375,   371,
       0,   364,   365,   370,   367,   157,     0,   356,     0,   299,
       0,     0,    91,    92,    98,   349,   375,   158,   159,     0,
       0,   375,     0,     0,   375,   304,     0,     0,     0,   259,
     179,     0,   248,   311,   307,     0,   256,   258,   260,   263,
     265,   267,   269,   271,   275,   276,   278,   279,     0,   273,
     274,   277,   257,   327,   329,   328,   339,   340,   393,     0,
     393,   375,     0,    75,    78,    77,   255,   181,    88,     0,
      81,    83,    85,    86,   379,   396,     0,   383,     0,     0,
     281,     0,   296,     0,   282,   286,   288,   290,   292,   294,
       0,     0,     0,   175,     0,     0,   190,   191,     0,   171,
     168,   375,   110,   349,   123,   349,   349,   349,   171,   105,
     105,   349,   349,   127,     0,     0,   226,     0,   156,     0,
     360,     0,     0,   150,   375,     0,   248,   101,   224,     0,
       0,   223,     0,     0,   375,   151,   375,     0,   351,    96,
     350,   349,     0,     0,     0,     0,   332,     0,   298,   310,
     300,   301,   280,     0,     0,     0,     0,   142,   253,     0,
     242,   243,     0,   244,   245,     0,     0,   335,     0,     0,
       0,   375,   394,   152,   375,    73,    72,     0,     0,    67,
       0,     0,     0,    80,    79,     0,   297,     0,     0,    63,
       0,     0,     0,     0,     0,   192,   193,   199,   180,   197,
     200,   178,     0,     0,     0,   349,   111,   121,   124,   119,
       0,   118,   122,   349,   105,   106,   349,   349,   116,   117,
       0,   104,   128,   108,   164,   354,   225,     0,     0,   138,
     139,   396,   100,   146,   144,   366,     0,     0,   357,     0,
       0,    97,   375,    93,   352,    95,   264,   330,     0,   333,
     314,   312,     0,   313,   315,   316,   341,   272,   261,   266,
     268,   270,   336,   337,   306,   302,   305,     0,     0,   343,
     145,   145,    65,    89,    82,    84,    87,   287,   285,   295,
     283,   289,   291,   293,   173,   198,   189,     0,   125,   120,
     169,   170,   113,   349,   115,   112,     0,   361,     0,     0,
     369,   368,   359,   358,     0,     0,     0,     0,     0,   319,
     397,   246,     0,   338,     0,   345,   347,   342,     0,   153,
     154,     0,   126,   114,   129,   362,   363,    94,   331,   334,
       0,   317,     0,   322,   247,   262,   346,     0,   344,   284,
       0,     0,   320,   325,   326,   324,   321,   323,   348,   133,
     134,     0,     0,   131,   135,   318,     0,   130,   132,   136
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -417,  -417,   658,   265,  -417,  -417,   561,  -417,   659,  -417,
    -417,   653,  -417,  -417,  -417,   600,  -417,  -417,  -417,  -417,
    -417,   622,  -417,   589,  -417,  -417,  -417,   629,   243,  -417,
     -96,  -417,   579,   488,  -265,   244,  -417,   492,   183,   290,
    -417,   305,   369,  -323,  -417,   317,   458,  -417,  -417,  -417,
    -417,    77,  -275,  -177,   -30,  -417,  -417,   -82,  -176,  -417,
     -17,   307,  -417,   515,   229,   323,  -291,   463,   478,  -417,
    -211,  -170,  -417,  -210,  -206,  -417,  -416,  -417,  -417,  -417,
    -417,    51,   356,  -342,  -417,  -266,   580,  -142,   -49,  -417,
    -417,  -417,  -299,  -417,   293,   292,  -213,  -190,  -417,  -341,
    -417,   267,   269,  -253,  -417,  -417,   381,  -417,  -417,  -417,
    -417,   294,  -417,  -417,  -417,  -417,  -417,  -417,  -417,   146,
     145,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,  -417,
    -417,  -417,   144,   164,   -73,  -417,  -417,   362,  -417,   348,
    -417,   256,  -417,  -417,   355,  -173,  -417,   -83,  -146,   -90,
    -417,  -417,  -417,   -14,   422,   -12,  -340,  -315
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     180,    65,    66,    67,    46,    47,    50,    51,   215,    87,
     302,    88,   151,   152,   339,   340,   448,   281,   282,   283,
     263,   264,   119,   486,   247,   248,   373,   374,   491,   492,
     610,   622,   623,   284,   107,   108,   303,   341,   285,   395,
     396,   154,   155,   156,   252,   253,   254,   376,   377,    89,
     234,   304,   364,   236,   237,   238,   468,   469,   157,   158,
     159,   160,   432,   435,   603,   206,   198,   207,   208,   305,
     306,   307,   308,   309,   310,   311,   312,   352,   353,   354,
     355,   356,   357,   358,   359,   314,   315,   316,   317,   318,
     535,   319,   239,   320,   321,   521,   523,   524,   525,   578,
     579,   616,   617,   322,   323,   575,   324,   439,   325,   326,
     327,   538,   539,   585,   409,   410,   257,   258,   276,   277,
     389,   390,   270,   271,   272,   240,   241,   109,   173,   110,
     111,   166,   176,     7,   441,   242,   243,   244
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   342,   426,   199,   199,   343,    20,   313,   235,   150,
     458,   265,   266,   150,   462,   161,   150,   273,   363,   331,
     121,   122,   161,   153,   619,   216,   217,   170,   102,    52,
     153,    53,   543,    15,   597,    15,   427,   250,   251,   620,
      21,    68,    91,    69,    92,    15,    52,    97,    53,   407,
      68,   512,    69,   279,    15,    15,    16,   487,    15,   235,
     280,     9,   113,   619,   174,   150,   336,   209,   210,    15,
      16,    91,   120,    92,    12,   175,   250,   251,   620,   212,
     407,   407,   437,   114,    68,   280,    69,   619,   408,    24,
      15,   162,   397,   366,   367,  -303,     1,     2,   162,   438,
     250,   251,   620,   472,    48,   267,    15,    90,   150,    33,
     411,   313,  -303,   267,   161,   150,   548,    98,   267,   408,
     408,   344,   153,    15,   222,   223,   -26,     1,     2,    43,
     504,   378,   370,   280,   103,   104,    90,   480,   456,   262,
     103,   104,    34,   103,   104,   -90,   106,   105,   621,   629,
      15,   418,   106,   584,   471,   106,   406,   256,   342,   598,
     577,   563,   343,   197,   262,   103,   104,    17,   249,   255,
     485,    35,   259,   332,   211,   163,   268,   106,   274,   235,
     278,    22,   580,   118,   286,   267,   499,   621,   360,   286,
     162,   334,   197,   335,   506,   235,   514,   509,   451,   345,
     368,   516,   547,   267,   627,    49,   519,   581,   557,   462,
     553,   621,   262,   103,   104,   375,   380,   265,   266,   500,
       3,    36,   195,   531,   313,   106,   273,   507,   511,   269,
     510,   103,   104,    37,   164,   467,   613,   235,    38,    15,
     342,   546,   313,   106,   343,   313,   313,   235,   388,   391,
     609,   165,   196,   554,   197,   203,   262,   103,   104,   204,
     580,   416,   580,   342,   419,   103,   104,   343,    15,   106,
      10,    39,   150,    10,     1,     2,    41,   106,   344,    25,
     195,   520,   235,   605,   421,   581,   425,   581,   420,    26,
      15,    42,   569,   614,   235,   103,   104,   615,    54,   150,
     477,   446,   479,   481,   482,     1,     2,   106,   488,   489,
     201,   267,   197,    27,    62,    28,   442,    58,   442,   624,
     475,   267,    61,   267,    29,   478,   483,    59,    60,   484,
     624,   624,   453,   336,   454,   624,   336,    55,   515,   171,
     172,   476,   336,   369,   370,    94,   473,   628,   197,   465,
     466,   628,   470,   474,   150,   150,   345,    15,   540,    95,
     344,   541,    99,     1,     2,   599,   371,   103,   104,   545,
     100,   112,   245,   246,   473,   259,   197,   150,   116,   106,
     501,   474,   268,   344,   168,   169,   167,   274,   501,  -391,
     278,   501,   313,  -391,   286,   182,   423,   424,   249,   255,
     465,   466,   559,  -392,   218,   372,   235,  -392,   204,   183,
     562,   430,   431,   564,   565,   219,   220,   221,    15,   222,
     223,   224,   225,   226,   227,   228,    15,   383,   117,   267,
     178,   384,     1,     2,   250,   251,   470,   386,   345,   604,
     181,   387,   393,   103,   104,   401,   394,   229,  -109,   402,
      15,   568,  -109,   433,   434,   106,   227,   228,    15,   222,
     223,   345,   449,   230,   227,   228,   450,   250,   251,   219,
     220,   221,    15,   222,   223,   224,   225,   226,   287,   288,
     496,   231,   184,   125,   497,   391,   501,   126,   560,   561,
     593,   127,    70,   128,   556,   129,   130,   587,   450,   592,
     286,   588,   185,   450,   131,   132,   133,   232,   134,   601,
     501,   625,   135,   602,   186,   602,   136,   230,   187,   137,
      72,    73,    74,   589,   590,   586,   200,   200,   138,   233,
     139,    75,   188,   189,   190,   337,    76,   141,    77,   142,
       1,     2,   250,   251,   191,   192,    78,   193,   143,   144,
     145,   146,   194,   197,   205,   213,    79,   214,    80,   147,
     148,   232,   182,   470,   260,    81,   149,    82,    83,    84,
     183,   261,   586,    15,   328,   330,   347,   404,   346,   415,
     417,   361,   362,   338,   385,   365,   392,   398,   501,   399,
     501,   106,   400,   406,   403,   618,   219,   220,   221,    15,
     222,   223,   224,   225,   226,   287,   288,   405,   412,   413,
     414,   422,   428,   289,   436,   219,   220,   221,    15,   222,
     223,   224,   225,   226,   227,   228,   440,   290,   291,   429,
     443,   447,  -202,   452,   459,   455,   292,   457,   463,   460,
     464,   485,   490,   498,   230,   293,   518,   517,   522,   528,
     532,   526,   533,   555,   294,   527,   537,   550,   566,   549,
     295,     8,   231,   230,   576,   582,   570,   571,   583,   296,
     572,   591,   594,   573,   595,   179,   596,    23,   534,   297,
     195,   231,   600,   607,    40,   101,    96,   115,   232,    93,
     542,   177,   333,   329,   544,   574,   513,   298,   626,   502,
     445,   493,   503,   558,   379,   299,   275,   232,   494,   381,
     300,   461,   301,   219,   220,   221,    15,   222,   223,   224,
     225,   226,   287,   288,   382,   529,   202,   530,   551,   233,
     348,   552,   608,   536,   219,   220,   221,    15,   222,   223,
     224,   225,   226,   287,   288,   349,   611,   612,   606,   495,
     508,   348,   444,   567,   505,     0,     0,     0,     0,     0,
       0,   230,   293,     0,     0,     0,   349,     0,     0,     0,
       0,   294,     0,     0,     0,     0,     0,   295,     0,   231,
       0,     0,   230,   293,     0,     0,   296,     0,     0,     0,
       0,     0,   294,     0,     0,     0,   297,   195,   295,     0,
     231,     0,     0,     0,     0,   232,     0,   296,     0,     0,
       0,     0,     0,     0,   298,     0,     0,   297,   195,     0,
       0,     0,   350,     0,     0,     0,   232,   233,     0,   351,
       0,     0,     0,     0,     0,   298,   219,   220,   221,    15,
     222,   223,   224,   225,   226,   287,   288,     0,   233,     0,
     351,     0,     0,   289,     0,     0,     0,   219,   220,   221,
      15,   222,   223,   224,   225,   226,   287,   288,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   230,   293,     0,     0,     0,   349,
       0,     0,     0,     0,   294,     0,     0,     0,     0,     0,
     295,     0,   231,     0,     0,   230,   293,     0,     0,   296,
       0,     0,     0,     0,     0,   294,     0,     0,     0,   297,
     195,   295,     0,   231,     0,     0,     0,     0,   232,     0,
     296,     0,     0,     0,     0,     0,     0,   298,     0,     0,
     297,   195,     0,     0,     0,     0,     0,     0,     0,   232,
     233,     0,   301,     0,     0,     0,     0,     0,   298,   219,
     220,   221,    15,   222,   223,   224,   225,   226,   287,   288,
       0,   233,     0,   351,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   230,   293,     0,
       0,     0,     0,     0,     0,     0,     0,   294,     0,     0,
       0,     0,     0,   295,     0,   231,     0,     0,     0,     0,
       0,     0,   296,     0,     0,     0,     0,     0,     0,     0,
     123,   124,   297,   195,     0,   125,     0,     0,     0,   126,
       0,   232,     0,   127,    70,   128,     0,   129,   130,     0,
     298,     0,     0,     0,     0,     0,   131,   132,   133,     0,
     134,     0,     0,   233,   135,   301,     0,     0,   136,     0,
       0,   137,    72,    73,    74,     0,     0,     0,     0,     0,
     138,     0,   139,    75,     0,     0,    15,   140,    76,   141,
      77,   142,     1,     2,     0,     0,     0,     0,    78,     0,
     143,   144,   145,   146,     0,     0,    70,     0,    79,     0,
      80,   147,   148,     0,     0,     0,     0,    81,   149,    82,
      83,    84,     0,     0,    71,     0,     0,     0,     0,     0,
       0,     0,     0,     0,    72,    73,    74,     0,     0,     0,
       0,     0,     0,   106,     0,    75,     0,     0,     0,     0,
      76,     0,    77,     0,     0,     0,     0,     0,     0,     0,
      78,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      79,     0,    80,     0,     0,   168,   169,     0,     0,    81,
     125,    82,    83,    84,   126,     0,     0,     0,   127,    70,
     128,     0,   129,   130,     0,     0,     0,     0,     0,     0,
       0,   131,   132,   133,     0,   134,     0,     0,     0,   135,
       0,     0,     0,   136,     0,     0,   137,    72,    73,    74,
       0,     0,     0,     0,     0,   138,     0,   139,    75,     0,
       0,     0,   140,    76,   141,    77,   142,     0,     0,     0,
       0,     0,     0,    78,     0,   143,   144,   145,   146,     0,
       0,     0,     0,    79,     0,    80,   147,   148,     0,     0,
       0,     0,    81,   149,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   211,   301,   145,   146,   211,    18,   197,   178,   105,
     351,   188,   188,   109,   356,   105,   112,   190,   229,     3,
     103,   104,   112,   105,     6,   171,   172,   109,     3,    43,
     112,    43,   448,    11,     5,    11,   302,    19,    20,    21,
      42,    55,    56,    55,    56,    11,    60,    57,    60,    41,
      64,     4,    64,   195,    11,    11,    12,   380,    11,   229,
      38,     0,    92,     6,    52,   161,   208,    15,    16,    11,
      12,    85,   102,    85,   122,    63,    19,    20,    21,   161,
      41,    41,   116,    97,    98,    38,    98,     6,    80,   124,
      11,   105,   268,    15,    16,   116,    17,    18,   112,   133,
      19,    20,    21,   368,    25,   188,    11,    56,   204,    12,
     286,   301,   133,   196,   204,   211,   457,   127,   201,    80,
      80,   211,   204,    11,    12,    13,    50,    17,    18,    53,
     396,    18,    19,    38,   118,   119,    85,   129,   349,   117,
     118,   119,    68,   118,   119,   123,   130,   122,   130,   131,
      11,   293,   130,   129,   365,   130,   127,   123,   368,   575,
     117,   484,   368,   124,   117,   118,   119,   123,   182,   183,
     102,    96,   184,   203,   122,    27,   188,   130,   190,   349,
     192,   123,   522,    36,   196,   268,   392,   130,   218,   201,
     204,   205,   124,   205,   400,   365,   407,   403,   344,   211,
     122,   414,   455,   286,   123,   126,   417,   522,   473,   551,
     463,   130,   117,   118,   119,   245,   246,   394,   394,   392,
     110,    96,    92,   436,   414,   130,   399,   400,   404,   117,
     403,   118,   119,    64,    86,     7,    23,   407,    96,    11,
     450,   452,   432,   130,   450,   435,   436,   417,   260,   261,
     591,   103,   122,   464,   124,   123,   117,   118,   119,   127,
     600,   291,   602,   473,   294,   118,   119,   473,    11,   130,
       5,     3,   368,     8,    17,    18,   125,   130,   368,    18,
      92,   423,   452,   582,   296,   600,   300,   602,     9,    28,
      11,    29,   498,    80,   464,   118,   119,    84,    50,   395,
     373,   331,   375,   376,   377,    17,    18,   130,   381,   382,
     122,   394,   124,    52,    57,    54,   328,   126,   330,   610,
     369,   404,   122,   406,    63,   374,   102,   126,   127,   378,
     621,   622,   346,   475,   346,   626,   478,    65,   411,   118,
     119,   371,   484,    18,    19,   123,   122,   622,   124,   361,
     362,   626,   364,   129,   450,   451,   368,    11,   441,   126,
     450,   444,   122,    17,    18,   576,    41,   118,   119,   451,
      18,   122,    19,    20,   122,   387,   124,   473,   123,   130,
     392,   129,   394,   473,    17,    18,     3,   399,   400,   123,
     402,   403,   582,   127,   406,   129,    37,    38,   412,   413,
     412,   413,   475,   123,   123,    80,   576,   127,   127,   129,
     483,   114,   115,   486,   487,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    11,   123,   120,   512,
       3,   127,    17,    18,    19,    20,   448,   123,   450,   581,
     122,   127,   123,   118,   119,   123,   127,    40,   123,   127,
      11,    12,   127,   112,   113,   130,    17,    18,    11,    12,
      13,   473,   123,    56,    17,    18,   127,    19,    20,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
     123,    74,   122,    22,   127,   497,   498,    26,    19,    20,
     563,    30,    31,    32,   123,    34,    35,   123,   127,   123,
     512,   127,    46,   127,    43,    44,    45,   100,    47,   123,
     522,   123,    51,   127,    93,   127,    55,    56,    93,    58,
      59,    60,    61,   540,   541,   537,   145,   146,    67,   122,
      69,    70,   122,    82,   122,    74,    75,    76,    77,    78,
      17,    18,    19,    20,    79,   122,    85,    62,    87,    88,
      89,    90,    93,   124,   128,    12,    95,   122,    97,    98,
      99,   100,   129,   575,    33,   104,   105,   106,   107,   108,
     129,   122,   584,    11,    79,    79,   131,    79,   128,    33,
      33,   129,   129,   122,   129,   128,   132,   123,   600,   127,
     602,   130,   124,   127,   124,   607,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,   123,   129,   129,
     111,     9,   125,    25,   111,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,   122,    39,    40,   127,
     123,     3,   124,   128,   123,   111,    48,   127,   111,   127,
       3,   102,   109,   124,    56,    57,    48,   122,   122,   117,
     133,   123,   116,     7,    66,   125,   134,   117,    94,   125,
      72,     3,    74,    56,    33,   127,   125,   125,   133,    81,
     125,   127,   122,   125,   125,   114,   125,    18,    71,    91,
      92,    74,   127,   129,    31,    85,    64,    98,   100,    60,
     447,   112,   204,   201,   450,   512,   406,   109,   621,   394,
     331,   384,   395,   474,   246,   117,   191,   100,   385,   246,
     122,   355,   124,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,   246,   432,   146,   435,   461,   122,
      25,   462,   588,   439,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    40,   600,   602,   584,   387,
     402,    25,   330,   497,   399,    -1,    -1,    -1,    -1,    -1,
      -1,    56,    57,    -1,    -1,    -1,    40,    -1,    -1,    -1,
      -1,    66,    -1,    -1,    -1,    -1,    -1,    72,    -1,    74,
      -1,    -1,    56,    57,    -1,    -1,    81,    -1,    -1,    -1,
      -1,    -1,    66,    -1,    -1,    -1,    91,    92,    72,    -1,
      74,    -1,    -1,    -1,    -1,   100,    -1,    81,    -1,    -1,
      -1,    -1,    -1,    -1,   109,    -1,    -1,    91,    92,    -1,
      -1,    -1,   117,    -1,    -1,    -1,   100,   122,    -1,   124,
      -1,    -1,    -1,    -1,    -1,   109,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    -1,   122,    -1,
     124,    -1,    -1,    25,    -1,    -1,    -1,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    56,    57,    -1,    -1,    -1,    40,
      -1,    -1,    -1,    -1,    66,    -1,    -1,    -1,    -1,    -1,
      72,    -1,    74,    -1,    -1,    56,    57,    -1,    -1,    81,
      -1,    -1,    -1,    -1,    -1,    66,    -1,    -1,    -1,    91,
      92,    72,    -1,    74,    -1,    -1,    -1,    -1,   100,    -1,
      81,    -1,    -1,    -1,    -1,    -1,    -1,   109,    -1,    -1,
      91,    92,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   100,
     122,    -1,   124,    -1,    -1,    -1,    -1,    -1,   109,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,   122,    -1,   124,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    56,    57,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    66,    -1,    -1,
      -1,    -1,    -1,    72,    -1,    74,    -1,    -1,    -1,    -1,
      -1,    -1,    81,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      17,    18,    91,    92,    -1,    22,    -1,    -1,    -1,    26,
      -1,   100,    -1,    30,    31,    32,    -1,    34,    35,    -1,
     109,    -1,    -1,    -1,    -1,    -1,    43,    44,    45,    -1,
      47,    -1,    -1,   122,    51,   124,    -1,    -1,    55,    -1,
      -1,    58,    59,    60,    61,    -1,    -1,    -1,    -1,    -1,
      67,    -1,    69,    70,    -1,    -1,    11,    74,    75,    76,
      77,    78,    17,    18,    -1,    -1,    -1,    -1,    85,    -1,
      87,    88,    89,    90,    -1,    -1,    31,    -1,    95,    -1,
      97,    98,    99,    -1,    -1,    -1,    -1,   104,   105,   106,
     107,   108,    -1,    -1,    49,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    59,    60,    61,    -1,    -1,    -1,
      -1,    -1,    -1,   130,    -1,    70,    -1,    -1,    -1,    -1,
      75,    -1,    77,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      85,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      95,    -1,    97,    -1,    -1,    17,    18,    -1,    -1,   104,
      22,   106,   107,   108,    26,    -1,    -1,    -1,    30,    31,
      32,    -1,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    43,    44,    45,    -1,    47,    -1,    -1,    -1,    51,
      -1,    -1,    -1,    55,    -1,    -1,    58,    59,    60,    61,
      -1,    -1,    -1,    -1,    -1,    67,    -1,    69,    70,    -1,
      -1,    -1,    74,    75,    76,    77,    78,    -1,    -1,    -1,
      -1,    -1,    -1,    85,    -1,    87,    88,    89,    90,    -1,
      -1,    -1,    -1,    95,    -1,    97,    98,    99,    -1,    -1,
      -1,    -1,   104,   105,   106,   107,   108
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   110,   136,   137,   138,   288,   137,     0,
     138,   139,   122,   140,   141,    11,    12,   123,   142,   143,
     290,    42,   123,   143,   124,    18,    28,    52,    54,    63,
     144,   145,   146,    12,    68,    96,    96,    64,    96,     3,
     146,   125,    29,    53,   147,   148,   159,   160,    25,   126,
     161,   162,   288,   290,    50,    65,   151,   152,   126,   126,
     127,   122,    57,   153,   154,   156,   157,   158,   288,   290,
      31,    49,    59,    60,    61,    70,    75,    77,    85,    95,
      97,   104,   106,   107,   108,   149,   150,   164,   166,   204,
     216,   288,   290,   162,   123,   126,   156,    57,   127,   122,
      18,   150,     3,   118,   119,   122,   130,   189,   190,   282,
     284,   285,   122,   189,   288,   158,   123,   120,    36,   177,
     189,   282,   282,    17,    18,    22,    26,    30,    32,    34,
      35,    43,    44,    45,    47,    51,    55,    58,    67,    69,
      74,    76,    78,    87,    88,    89,    90,    98,    99,   105,
     165,   167,   168,   192,   196,   197,   198,   213,   214,   215,
     216,   284,   288,    27,    86,   103,   286,     3,    17,    18,
     192,   118,   119,   283,    52,    63,   287,   167,     3,   141,
     155,   122,   129,   129,   122,    46,    93,    93,   122,    82,
     122,    79,   122,    62,    93,    92,   122,   124,   221,   222,
     241,   122,   221,   123,   127,   128,   220,   222,   223,    15,
      16,   122,   192,    12,   122,   163,   283,   283,   123,     8,
       9,    10,    12,    13,    14,    15,    16,    17,    18,    40,
      56,    74,   100,   122,   205,   206,   208,   209,   210,   247,
     280,   281,   290,   291,   292,    19,    20,   179,   180,   288,
      19,    20,   199,   200,   201,   288,   123,   271,   272,   290,
      33,   122,   117,   175,   176,   188,   193,   282,   290,   117,
     277,   278,   279,   280,   290,   198,   273,   274,   290,   222,
      38,   172,   173,   174,   188,   193,   290,    17,    18,    25,
      39,    40,    48,    57,    66,    72,    81,    91,   109,   117,
     122,   124,   165,   191,   206,   224,   225,   226,   227,   228,
     229,   230,   231,   232,   240,   241,   242,   243,   244,   246,
     248,   249,   258,   259,   261,   263,   264,   265,    79,   172,
      79,     3,   189,   168,   288,   290,   222,    74,   122,   169,
     170,   192,   208,   209,   284,   290,   128,   131,    25,    40,
     117,   124,   232,   233,   234,   235,   236,   237,   238,   239,
     189,   129,   129,   205,   207,   128,    15,    16,   122,    18,
      19,    41,    80,   181,   182,   189,   202,   203,    18,   181,
     189,   202,   203,   123,   127,   129,   123,   127,   290,   275,
     276,   290,   132,   123,   127,   194,   195,   193,   123,   127,
     124,   123,   127,   124,    79,   123,   127,    41,    80,   269,
     270,   193,   129,   129,   111,    33,   189,    33,   222,   189,
       9,   290,     9,    37,    38,   288,   227,   220,   125,   127,
     114,   115,   217,   112,   113,   218,   111,   116,   133,   262,
     122,   289,   290,   123,   289,   177,   189,     3,   171,   123,
     127,   283,   128,   288,   290,   111,   205,   127,   234,   123,
     127,   217,   218,   111,     3,   290,   290,     7,   211,   212,
     290,   205,   169,   122,   129,   223,   189,   269,   223,   269,
     129,   269,   269,   102,   223,   102,   178,   178,   269,   269,
     109,   183,   184,   180,   200,   272,   123,   127,   124,   209,
     280,   290,   176,   196,   220,   279,   209,   280,   274,   209,
     280,   193,     4,   174,   205,   269,   231,   122,    48,   205,
     222,   250,   122,   251,   252,   253,   123,   125,   117,   229,
     230,   231,   133,   116,    71,   245,   246,   134,   266,   267,
     282,   282,   163,   211,   170,   192,   205,   238,   234,   125,
     117,   236,   237,   238,   205,     7,   123,   169,   199,   269,
      19,    20,   269,   178,   269,   269,    94,   276,    12,   209,
     125,   125,   125,   125,   173,   260,    33,   117,   254,   255,
     291,   292,   127,   133,   129,   268,   290,   123,   127,   195,
     195,   127,   123,   269,   122,   125,   125,     5,   211,   205,
     127,   123,   127,   219,   222,   227,   268,   129,   267,   234,
     185,   254,   255,    23,    80,    84,   256,   257,   290,     6,
      21,   130,   186,   187,   201,   123,   186,   123,   187,   131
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
     180,   180,   180,   181,   181,   182,   182,   183,   183,   185,
     184,   186,   186,   187,   187,   187,   187,   188,   188,   188,
     189,   190,   191,   192,   193,   194,   195,   196,   196,   197,
     197,   197,   197,   197,   197,   197,   197,   197,   198,   198,
     198,   198,   198,   199,   199,   200,   201,   201,   202,   202,
     202,   203,   204,   204,   205,   205,   206,   206,   206,   207,
     206,   208,   208,   208,   208,   208,   208,   208,   209,   209,
     209,   209,   209,   209,   210,   210,   210,   211,   211,   212,
     212,   213,   213,   213,   213,   213,   213,   213,   213,   213,
     213,   213,   213,   213,   213,   213,   213,   213,   213,   214,
     214,   214,   215,   215,   215,   215,   215,   215,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   216,   217,   217,   218,   218,   219,   219,   220,   220,
     221,   221,   221,   222,   223,   223,   224,   224,   225,   226,
     226,   226,   226,   227,   227,   228,   228,   229,   229,   230,
     230,   231,   231,   232,   232,   232,   232,   232,   232,   232,
     232,   233,   233,   233,   233,   233,   234,   234,   235,   235,
     236,   236,   237,   237,   238,   238,   239,   239,   240,   241,
     242,   242,   243,   244,   244,   245,   245,   246,   247,   247,
     248,   248,   249,   249,   250,   251,   251,   252,   253,   254,
     254,   255,   256,   256,   257,   257,   257,   258,   258,   258,
     260,   259,   261,   261,   261,   262,   262,   262,   262,   263,
     263,   264,   265,   266,   266,   267,   267,   268,   268,   269,
     269,   270,   270,   271,   271,   272,   273,   273,   274,   274,
     275,   275,   276,   276,   277,   278,   278,   279,   279,   279,
     279,   279,   280,   280,   281,   282,   282,   282,   282,   283,
     283,   283,   284,   285,   286,   286,   286,   286,   287,   287,
     287,   288,   288,   289,   289,   290,   291,   292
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
       2,     3,     4,     4,     5,     4,     3,     3,     3,     3,
       4,     3,     3,     1,     2,     3,     4,     0,     1,     0,
       6,     1,     2,     1,     1,     1,     3,     1,     3,     3,
       1,     2,     2,     2,     3,     0,     2,     1,     1,     1,
       4,     4,     4,     6,     6,     1,     4,     3,     1,     1,
       3,     3,     3,     1,     3,     1,     1,     1,     1,     3,
       3,     1,     4,     7,     1,     2,     1,     1,     3,     0,
       3,     1,     1,     1,     1,     1,     1,     1,     1,     4,
       2,     2,     3,     3,     1,     1,     1,     1,     2,     1,
       1,     1,     1,     1,     2,     2,     1,     1,     2,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     2,     1,     4,     4,     5,     4,     3,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     0,     1,     0,     1,
       0,     1,     1,     3,     1,     2,     1,     1,     1,     1,
       1,     3,     5,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     1,     1,     1,     1,     1,     1,
       2,     1,     1,     3,     5,     3,     1,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     2,     2,     2,
       2,     2,     3,     1,     1,     1,     1,     1,     1,     1,
       2,     1,     3,     3,     1,     1,     1,     3,     5,     1,
       3,     3,     0,     1,     1,     1,     1,     1,     1,     1,
       0,     5,     2,     3,     5,     1,     2,     2,     3,     1,
       1,     3,     4,     1,     3,     2,     3,     1,     3,     0,
       1,     1,     2,     1,     3,     1,     1,     3,     4,     4,
       1,     3,     4,     4,     1,     1,     3,     1,     4,     4,
       1,     1,     1,     1,     1,     0,     2,     2,     2,     0,
       2,     2,     2,     4,     0,     1,     1,     1,     0,     1,
       1,     1,     1,     0,     1,     1,     1,     1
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
#line 328 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 1908 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 331 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 1914 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 329 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1920 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 329 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 1926 "asn1p_y.c"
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
#line 487 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2198 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 490 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2206 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 496 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2216 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 501 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2225 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 518 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2231 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 523 "asn1p_y.y"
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
#line 2254 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 548 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2260 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 549 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2266 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 553 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2274 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 556 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2282 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 562 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2293 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 568 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2304 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 577 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2313 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 581 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2322 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 585 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2331 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 595 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2337 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 596 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2345 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 605 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2353 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 608 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2361 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 617 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2369 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 620 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2377 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 623 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2385 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 626 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2393 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 630 "asn1p_y.y"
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
#line 2415 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 653 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2421 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 654 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2429 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 663 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2444 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 676 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2452 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 679 "asn1p_y.y"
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
#line 2467 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 696 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2479 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 703 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2491 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 717 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2503 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 724 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2514 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 730 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2527 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 742 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2537 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 755 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2543 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 759 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2555 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 769 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2563 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 775 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2569 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 779 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2579 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 784 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2588 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 791 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2594 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 792 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2607 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 803 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2620 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 814 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2630 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 819 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2639 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 826 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2650 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 832 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2661 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 838 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2672 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 848 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2678 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 849 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2692 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 861 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2700 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 864 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2708 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 867 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2718 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 875 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2728 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 880 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2737 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 887 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2748 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 893 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2759 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 899 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2770 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 908 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2776 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 911 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 2788 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 918 "asn1p_y.y"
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
#line 2809 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 947 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2821 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 957 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2834 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 965 "asn1p_y.y"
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
#line 2865 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 991 "asn1p_y.y"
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
#line 2891 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1024 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		assignment_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 2903 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1031 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 2914 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1047 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		assignment_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 2925 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1054 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
	}
#line 2935 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1062 "asn1p_y.y"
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
#line 2951 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1073 "asn1p_y.y"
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
#line 2966 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1086 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2976 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1091 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2986 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1096 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 2996 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1101 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3007 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1107 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3018 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1116 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3028 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1121 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3037 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1129 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3048 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: SimpleValue  */
#line 1135 "asn1p_y.y"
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

  case 86: /* ActualParameter: DefinedValue  */
#line 1143 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3074 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: Identifier ':' Value  */
#line 1151 "asn1p_y.y"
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
#line 3093 "asn1p_y.c"
    break;

  case 88: /* $@2: %empty  */
#line 1165 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3099 "asn1p_y.c"
    break;

  case 89: /* ActualParameter: '{' $@2 Opaque  */
#line 1165 "asn1p_y.y"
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
#line 3115 "asn1p_y.c"
    break;

  case 90: /* optComponentTypeLists: %empty  */
#line 1193 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3121 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: ComponentTypeLists  */
#line 1194 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3127 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentType  */
#line 1197 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3137 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1202 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3146 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft ComponentTypeLists TOK_VBracketRight  */
#line 1206 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = (yyvsp[-4].a_expr);
		(yyvsp[-1].a_expr)->meta_type = AMT_TYPE;
		(yyvsp[-1].a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyvsp[-1].a_expr)->marker.flags |= EM_OPTIONAL;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
	}
#line 3158 "asn1p_y.c"
    break;

  case 95: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1216 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3170 "asn1p_y.c"
    break;

  case 96: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1223 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3181 "asn1p_y.c"
    break;

  case 97: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1229 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3193 "asn1p_y.c"
    break;

  case 98: /* ComponentType: ExtensionAndException  */
#line 1236 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3201 "asn1p_y.c"
    break;

  case 99: /* AlternativeTypeLists: AlternativeType  */
#line 1242 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3211 "asn1p_y.c"
    break;

  case 100: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1247 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3220 "asn1p_y.c"
    break;

  case 101: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1254 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
	}
#line 3230 "asn1p_y.c"
    break;

  case 102: /* AlternativeType: ExtensionAndException  */
#line 1259 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3238 "asn1p_y.c"
    break;

  case 103: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1262 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3247 "asn1p_y.c"
    break;

  case 104: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1269 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3259 "asn1p_y.c"
    break;

  case 105: /* optUNIQUE: %empty  */
#line 1279 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3265 "asn1p_y.c"
    break;

  case 106: /* optUNIQUE: TOK_UNIQUE  */
#line 1280 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3271 "asn1p_y.c"
    break;

  case 107: /* FieldSpec: ClassField  */
#line 1284 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3283 "asn1p_y.c"
    break;

  case 108: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1291 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3292 "asn1p_y.c"
    break;

  case 109: /* ClassField: TOK_typefieldreference  */
#line 1301 "asn1p_y.y"
                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_NOMARK;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3306 "asn1p_y.c"
    break;

  case 110: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1310 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_TFS;	/* TypeFieldSpec */
		(yyval.a_expr)->marker.flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_expr)->marker.default_value = 0;
	}
#line 3320 "asn1p_y.c"
    break;

  case 111: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1320 "asn1p_y.y"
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
#line 3335 "asn1p_y.c"
    break;

  case 112: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1332 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3349 "asn1p_y.c"
    break;

  case 113: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1347 "asn1p_y.y"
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
#line 3374 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1372 "asn1p_y.y"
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
#line 3400 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1400 "asn1p_y.y"
                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVFS;	/* FixedTypeValueFieldSpec */
		(yyval.a_expr)->unique = (yyvsp[-1].a_int);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		asn1p_expr_add((yyval.a_expr), (yyvsp[-2].a_expr));
	}
#line 3415 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1412 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3428 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1422 "asn1p_y.y"
                                                               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3442 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1433 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3455 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1443 "asn1p_y.y"
                                                {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3469 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1454 "asn1p_y.y"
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
#line 3494 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1476 "asn1p_y.y"
                                                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_FTVSFS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[-1].a_expr));
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3508 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1487 "asn1p_y.y"
                                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_OSFS;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3522 "asn1p_y.c"
    break;

  case 124: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1500 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3531 "asn1p_y.c"
    break;

  case 125: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1507 "asn1p_y.y"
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
#line 3556 "asn1p_y.c"
    break;

  case 126: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1527 "asn1p_y.y"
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
#line 3575 "asn1p_y.c"
    break;

  case 127: /* optWithSyntax: %empty  */
#line 1544 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3581 "asn1p_y.c"
    break;

  case 128: /* optWithSyntax: WithSyntax  */
#line 1545 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3589 "asn1p_y.c"
    break;

  case 129: /* $@3: %empty  */
#line 1552 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3595 "asn1p_y.c"
    break;

  case 130: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1554 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3603 "asn1p_y.c"
    break;

  case 131: /* WithSyntaxList: WithSyntaxToken  */
#line 1560 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3612 "asn1p_y.c"
    break;

  case 132: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1564 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3621 "asn1p_y.c"
    break;

  case 133: /* WithSyntaxToken: TOK_whitespace  */
#line 1571 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3630 "asn1p_y.c"
    break;

  case 134: /* WithSyntaxToken: TOK_Literal  */
#line 1575 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3644 "asn1p_y.c"
    break;

  case 135: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1584 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3653 "asn1p_y.c"
    break;

  case 136: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1588 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3661 "asn1p_y.c"
    break;

  case 137: /* ExtensionAndException: "..."  */
#line 1594 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3674 "asn1p_y.c"
    break;

  case 138: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1602 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3688 "asn1p_y.c"
    break;

  case 139: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1611 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3702 "asn1p_y.c"
    break;

  case 141: /* TaggedType: optTag UntaggedType  */
#line 1625 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3713 "asn1p_y.c"
    break;

  case 142: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1634 "asn1p_y.y"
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
#line 3737 "asn1p_y.c"
    break;

  case 143: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1656 "asn1p_y.y"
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
#line 3761 "asn1p_y.c"
    break;

  case 144: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1678 "asn1p_y.y"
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
#line 3788 "asn1p_y.c"
    break;

  case 145: /* NSTD_IndirectMarker: %empty  */
#line 1703 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3797 "asn1p_y.c"
    break;

  case 146: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1710 "asn1p_y.y"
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
#line 3818 "asn1p_y.c"
    break;

  case 150: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1734 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3829 "asn1p_y.c"
    break;

  case 151: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1740 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3840 "asn1p_y.c"
    break;

  case 152: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1746 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3851 "asn1p_y.c"
    break;

  case 153: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1752 "asn1p_y.y"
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
#line 3868 "asn1p_y.c"
    break;

  case 154: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1764 "asn1p_y.y"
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
#line 3885 "asn1p_y.c"
    break;

  case 155: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1776 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3896 "asn1p_y.c"
    break;

  case 156: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1782 "asn1p_y.y"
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
#line 3913 "asn1p_y.c"
    break;

  case 157: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1794 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3925 "asn1p_y.c"
    break;

  case 158: /* ComplexTypeReference: TOK_typereference  */
#line 1809 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 3938 "asn1p_y.c"
    break;

  case 159: /* ComplexTypeReference: TOK_capitalreference  */
#line 1817 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 3951 "asn1p_y.c"
    break;

  case 160: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1825 "asn1p_y.y"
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
#line 3967 "asn1p_y.c"
    break;

  case 161: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1836 "asn1p_y.y"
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
#line 3983 "asn1p_y.c"
    break;

  case 162: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1847 "asn1p_y.y"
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
#line 4007 "asn1p_y.c"
    break;

  case 163: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1869 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4020 "asn1p_y.c"
    break;

  case 164: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1877 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4032 "asn1p_y.c"
    break;

  case 166: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 1890 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4041 "asn1p_y.c"
    break;

  case 167: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 1895 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4050 "asn1p_y.c"
    break;

  case 168: /* FieldName: TOK_typefieldreference  */
#line 1904 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4060 "asn1p_y.c"
    break;

  case 169: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 1909 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4070 "asn1p_y.c"
    break;

  case 170: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 1914 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4080 "asn1p_y.c"
    break;

  case 171: /* DefinedObjectClass: TOK_capitalreference  */
#line 1922 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4090 "asn1p_y.c"
    break;

  case 172: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 1945 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4102 "asn1p_y.c"
    break;

  case 173: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 1953 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 4115 "asn1p_y.c"
    break;

  case 175: /* Value: TOK_CONTAINING Value  */
#line 1965 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4126 "asn1p_y.c"
    break;

  case 178: /* NonContainingValue: Identifier ':' Value  */
#line 1976 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4139 "asn1p_y.c"
    break;

  case 179: /* $@4: %empty  */
#line 1984 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4145 "asn1p_y.c"
    break;

  case 180: /* NonContainingValue: '{' $@4 Opaque  */
#line 1984 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 4155 "asn1p_y.c"
    break;

  case 181: /* SimpleValue: TOK_NULL  */
#line 1992 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4165 "asn1p_y.c"
    break;

  case 182: /* SimpleValue: TOK_FALSE  */
#line 1997 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4175 "asn1p_y.c"
    break;

  case 183: /* SimpleValue: TOK_TRUE  */
#line 2002 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4185 "asn1p_y.c"
    break;

  case 189: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2016 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4195 "asn1p_y.c"
    break;

  case 190: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2022 "asn1p_y.y"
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
#line 4218 "asn1p_y.c"
    break;

  case 191: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2040 "asn1p_y.y"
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
#line 4241 "asn1p_y.c"
    break;

  case 192: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2064 "asn1p_y.y"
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
#line 4260 "asn1p_y.c"
    break;

  case 193: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2078 "asn1p_y.y"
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
#line 4279 "asn1p_y.c"
    break;

  case 194: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2096 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4289 "asn1p_y.c"
    break;

  case 195: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2101 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4299 "asn1p_y.c"
    break;

  case 196: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2106 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4309 "asn1p_y.c"
    break;

  case 197: /* Opaque: OpaqueFirstToken  */
#line 2114 "asn1p_y.y"
                     {
		(yyval.tv_opaque).len = (yyvsp[0].tv_opaque).len + 1;
		(yyval.tv_opaque).buf = malloc(1 + (yyval.tv_opaque).len + 1);
		checkmem((yyval.tv_opaque).buf);
		(yyval.tv_opaque).buf[0] = '{';
		memcpy((yyval.tv_opaque).buf + 1, (yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len);
		(yyval.tv_opaque).buf[(yyval.tv_opaque).len] = '\0';
		free((yyvsp[0].tv_opaque).buf);
    }
#line 4323 "asn1p_y.c"
    break;

  case 198: /* Opaque: Opaque TOK_opaque  */
#line 2123 "asn1p_y.y"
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
#line 4340 "asn1p_y.c"
    break;

  case 200: /* OpaqueFirstToken: Identifier  */
#line 2139 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4349 "asn1p_y.c"
    break;

  case 201: /* BasicTypeId: TOK_BOOLEAN  */
#line 2145 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4355 "asn1p_y.c"
    break;

  case 202: /* BasicTypeId: TOK_NULL  */
#line 2146 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4361 "asn1p_y.c"
    break;

  case 203: /* BasicTypeId: TOK_REAL  */
#line 2147 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4367 "asn1p_y.c"
    break;

  case 204: /* BasicTypeId: TOK_OCTET TOK_STRING  */
#line 2148 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4373 "asn1p_y.c"
    break;

  case 205: /* BasicTypeId: TOK_OBJECT TOK_IDENTIFIER  */
#line 2149 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4379 "asn1p_y.c"
    break;

  case 206: /* BasicTypeId: TOK_RELATIVE_OID  */
#line 2150 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4385 "asn1p_y.c"
    break;

  case 207: /* BasicTypeId: TOK_EXTERNAL  */
#line 2151 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4391 "asn1p_y.c"
    break;

  case 208: /* BasicTypeId: TOK_EMBEDDED TOK_PDV  */
#line 2152 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4397 "asn1p_y.c"
    break;

  case 209: /* BasicTypeId: TOK_CHARACTER TOK_STRING  */
#line 2153 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4403 "asn1p_y.c"
    break;

  case 210: /* BasicTypeId: TOK_UTCTime  */
#line 2154 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4409 "asn1p_y.c"
    break;

  case 211: /* BasicTypeId: TOK_GeneralizedTime  */
#line 2155 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4415 "asn1p_y.c"
    break;

  case 212: /* BasicTypeId: TOK_TIME  */
#line 2156 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4421 "asn1p_y.c"
    break;

  case 213: /* BasicTypeId: TOK_DATE  */
#line 2157 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4427 "asn1p_y.c"
    break;

  case 214: /* BasicTypeId: TOK_TIME_OF_DAY  */
#line 2158 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4433 "asn1p_y.c"
    break;

  case 215: /* BasicTypeId: TOK_DATE_TIME  */
#line 2159 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4439 "asn1p_y.c"
    break;

  case 216: /* BasicTypeId: TOK_DURATION  */
#line 2160 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4445 "asn1p_y.c"
    break;

  case 219: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2169 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4451 "asn1p_y.c"
    break;

  case 220: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2170 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4457 "asn1p_y.c"
    break;

  case 221: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2171 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4463 "asn1p_y.c"
    break;

  case 222: /* BuiltinType: BasicTypeId  */
#line 2175 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4474 "asn1p_y.c"
    break;

  case 223: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2181 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4484 "asn1p_y.c"
    break;

  case 224: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2186 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4494 "asn1p_y.c"
    break;

  case 225: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2191 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4504 "asn1p_y.c"
    break;

  case 226: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2196 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4514 "asn1p_y.c"
    break;

  case 227: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2201 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4525 "asn1p_y.c"
    break;

  case 228: /* BasicString: TOK_BMPString  */
#line 2210 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4531 "asn1p_y.c"
    break;

  case 229: /* BasicString: TOK_GeneralString  */
#line 2211 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4540 "asn1p_y.c"
    break;

  case 230: /* BasicString: TOK_GraphicString  */
#line 2215 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4549 "asn1p_y.c"
    break;

  case 231: /* BasicString: TOK_IA5String  */
#line 2219 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4555 "asn1p_y.c"
    break;

  case 232: /* BasicString: TOK_ISO646String  */
#line 2220 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4561 "asn1p_y.c"
    break;

  case 233: /* BasicString: TOK_NumericString  */
#line 2221 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4567 "asn1p_y.c"
    break;

  case 234: /* BasicString: TOK_PrintableString  */
#line 2222 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4573 "asn1p_y.c"
    break;

  case 235: /* BasicString: TOK_T61String  */
#line 2223 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4582 "asn1p_y.c"
    break;

  case 236: /* BasicString: TOK_TeletexString  */
#line 2227 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4588 "asn1p_y.c"
    break;

  case 237: /* BasicString: TOK_UniversalString  */
#line 2228 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4594 "asn1p_y.c"
    break;

  case 238: /* BasicString: TOK_UTF8String  */
#line 2229 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4600 "asn1p_y.c"
    break;

  case 239: /* BasicString: TOK_VideotexString  */
#line 2230 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4609 "asn1p_y.c"
    break;

  case 240: /* BasicString: TOK_VisibleString  */
#line 2234 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4615 "asn1p_y.c"
    break;

  case 241: /* BasicString: TOK_ObjectDescriptor  */
#line 2235 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4621 "asn1p_y.c"
    break;

  case 246: /* optConstraint: %empty  */
#line 2247 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4627 "asn1p_y.c"
    break;

  case 248: /* optManyConstraints: %empty  */
#line 2252 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4633 "asn1p_y.c"
    break;

  case 250: /* optSizeOrConstraint: %empty  */
#line 2257 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4639 "asn1p_y.c"
    break;

  case 252: /* optSizeOrConstraint: SizeConstraint  */
#line 2259 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4647 "asn1p_y.c"
    break;

  case 253: /* Constraint: '(' ConstraintSpec ')'  */
#line 2265 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4655 "asn1p_y.c"
    break;

  case 255: /* ManyConstraints: ManyConstraints Constraint  */
#line 2272 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4667 "asn1p_y.c"
    break;

  case 259: /* ElementSetSpecs: "..."  */
#line 2286 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4676 "asn1p_y.c"
    break;

  case 261: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2291 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4687 "asn1p_y.c"
    break;

  case 262: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2297 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4700 "asn1p_y.c"
    break;

  case 264: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2309 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4708 "asn1p_y.c"
    break;

  case 266: /* Unions: Unions UnionMark Intersections  */
#line 2316 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4716 "asn1p_y.c"
    break;

  case 268: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2323 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4724 "asn1p_y.c"
    break;

  case 270: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2331 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4732 "asn1p_y.c"
    break;

  case 272: /* Elements: '(' ElementSetSpec ')'  */
#line 2338 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4745 "asn1p_y.c"
    break;

  case 273: /* SubtypeElements: SingleValue  */
#line 2349 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4756 "asn1p_y.c"
    break;

  case 274: /* SubtypeElements: ContainedSubtype  */
#line 2355 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4767 "asn1p_y.c"
    break;

  case 280: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2368 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 4779 "asn1p_y.c"
    break;

  case 281: /* VSElementSetSpecs: "..."  */
#line 2378 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4788 "asn1p_y.c"
    break;

  case 283: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2383 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 4799 "asn1p_y.c"
    break;

  case 284: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2389 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 4812 "asn1p_y.c"
    break;

  case 285: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2398 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 4823 "asn1p_y.c"
    break;

  case 287: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2408 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4831 "asn1p_y.c"
    break;

  case 289: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2415 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4839 "asn1p_y.c"
    break;

  case 291: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2422 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4847 "asn1p_y.c"
    break;

  case 293: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2429 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4855 "asn1p_y.c"
    break;

  case 295: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2436 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 4868 "asn1p_y.c"
    break;

  case 297: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2448 "asn1p_y.y"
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
#line 4883 "asn1p_y.c"
    break;

  case 298: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2462 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 4891 "asn1p_y.c"
    break;

  case 299: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2467 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 4899 "asn1p_y.c"
    break;

  case 300: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2472 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 4909 "asn1p_y.c"
    break;

  case 301: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2477 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 4923 "asn1p_y.c"
    break;

  case 302: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2489 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 4935 "asn1p_y.c"
    break;

  case 304: /* LowerEndValue: TOK_MIN  */
#line 2499 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 4944 "asn1p_y.c"
    break;

  case 306: /* UpperEndValue: TOK_MAX  */
#line 2506 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 4953 "asn1p_y.c"
    break;

  case 308: /* BitStringValue: TOK_bstring  */
#line 2514 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4963 "asn1p_y.c"
    break;

  case 309: /* BitStringValue: TOK_hstring  */
#line 2519 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 4973 "asn1p_y.c"
    break;

  case 310: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2527 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4983 "asn1p_y.c"
    break;

  case 311: /* ContainedSubtype: DefinedUntaggedType  */
#line 2533 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 4993 "asn1p_y.c"
    break;

  case 312: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2545 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5001 "asn1p_y.c"
    break;

  case 313: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2548 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5011 "asn1p_y.c"
    break;

  case 317: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2556 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5017 "asn1p_y.c"
    break;

  case 318: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2558 "asn1p_y.y"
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
#line 5034 "asn1p_y.c"
    break;

  case 319: /* TypeConstraints: NamedConstraint  */
#line 2571 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5044 "asn1p_y.c"
    break;

  case 320: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2576 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5053 "asn1p_y.c"
    break;

  case 321: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2582 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5066 "asn1p_y.c"
    break;

  case 322: /* optPresenceConstraint: %empty  */
#line 2596 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5072 "asn1p_y.c"
    break;

  case 323: /* optPresenceConstraint: PresenceConstraint  */
#line 2597 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5078 "asn1p_y.c"
    break;

  case 324: /* PresenceConstraint: TOK_PRESENT  */
#line 2601 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5086 "asn1p_y.c"
    break;

  case 325: /* PresenceConstraint: TOK_ABSENT  */
#line 2604 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5094 "asn1p_y.c"
    break;

  case 326: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2607 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5102 "asn1p_y.c"
    break;

  case 330: /* $@5: %empty  */
#line 2622 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5108 "asn1p_y.c"
    break;

  case 331: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2622 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5121 "asn1p_y.c"
    break;

  case 332: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2633 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5134 "asn1p_y.c"
    break;

  case 333: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2641 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5145 "asn1p_y.c"
    break;

  case 334: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2647 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5159 "asn1p_y.c"
    break;

  case 335: /* ConstraintRangeSpec: ".."  */
#line 2659 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5165 "asn1p_y.c"
    break;

  case 336: /* ConstraintRangeSpec: ".." '<'  */
#line 2660 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5171 "asn1p_y.c"
    break;

  case 337: /* ConstraintRangeSpec: '<' ".."  */
#line 2661 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5177 "asn1p_y.c"
    break;

  case 338: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2662 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5183 "asn1p_y.c"
    break;

  case 339: /* TableConstraint: SimpleTableConstraint  */
#line 2665 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5191 "asn1p_y.c"
    break;

  case 340: /* TableConstraint: ComponentRelationConstraint  */
#line 2668 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5199 "asn1p_y.c"
    break;

  case 341: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2677 "asn1p_y.y"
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
#line 5217 "asn1p_y.c"
    break;

  case 342: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2693 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5225 "asn1p_y.c"
    break;

  case 343: /* AtNotationList: AtNotationElement  */
#line 2699 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5236 "asn1p_y.c"
    break;

  case 344: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2705 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5249 "asn1p_y.c"
    break;

  case 345: /* AtNotationElement: '@' ComponentIdList  */
#line 2719 "asn1p_y.y"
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
#line 5265 "asn1p_y.c"
    break;

  case 346: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2730 "asn1p_y.y"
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
#line 5282 "asn1p_y.c"
    break;

  case 347: /* ComponentIdList: Identifier  */
#line 2746 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5290 "asn1p_y.c"
    break;

  case 348: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2749 "asn1p_y.y"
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
#line 5306 "asn1p_y.c"
    break;

  case 349: /* optMarker: %empty  */
#line 2769 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5315 "asn1p_y.c"
    break;

  case 350: /* optMarker: Marker  */
#line 2773 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5321 "asn1p_y.c"
    break;

  case 351: /* Marker: TOK_OPTIONAL  */
#line 2777 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5330 "asn1p_y.c"
    break;

  case 352: /* Marker: TOK_DEFAULT Value  */
#line 2781 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5339 "asn1p_y.c"
    break;

  case 353: /* IdentifierList: IdentifierElement  */
#line 2788 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5349 "asn1p_y.c"
    break;

  case 354: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2793 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5358 "asn1p_y.c"
    break;

  case 355: /* IdentifierElement: Identifier  */
#line 2799 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5370 "asn1p_y.c"
    break;

  case 356: /* NamedNumberList: NamedNumber  */
#line 2808 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5380 "asn1p_y.c"
    break;

  case 357: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2813 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5389 "asn1p_y.c"
    break;

  case 358: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2820 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5402 "asn1p_y.c"
    break;

  case 359: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2828 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5415 "asn1p_y.c"
    break;

  case 360: /* NamedBitList: NamedBit  */
#line 2838 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5425 "asn1p_y.c"
    break;

  case 361: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2843 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5434 "asn1p_y.c"
    break;

  case 362: /* NamedBit: Identifier '(' "number" ')'  */
#line 2850 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5447 "asn1p_y.c"
    break;

  case 363: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 2858 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5460 "asn1p_y.c"
    break;

  case 364: /* Enumerations: UniverationList  */
#line 2868 "asn1p_y.y"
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
#line 5478 "asn1p_y.c"
    break;

  case 365: /* UniverationList: UniverationElement  */
#line 2883 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5488 "asn1p_y.c"
    break;

  case 366: /* UniverationList: UniverationList ',' UniverationElement  */
#line 2888 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5497 "asn1p_y.c"
    break;

  case 367: /* UniverationElement: Identifier  */
#line 2895 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5509 "asn1p_y.c"
    break;

  case 368: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 2902 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5522 "asn1p_y.c"
    break;

  case 369: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 2910 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5535 "asn1p_y.c"
    break;

  case 370: /* UniverationElement: SignedNumber  */
#line 2918 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5547 "asn1p_y.c"
    break;

  case 371: /* UniverationElement: "..."  */
#line 2925 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5560 "asn1p_y.c"
    break;

  case 372: /* SignedNumber: "number"  */
#line 2936 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5569 "asn1p_y.c"
    break;

  case 373: /* SignedNumber: "negative number"  */
#line 2940 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5578 "asn1p_y.c"
    break;

  case 374: /* RealValue: TOK_realnumber  */
#line 2947 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5587 "asn1p_y.c"
    break;

  case 375: /* optTag: %empty  */
#line 2978 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5593 "asn1p_y.c"
    break;

  case 376: /* optTag: Tag optJerInstructions  */
#line 2979 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5602 "asn1p_y.c"
    break;

  case 377: /* optTag: TOK_jer_base64 optTag  */
#line 2983 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5612 "asn1p_y.c"
    break;

  case 378: /* optTag: TOK_jer_instruction optTag  */
#line 2988 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5622 "asn1p_y.c"
    break;

  case 379: /* optJerInstructions: %empty  */
#line 2996 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5628 "asn1p_y.c"
    break;

  case 380: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 2997 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5638 "asn1p_y.c"
    break;

  case 381: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3002 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5648 "asn1p_y.c"
    break;

  case 382: /* Tag: TagTypeValue TagPlicit  */
#line 3010 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5657 "asn1p_y.c"
    break;

  case 383: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3017 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5666 "asn1p_y.c"
    break;

  case 384: /* TagClass: %empty  */
#line 3023 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5672 "asn1p_y.c"
    break;

  case 385: /* TagClass: TOK_UNIVERSAL  */
#line 3024 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5678 "asn1p_y.c"
    break;

  case 386: /* TagClass: TOK_APPLICATION  */
#line 3025 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5684 "asn1p_y.c"
    break;

  case 387: /* TagClass: TOK_PRIVATE  */
#line 3026 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5690 "asn1p_y.c"
    break;

  case 388: /* TagPlicit: %empty  */
#line 3030 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5696 "asn1p_y.c"
    break;

  case 389: /* TagPlicit: TOK_IMPLICIT  */
#line 3031 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5702 "asn1p_y.c"
    break;

  case 390: /* TagPlicit: TOK_EXPLICIT  */
#line 3032 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5708 "asn1p_y.c"
    break;

  case 391: /* TypeRefName: TOK_typereference  */
#line 3036 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5717 "asn1p_y.c"
    break;

  case 392: /* TypeRefName: TOK_capitalreference  */
#line 3040 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5726 "asn1p_y.c"
    break;

  case 393: /* optIdentifier: %empty  */
#line 3048 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5732 "asn1p_y.c"
    break;

  case 394: /* optIdentifier: Identifier  */
#line 3049 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5740 "asn1p_y.c"
    break;

  case 395: /* Identifier: "identifier"  */
#line 3055 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5749 "asn1p_y.c"
    break;

  case 396: /* IdentifierAsReference: Identifier  */
#line 3062 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 5759 "asn1p_y.c"
    break;

  case 397: /* IdentifierAsValue: IdentifierAsReference  */
#line 3069 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 5767 "asn1p_y.c"
    break;


#line 5771 "asn1p_y.c"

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

#line 3073 "asn1p_y.y"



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


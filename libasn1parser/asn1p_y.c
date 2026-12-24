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


#line 228 "asn1p_y.c"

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
  YYSYMBOL_Tag = 287,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 288,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 289,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 290,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 291,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 292,            /* optIdentifier  */
  YYSYMBOL_Identifier = 293,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 294,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 295         /* IdentifierAsValue  */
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
#define YYLAST   1575

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  135
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  161
/* YYNRULES -- Number of rules.  */
#define YYNRULES  409
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  659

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
       0,   492,   492,   495,   501,   506,   523,   523,   553,   554,
     558,   561,   567,   573,   582,   586,   590,   600,   601,   610,
     613,   622,   625,   628,   631,   635,   658,   659,   668,   681,
     684,   701,   708,   722,   729,   735,   747,   760,   761,   764,
     774,   780,   781,   784,   789,   796,   797,   808,   819,   824,
     831,   837,   843,   853,   854,   866,   869,   872,   880,   885,
     892,   898,   904,   913,   916,   924,   954,   964,   972,   998,
    1031,  1038,  1055,  1062,  1071,  1082,  1095,  1100,  1105,  1110,
    1116,  1125,  1130,  1137,  1138,  1144,  1152,  1160,  1174,  1174,
    1202,  1203,  1206,  1211,  1218,  1232,  1233,  1237,  1245,  1251,
    1259,  1265,  1270,  1281,  1301,  1312,  1324,  1330,  1333,  1340,
    1350,  1351,  1355,  1362,  1372,  1382,  1393,  1406,  1422,  1448,
    1477,  1490,  1501,  1513,  1524,  1536,  1559,  1571,  1584,  1585,
    1592,  1612,  1620,  1637,  1638,  1645,  1644,  1653,  1657,  1664,
    1668,  1677,  1681,  1687,  1695,  1704,  1715,  1718,  1727,  1749,
    1771,  1796,  1803,  1822,  1823,  1826,  1827,  1833,  1839,  1845,
    1859,  1873,  1879,  1891,  1906,  1914,  1922,  1933,  1944,  1969,
    1973,  1980,  1988,  1997,  2001,  2006,  2015,  2020,  2025,  2033,
    2039,  2054,  2063,  2075,  2076,  2085,  2086,  2087,  2095,  2095,
    2103,  2108,  2113,  2118,  2119,  2120,  2121,  2125,  2127,  2133,
    2151,  2175,  2189,  2207,  2212,  2217,  2224,  2235,  2249,  2250,
    2256,  2257,  2262,  2263,  2264,  2265,  2266,  2267,  2268,  2269,
    2270,  2271,  2272,  2273,  2274,  2275,  2276,  2277,  2278,  2285,
    2286,  2287,  2291,  2297,  2302,  2307,  2312,  2317,  2326,  2327,
    2331,  2335,  2336,  2337,  2338,  2339,  2343,  2344,  2345,  2346,
    2350,  2351,  2358,  2358,  2359,  2359,  2363,  2364,  2368,  2369,
    2373,  2374,  2375,  2381,  2387,  2388,  2397,  2397,  2399,  2402,
    2406,  2407,  2413,  2424,  2425,  2431,  2432,  2438,  2439,  2446,
    2447,  2453,  2454,  2465,  2471,  2477,  2478,  2480,  2481,  2482,
    2484,  2494,  2498,  2499,  2505,  2514,  2523,  2524,  2530,  2531,
    2537,  2538,  2544,  2545,  2551,  2552,  2563,  2564,  2578,  2583,
    2588,  2593,  2605,  2614,  2615,  2621,  2622,  2627,  2630,  2635,
    2643,  2649,  2655,  2672,  2675,  2681,  2682,  2682,  2683,  2685,
    2698,  2703,  2709,  2723,  2724,  2728,  2731,  2734,  2742,  2743,
    2744,  2749,  2748,  2760,  2768,  2774,  2786,  2787,  2788,  2789,
    2792,  2795,  2804,  2818,  2837,  2843,  2849,  2863,  2874,  2890,
    2893,  2913,  2917,  2921,  2925,  2932,  2937,  2943,  2952,  2957,
    2964,  2972,  2982,  2987,  2994,  3002,  3012,  3027,  3032,  3039,
    3046,  3054,  3062,  3069,  3080,  3084,  3091,  3122,  3123,  3127,
    3132,  3140,  3141,  3146,  3154,  3161,  3167,  3168,  3169,  3170,
    3174,  3175,  3176,  3180,  3184,  3192,  3193,  3199,  3206,  3213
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

#define YYPACT_NINF (-452)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-405)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      99,  -452,  -452,   127,    65,   127,  -452,  -452,   127,  -452,
    -452,   -44,    45,    66,  -452,  -452,  -452,  -452,    55,  -452,
      42,   268,  -452,  -452,   172,   138,   117,   185,   224,   225,
     303,   268,  -452,   218,  -452,  -452,  -452,  -452,  -452,   323,
    -452,  -452,   210,    96,   311,  -452,   301,  -452,   242,  -452,
     281,  -452,   251,  -452,  -452,   262,  1384,  -452,  -452,  -452,
     401,   257,  -452,   266,   401,  -452,     7,  -452,   273,  -452,
    -452,   380,  -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,
    -452,  -452,  -452,  -452,  -452,  1384,  -452,  -452,  -452,  -452,
    -452,    32,   370,  -452,  -452,  -452,  -452,   127,   401,   294,
     306,  -452,   165,   180,   180,  1322,    34,   425,  -452,  1467,
     118,   169,  1322,   433,   -44,  -452,  -452,  -452,   362,  -452,
    -452,  -452,  -452,   143,   302,   364,   397,   352,  -452,   412,
     428,  -452,  -452,  -452,   452,   441,  -452,  -452,   483,   442,
    -452,   504,   474,  -452,  -452,    88,   313,  -452,  -452,  -452,
    -452,     2,  -452,   443,   444,  -452,    43,  -452,  -452,  -452,
    -452,  -452,  1467,  -452,  -452,  -452,  -452,   557,   448,   445,
     447,  -452,   118,   118,  -452,  -452,  -452,  -452,   155,   451,
    -452,  -452,   437,   453,   524,    38,   539,   455,  -452,   219,
    -452,    80,   502,   567,  -452,  -452,   444,   297,   687,   503,
    -452,  -452,   297,   506,    37,  1322,   401,  -452,  -452,   444,
    -452,  -452,   586,   456,   457,   804,  -452,  -452,  -452,   180,
    -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,   450,   454,
     451,  -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,
    -452,  -452,  -452,   458,    82,  -452,   321,    23,   228,  -452,
     460,  -452,   461,  -452,  -452,   463,  -452,  -452,  -452,  -452,
     327,  -452,  -452,   567,   567,   473,   374,  -452,  -452,  -452,
    -452,   180,  -452,   470,   479,  -452,  -452,   485,  -452,   387,
    -452,   486,  -452,   528,   492,   487,  -452,  -452,    30,   180,
     493,   494,   513,   533,   594,   180,   595,  -452,   444,   180,
    -452,  -452,   238,   623,   500,  -452,   127,  1023,   444,  -452,
    -452,   444,   509,  -452,  -452,   508,   434,   440,  -452,   525,
    -452,  -452,  -452,  -452,  -452,    -5,   110,  -452,  -452,  -452,
    -452,  -452,  -452,   516,  -452,   567,   517,   567,   165,   636,
    -452,  -452,  -452,  -452,   519,  -452,   388,  -452,  -452,  -452,
    -452,   118,   520,   401,  -452,   538,   451,   523,   921,  -452,
     529,   530,   434,   440,  -452,   540,  -452,   651,   567,   567,
    -452,   505,   451,  -452,  -452,   586,   236,  -452,   180,  -452,
      30,   444,    30,    60,    30,   245,   556,   556,    60,    30,
     550,   437,   535,   535,   535,  -452,   567,  -452,   390,  -452,
     541,   491,  -452,   101,  1467,   444,  -452,  -452,    80,   491,
    -452,   567,   491,   180,  -452,    98,   451,  -452,  -452,  -452,
      30,   435,   476,  1227,  -452,   544,   619,   451,  -452,  -452,
    -452,  -452,  -452,   444,   546,    59,   545,  -452,  -452,  -452,
     552,  -452,  -452,  1227,  -452,  -452,  1227,  1227,   547,   561,
     465,   548,   180,  -452,  -452,   180,  -452,  -452,   448,   505,
    -452,   586,  1467,   451,  -452,  -452,  1125,  -452,   921,   553,
    -452,   555,  1125,  1125,  1125,   451,  -452,  -452,  -452,   672,
    -452,  -452,  -452,   395,   586,   527,    83,  -452,  -452,   444,
    -452,   537,  -452,  -452,    30,    -6,  -452,    30,    30,  -452,
    -452,   593,  -452,  -452,  -452,   463,   463,  -452,  -452,  -452,
     567,   365,  -452,  -452,  -452,   676,  -452,  -452,  -452,  -452,
     564,   581,  -452,   582,   584,  -452,   676,  -452,  -452,  -452,
    -452,  -452,   677,  -452,  -452,  -452,    58,  -452,  -452,  -452,
    -452,   127,  -452,   587,   440,  -452,  -452,  -452,   578,  -452,
    -452,  -452,    35,   403,  -452,  -452,  -452,  -452,   672,  -452,
    -452,  -452,  -452,  -452,  -452,   588,   440,  -452,  -452,  -452,
    -452,  -452,   404,   591,   463,  -452,  -452,  -452,  -452,    30,
    -452,  -452,   600,  -452,   598,   599,   585,   219,  -452,  -452,
    -452,  -452,   304,   505,   451,   601,   405,  -452,  -452,   444,
     602,  1023,  -452,   567,   604,  -452,  -452,   548,  -452,  -452,
     921,  -452,   535,  -452,  -452,  -452,  -452,  -452,    31,  -452,
      33,   672,  -452,   567,  -452,   567,    51,  -452,  -452,  -452,
     604,   567,  -452,  -452,   463,   255,  -452,   219,  -452,   406,
    -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,  -452,   255,
      69,  -452,  -452,  -452,  -452,   248,  -452,  -452,  -452
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   403,   404,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   407,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     238,     0,   239,   240,   241,   242,   243,   251,   244,   245,
     246,   247,   248,   249,   250,    28,    29,    33,    31,    32,
      36,   387,   387,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   387,   387,   387,     0,   396,     0,   146,     0,
     391,   400,     0,     0,    45,    49,    51,    34,     0,    71,
      70,   389,   390,   164,   165,     0,   161,     0,   212,     0,
       0,   223,   225,   226,     0,   230,   217,   221,     0,   229,
     210,     0,     0,   213,   216,   260,   260,   222,   224,   220,
     154,     0,    74,     0,   258,   153,    66,   232,   211,   228,
     155,   227,     0,    76,   398,   399,   397,     0,     0,   164,
     165,   147,   391,   391,   388,   402,   401,   394,     0,     0,
      46,    47,     0,     0,     0,     0,     0,   231,   219,   387,
     218,     0,     0,     0,   215,   214,     0,   387,     0,     0,
     261,   262,   387,     0,   387,     0,     0,   149,   264,   259,
      68,    69,     0,     0,     0,     0,    64,   392,   393,   387,
     318,   203,   319,   384,   385,   386,   204,   205,     0,     0,
       0,   191,   190,   192,   188,   181,   183,   185,   186,   195,
     196,   193,   194,   408,   409,   197,   387,   387,     0,   112,
     404,   166,   404,   174,   175,   168,   171,   173,   167,   237,
       0,   365,   367,     0,     0,   143,     0,   101,   107,   108,
     151,   387,   383,     0,   376,   377,   382,   379,   163,     0,
     368,     0,   309,     0,     0,    91,    92,   100,   361,   387,
     164,   165,     0,     0,     0,   387,     0,   230,     0,   387,
     229,   314,     0,     0,     0,   269,   188,     0,   258,   321,
     317,   258,     0,   266,   268,   270,   273,   275,   277,   279,
     281,   285,   286,   288,   289,     0,   283,   284,   287,   267,
     338,   340,   339,   350,   351,   405,     0,   405,   387,     0,
      75,    78,    77,   265,   190,    88,     0,    81,    83,    85,
      86,   391,   408,     0,   395,     0,     0,   291,     0,   306,
       0,   292,   296,   298,   300,   302,   304,     0,     0,     0,
     184,     0,     0,   199,   200,     0,   179,   176,   387,   115,
     361,   128,   361,   361,   361,   179,   110,   110,   361,   361,
     133,     0,     0,     0,     0,   236,     0,   162,     0,   372,
       0,     0,   156,   387,     0,   258,   106,   234,     0,     0,
     233,     0,     0,   387,   157,   387,     0,   363,    98,   362,
     361,     0,     0,     0,   231,     0,   343,     0,   308,   320,
     310,   311,   290,     0,     0,     0,     0,   148,   322,   263,
       0,   252,   253,     0,   254,   255,     0,     0,   346,     0,
       0,     0,   387,   406,   158,   387,    73,    72,     0,     0,
      67,     0,     0,     0,    80,    79,     0,   307,     0,     0,
      63,     0,     0,     0,     0,     0,   201,   202,   208,   189,
     206,   209,   187,     0,     0,     0,   361,   116,   126,   129,
     124,     0,   123,   127,   361,   110,   111,   361,   361,   121,
     122,     0,   109,   134,   113,   169,   170,   172,   366,   235,
       0,     0,   144,   145,   408,    95,   102,   152,   150,   378,
       0,     0,   369,     0,     0,    99,    95,    93,   364,    97,
     274,   341,     0,   344,   325,   323,     0,   324,   326,   327,
     352,     0,   282,   271,   276,   278,   280,   347,   348,   316,
     312,   315,     0,     0,   355,   151,   151,    65,    89,    82,
      84,    87,   297,   295,   305,   293,   299,   301,   303,   182,
     207,   198,     0,   180,   130,   125,   177,   178,   118,   361,
     120,   117,     0,   373,     0,     0,     0,   387,   381,   380,
     371,   370,   387,     0,     0,     0,     0,   330,   409,   256,
       0,     0,   349,     0,   357,   359,   354,     0,   159,   160,
       0,   132,     0,   119,   135,   374,   375,    96,     0,   104,
       0,   342,   345,     0,   328,     0,   333,   257,   353,   272,
     358,     0,   356,   294,   131,     0,   103,   387,    94,     0,
     331,   336,   337,   335,   332,   334,   360,   139,   140,     0,
       0,   137,   141,   105,   329,     0,   136,   138,   142
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -452,  -452,   726,   385,  -452,  -452,   622,  -452,   719,  -452,
    -452,   708,  -452,  -452,  -452,   655,  -452,  -452,  -452,  -452,
    -452,   685,  -452,   643,  -452,  -452,  -452,   690,   293,  -452,
     -90,  -452,   640,   549,  -338,   299,  -452,   565,   163,   232,
     351,  -452,  -452,  -389,   431,  -357,  -452,   379,   526,  -452,
    -452,  -452,  -452,   122,  -321,  -186,    -8,  -452,  -452,   -58,
    -190,  -452,     3,   372,  -452,   589,  -359,   383,  -346,   536,
     542,  -452,  -213,  -170,  -452,  -184,  -167,  -452,  -441,  -452,
    -452,   -29,  -452,  -452,    -3,   418,  -339,  -452,  -181,   642,
    -141,   -69,  -452,  -452,  -452,  -304,  -452,   347,   353,  -344,
    -188,  -452,  -345,  -452,   325,   328,  -210,  -452,  -452,   415,
    -452,  -452,  -452,  -452,   348,  -452,  -452,  -452,  -452,  -452,
    -452,  -452,   177,   178,  -452,  -452,  -452,  -452,  -452,  -452,
    -452,  -452,  -452,  -452,  -452,   195,   202,   -56,  -452,  -452,
     410,  -452,   396,  -452,   298,  -452,  -452,   402,  -168,  -452,
    -102,  -146,   -73,  -452,  -452,  -452,   -35,   488,   -12,  -451,
    -430
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     181,    65,    66,    67,    46,    47,    50,    51,   216,    87,
     308,    88,   151,   152,   346,   347,   459,   284,   285,   587,
     286,   266,   618,   267,   119,   497,   248,   249,   380,   381,
     502,   503,   635,   650,   651,   268,   107,   108,   309,   348,
     269,   404,   405,   154,   155,   156,   255,   256,   257,   383,
     384,    89,   235,   310,   371,   237,   238,   239,   479,   480,
     157,   311,   159,   160,   161,   443,   446,   626,   207,   199,
     208,   209,   312,   313,   314,   315,   316,   317,   318,   319,
     359,   360,   361,   362,   363,   364,   365,   366,   321,   322,
     323,   324,   325,   550,   326,   240,   327,   328,   535,   537,
     538,   539,   596,   597,   644,   645,   329,   330,   593,   331,
     450,   332,   333,   334,   553,   554,   604,   418,   419,   260,
     261,   279,   280,   398,   399,   273,   274,   275,   241,   242,
     109,   174,   110,   111,   167,   177,     7,   452,   243,   244,
     245
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   121,   122,   436,   200,   200,    20,   288,    52,   236,
     320,   287,   288,   469,   516,   150,   287,   370,   558,   150,
      68,    91,   150,   276,   473,    52,   217,   218,   349,    68,
     498,    53,   162,   505,   506,   102,   636,   483,   638,   162,
     338,   385,   377,    69,    92,   350,    15,   153,    53,    15,
      91,   171,    69,    90,   153,   282,    15,    16,   210,   211,
     236,   164,   114,    68,    97,     9,    15,    16,   343,    15,
     163,   416,   150,    92,   641,   647,   158,   163,    12,   530,
     158,   406,    90,   158,   113,   598,    69,   270,   253,   254,
     648,    15,   223,   224,   120,   270,   496,   373,   374,   420,
     270,   416,   526,   546,   213,   515,   599,    15,    21,    15,
     417,   448,    15,     1,     2,   150,     1,     2,   198,   320,
     165,    48,   150,   563,   416,   204,   574,   437,   449,   205,
     438,   642,   162,   158,    98,   643,   283,   166,   579,   351,
     417,   103,   104,   467,     1,     2,   572,   153,   251,   258,
     103,   104,   621,   106,   105,   103,   104,   428,   637,   482,
     415,   259,   106,   417,   603,   212,    24,   106,    17,   270,
     163,   341,   598,   262,   598,   595,   158,   271,    22,   277,
     196,   281,   540,   158,    33,   289,   236,   270,   541,   491,
     289,   349,   656,   599,   342,   599,   339,   272,   619,   649,
     352,   118,   236,   528,   375,   462,    34,   198,   350,     3,
     197,   367,   198,    35,   533,   265,   103,   104,   265,   103,
     104,   175,    49,   525,   518,   288,  -313,   473,   106,   287,
      15,   106,   176,   513,   512,   320,   172,   173,   382,   387,
     276,   521,   520,  -313,   524,   523,   236,   430,   653,    15,
     561,   397,   400,   634,   647,   320,   562,   236,   320,   320,
     -26,   647,   569,    43,   568,   633,  -403,   253,   254,   648,
    -403,   435,   183,    15,   253,   254,   648,   349,   219,     1,
       2,    36,   205,   103,   104,   150,    25,   426,    37,   652,
     431,   429,   534,   236,   350,   106,    26,   629,   103,   104,
     349,   270,   351,   652,   652,   236,    39,   486,    15,   652,
     106,   270,   489,   270,   150,    15,   495,   350,   464,    62,
      27,    38,    28,   453,   488,   453,   490,   492,   493,   657,
     457,    29,   499,   500,   657,   283,   265,   103,   104,   376,
     377,   465,   283,    41,   585,   343,   158,   494,   343,   106,
     555,   390,    42,   556,   343,   391,   476,   477,   484,   481,
     198,    54,   378,   352,   529,   485,    55,   484,    58,   198,
     487,   150,   150,    61,   485,   158,    15,   584,   649,   658,
      94,   622,   228,   229,   262,   649,   251,   258,   351,   514,
      10,   271,    95,    10,   150,    99,   277,   514,   100,   281,
     514,   379,   288,   289,   560,   196,   287,    59,    60,   476,
     477,   351,    15,   320,   265,   103,   104,   116,     1,     2,
     -90,   265,   103,   104,   236,  -404,   117,   106,   168,  -404,
     575,   184,   158,   158,   106,   202,   179,   198,   578,   103,
     104,   580,   581,   186,  -114,   187,    15,   481,  -114,   352,
     395,   106,     1,   250,   396,   158,   246,   247,   627,   220,
     221,   222,    15,   223,   224,   225,   226,   227,   228,   229,
       1,   250,   352,   220,   221,   222,    15,   223,   224,   225,
     226,   227,   228,   229,   182,   270,   185,    15,   103,   104,
     270,   230,   112,     1,   252,   253,   254,   402,   400,   514,
     106,   403,    15,   223,   224,   188,   600,   231,   228,   229,
     410,   460,   478,   509,   411,   461,    15,   510,   571,   169,
     170,   231,   461,   613,   514,   232,   606,   611,   624,   654,
     607,   461,   625,   625,   190,   270,   549,   433,   434,   232,
     605,     1,   252,   253,   254,   573,   253,   254,   441,   442,
     189,   233,   444,   445,   253,   254,   576,   577,   608,   609,
     201,   201,   192,   191,   193,   233,   194,   195,   198,   214,
     215,   206,   263,   234,   183,   271,   184,   264,    15,   368,
     289,   481,   335,   369,   353,   337,   372,   234,   354,   392,
     393,   605,   394,   407,   220,   221,   222,    15,   223,   224,
     225,   226,   227,   290,   291,   401,   408,   413,   125,   409,
     412,   514,   126,   514,   415,   414,   127,    70,   128,   646,
     129,   130,   421,   422,   423,   271,   424,   425,   427,   131,
     132,   133,   432,   134,   439,   440,   447,   135,   451,   458,
     454,   136,   231,  -210,   137,    72,    73,    74,   463,   466,
     468,   474,   470,   138,   475,   139,    75,   471,   496,   501,
     344,    76,   141,    77,   142,   511,   531,   532,   536,   543,
     542,    78,   565,   143,   144,   145,   146,   548,   564,   570,
     547,    79,   552,    80,   147,   148,   233,   582,   586,   588,
      81,   149,    82,    83,    84,   220,   221,   222,    15,   223,
     224,   225,   226,   227,   290,   291,   589,   590,   345,   591,
     594,   602,   292,   617,   601,   610,   106,   293,    70,   128,
     612,   129,   614,   615,   616,   628,   294,   295,   623,     8,
     131,   132,   133,   631,   134,   296,   180,    23,   297,    40,
     101,   115,   136,   231,   298,   137,    72,    73,    74,    96,
      93,   557,   178,   299,   340,   620,   300,    75,   592,   301,
     559,   232,    76,   141,    77,   142,   527,   336,   302,   456,
     504,   655,    78,   386,   143,   144,   517,   507,   303,   196,
     472,   278,    79,   388,    80,   147,   148,   233,   203,   389,
     544,    81,   149,    82,    83,    84,   304,   566,   551,   545,
     639,   567,   632,   640,   305,   630,   508,   522,   583,   306,
     519,   307,   220,   221,   222,    15,   223,   224,   225,   226,
     227,   290,   291,     0,     0,   455,     0,     0,     0,   355,
       0,     0,     0,     0,   293,    70,   128,     0,   129,     0,
       0,     0,     0,     0,   356,     0,     0,   131,   132,   133,
       0,   134,     0,     0,     0,   297,     0,     0,     0,   136,
     231,   298,   137,    72,    73,    74,     0,     0,     0,     0,
     299,     0,     0,   300,    75,     0,   301,     0,   232,    76,
     141,    77,   142,     0,     0,   302,     0,     0,     0,    78,
       0,   143,   144,     0,     0,   303,   196,     0,     0,    79,
       0,    80,   147,   148,   233,     0,     0,     0,    81,   149,
      82,    83,    84,   304,     0,     0,     0,     0,     0,     0,
       0,   357,     0,     0,     0,     0,   234,     0,   358,   220,
     221,   222,    15,   223,   224,   225,   226,   227,   290,   291,
       0,     0,     0,     0,     0,     0,   355,     0,     0,     0,
       0,   293,    70,   128,     0,   129,     0,     0,     0,     0,
       0,   356,     0,     0,   131,   132,   133,     0,   134,     0,
       0,     0,   297,     0,     0,     0,   136,   231,   298,   137,
      72,    73,    74,     0,     0,     0,     0,   299,     0,     0,
     300,    75,     0,   301,     0,   232,    76,   141,    77,   142,
       0,     0,   302,     0,     0,     0,    78,     0,   143,   144,
       0,     0,   303,   196,     0,     0,    79,     0,    80,   147,
     148,   233,     0,     0,     0,    81,   149,    82,    83,    84,
     304,   220,   221,   222,    15,   223,   224,   225,   226,   227,
     290,   291,     0,   234,     0,   358,     0,     0,   292,     0,
       0,     0,     0,   293,    70,   128,     0,   129,     0,     0,
       0,     0,     0,     0,     0,     0,   131,   132,   133,     0,
     134,     0,     0,     0,   297,     0,     0,     0,   136,   231,
     298,   137,    72,    73,    74,     0,     0,     0,     0,   299,
       0,     0,   300,    75,     0,   301,     0,   232,    76,   141,
      77,   142,     0,     0,   302,     0,     0,     0,    78,     0,
     143,   144,     0,     0,   303,   196,     0,     0,    79,     0,
      80,   147,   148,   233,     0,     0,     0,    81,   149,    82,
      83,    84,   304,   220,   221,   222,    15,   223,   224,   225,
     226,   227,   290,   291,     0,   234,     0,   307,     0,     0,
       0,     0,     0,     0,     0,   293,    70,   128,     0,   129,
       0,     0,     0,     0,     0,   356,     0,     0,   131,   132,
     133,     0,   134,     0,     0,     0,   297,     0,     0,     0,
     136,   231,   298,   137,    72,    73,    74,     0,     0,     0,
       0,   299,     0,     0,   300,    75,     0,   301,     0,   232,
      76,   141,    77,   142,     0,     0,   302,     0,     0,     0,
      78,     0,   143,   144,     0,     0,   303,   196,     0,     0,
      79,     0,    80,   147,   148,   233,     0,     0,     0,    81,
     149,    82,    83,    84,   304,   220,   221,   222,    15,   223,
     224,   225,   226,   227,   290,   291,     0,   234,     0,   358,
       0,     0,     0,     0,     0,     0,     0,   293,    70,   128,
       0,   129,     0,     0,     0,     0,     0,     0,     0,     0,
     131,   132,   133,     0,   134,     0,     0,     0,   297,     0,
       0,     0,   136,   231,   298,   137,    72,    73,    74,     0,
       0,     0,     0,   299,     0,     0,   300,    75,     0,   301,
       0,   232,    76,   141,    77,   142,     0,     0,   302,     0,
       0,     0,    78,     0,   143,   144,     0,     0,   303,   196,
       0,     0,    79,     0,    80,   147,   148,   233,     0,     0,
       0,    81,   149,    82,    83,    84,   304,     0,     0,   123,
     124,     0,     0,     0,   125,     0,     0,     0,   126,   234,
       0,   307,   127,    70,   128,     0,   129,   130,     0,     0,
       0,     0,     0,     0,     0,   131,   132,   133,     0,   134,
       0,     0,     0,   135,     0,     0,     0,   136,     0,     0,
     137,    72,    73,    74,     0,     0,     0,     0,     0,   138,
       0,   139,    75,     0,     0,    15,   140,    76,   141,    77,
     142,     1,     2,     0,     0,     0,     0,    78,     0,   143,
     144,   145,   146,     0,     0,    70,     0,    79,     0,    80,
     147,   148,     0,     0,     0,     0,    81,   149,    82,    83,
      84,     0,     0,    71,     0,     0,     0,     0,     0,     0,
       0,     0,     0,    72,    73,    74,     0,     0,     0,     0,
       0,     0,   106,     0,    75,     0,     0,     0,     0,    76,
       0,    77,     0,     0,     0,     0,     0,     0,     0,    78,
       0,     0,     0,     0,     0,     0,     0,     0,     0,    79,
       0,    80,     0,     0,   169,   170,     0,     0,    81,   125,
      82,    83,    84,   126,     0,     0,     0,   127,    70,   128,
       0,   129,   130,     0,     0,     0,     0,     0,     0,     0,
     131,   132,   133,     0,   134,     0,     0,     0,   135,     0,
       0,     0,   136,     0,     0,   137,    72,    73,    74,     0,
       0,     0,     0,     0,   138,     0,   139,    75,     0,     0,
       0,   140,    76,   141,    77,   142,     0,     0,     0,     0,
       0,     0,    78,     0,   143,   144,   145,   146,     0,     0,
       0,     0,    79,     0,    80,   147,   148,     0,     0,     0,
       0,    81,   149,    82,    83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   103,   104,   307,   145,   146,    18,   197,    43,   179,
     198,   197,   202,   358,   403,   105,   202,   230,   459,   109,
      55,    56,   112,   191,   363,    60,   172,   173,   212,    64,
     387,    43,   105,   392,   393,     3,     5,   375,     5,   112,
       3,    18,    19,    55,    56,   212,    11,   105,    60,    11,
      85,   109,    64,    56,   112,   196,    11,    12,    15,    16,
     230,    27,    97,    98,    57,     0,    11,    12,   209,    11,
     105,    41,   162,    85,    23,     6,   105,   112,   122,   423,
     109,   271,    85,   112,    92,   536,    98,   189,    19,    20,
      21,    11,    12,    13,   102,   197,   102,    15,    16,   289,
     202,    41,     4,   447,   162,     4,   536,    11,    42,    11,
      80,   116,    11,    17,    18,   205,    17,    18,   124,   307,
      86,    25,   212,   468,    41,   123,   485,   308,   133,   127,
     311,    80,   205,   162,   127,    84,    38,   103,   495,   212,
      80,   118,   119,   356,    17,    18,   484,   205,   183,   184,
     118,   119,   593,   130,   122,   118,   119,   298,   127,   372,
     127,   123,   130,    80,   129,   122,   124,   130,   123,   271,
     205,   206,   623,   185,   625,   117,   205,   189,   123,   191,
      92,   193,   123,   212,    12,   197,   356,   289,   129,   129,
     202,   375,   123,   623,   206,   625,   204,   117,   587,   130,
     212,    36,   372,   416,   122,   351,    68,   124,   375,   110,
     122,   219,   124,    96,   427,   117,   118,   119,   117,   118,
     119,    52,   126,   413,   405,   415,   116,   566,   130,   415,
      11,   130,    63,   401,   401,   423,   118,   119,   246,   247,
     408,   409,   409,   133,   412,   412,   416,     9,   637,    11,
     463,   263,   264,   612,     6,   443,   466,   427,   446,   447,
      50,     6,   475,    53,   474,   610,   123,    19,    20,    21,
     127,   306,   129,    11,    19,    20,    21,   461,   123,    17,
      18,    96,   127,   118,   119,   375,    18,   295,    64,   635,
     302,   299,   433,   463,   461,   130,    28,   601,   118,   119,
     484,   403,   375,   649,   650,   475,     3,   376,    11,   655,
     130,   413,   381,   415,   404,    11,   385,   484,   353,    57,
      52,    96,    54,   335,   380,   337,   382,   383,   384,   650,
     338,    63,   388,   389,   655,    38,   117,   118,   119,    18,
      19,   353,    38,   125,   511,   486,   375,   102,   489,   130,
     452,   123,    29,   455,   495,   127,   368,   369,   122,   371,
     124,    50,    41,   375,   420,   129,    65,   122,   126,   124,
     378,   461,   462,   122,   129,   404,    11,    12,   130,   131,
     123,   594,    17,    18,   396,   130,   421,   422,   461,   401,
       5,   403,   126,     8,   484,   122,   408,   409,    18,   411,
     412,    80,   592,   415,   462,    92,   592,   126,   127,   421,
     422,   484,    11,   601,   117,   118,   119,   123,    17,    18,
     123,   117,   118,   119,   594,   123,   120,   130,     3,   127,
     486,   129,   461,   462,   130,   122,     3,   124,   494,   118,
     119,   497,   498,    46,   123,    93,    11,   459,   127,   461,
     123,   130,    17,    18,   127,   484,    19,    20,   599,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      17,    18,   484,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,   122,   587,   122,    11,   118,   119,
     592,    40,   122,    17,    18,    19,    20,   123,   510,   511,
     130,   127,    11,    12,    13,    93,   541,    56,    17,    18,
     123,   123,     7,   123,   127,   127,    11,   127,   123,    17,
      18,    56,   127,   579,   536,    74,   123,   123,   123,   123,
     127,   127,   127,   127,    82,   637,    71,    37,    38,    74,
     552,    17,    18,    19,    20,    18,    19,    20,   114,   115,
     122,   100,   112,   113,    19,    20,    19,    20,   555,   556,
     145,   146,    79,   122,   122,   100,    62,    93,   124,    12,
     122,   128,    33,   122,   129,   587,   129,   122,    11,   129,
     592,   593,    79,   129,   128,    79,   128,   122,   131,   129,
     129,   603,   129,   123,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,   132,   127,    79,    22,   124,
     124,   623,    26,   625,   127,   123,    30,    31,    32,   631,
      34,    35,   129,   129,   111,   637,    93,    33,    33,    43,
      44,    45,     9,    47,   125,   127,   111,    51,   122,     3,
     123,    55,    56,   124,    58,    59,    60,    61,   128,   111,
     127,   111,   123,    67,     3,    69,    70,   127,   102,   109,
      74,    75,    76,    77,    78,   124,   122,    48,   122,   117,
     125,    85,   117,    87,    88,    89,    90,   116,   125,     7,
     133,    95,   134,    97,    98,    99,   100,    94,    12,   125,
     104,   105,   106,   107,   108,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,   125,   125,   122,   125,
      33,   133,    25,   128,   127,   127,   130,    30,    31,    32,
     129,    34,   122,   125,   125,   123,    39,    40,   127,     3,
      43,    44,    45,   129,    47,    48,   114,    18,    51,    31,
      85,    98,    55,    56,    57,    58,    59,    60,    61,    64,
      60,   458,   112,    66,   205,   592,    69,    70,   526,    72,
     461,    74,    75,    76,    77,    78,   415,   202,    81,   338,
     391,   649,    85,   247,    87,    88,   404,   394,    91,    92,
     362,   192,    95,   247,    97,    98,    99,   100,   146,   247,
     443,   104,   105,   106,   107,   108,   109,   472,   450,   446,
     623,   473,   607,   625,   117,   603,   396,   411,   510,   122,
     408,   124,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    -1,    -1,   337,    -1,    -1,    -1,    25,
      -1,    -1,    -1,    -1,    30,    31,    32,    -1,    34,    -1,
      -1,    -1,    -1,    -1,    40,    -1,    -1,    43,    44,    45,
      -1,    47,    -1,    -1,    -1,    51,    -1,    -1,    -1,    55,
      56,    57,    58,    59,    60,    61,    -1,    -1,    -1,    -1,
      66,    -1,    -1,    69,    70,    -1,    72,    -1,    74,    75,
      76,    77,    78,    -1,    -1,    81,    -1,    -1,    -1,    85,
      -1,    87,    88,    -1,    -1,    91,    92,    -1,    -1,    95,
      -1,    97,    98,    99,   100,    -1,    -1,    -1,   104,   105,
     106,   107,   108,   109,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   117,    -1,    -1,    -1,    -1,   122,    -1,   124,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      -1,    -1,    -1,    -1,    -1,    -1,    25,    -1,    -1,    -1,
      -1,    30,    31,    32,    -1,    34,    -1,    -1,    -1,    -1,
      -1,    40,    -1,    -1,    43,    44,    45,    -1,    47,    -1,
      -1,    -1,    51,    -1,    -1,    -1,    55,    56,    57,    58,
      59,    60,    61,    -1,    -1,    -1,    -1,    66,    -1,    -1,
      69,    70,    -1,    72,    -1,    74,    75,    76,    77,    78,
      -1,    -1,    81,    -1,    -1,    -1,    85,    -1,    87,    88,
      -1,    -1,    91,    92,    -1,    -1,    95,    -1,    97,    98,
      99,   100,    -1,    -1,    -1,   104,   105,   106,   107,   108,
     109,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    -1,   122,    -1,   124,    -1,    -1,    25,    -1,
      -1,    -1,    -1,    30,    31,    32,    -1,    34,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    43,    44,    45,    -1,
      47,    -1,    -1,    -1,    51,    -1,    -1,    -1,    55,    56,
      57,    58,    59,    60,    61,    -1,    -1,    -1,    -1,    66,
      -1,    -1,    69,    70,    -1,    72,    -1,    74,    75,    76,
      77,    78,    -1,    -1,    81,    -1,    -1,    -1,    85,    -1,
      87,    88,    -1,    -1,    91,    92,    -1,    -1,    95,    -1,
      97,    98,    99,   100,    -1,    -1,    -1,   104,   105,   106,
     107,   108,   109,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    -1,   122,    -1,   124,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    30,    31,    32,    -1,    34,
      -1,    -1,    -1,    -1,    -1,    40,    -1,    -1,    43,    44,
      45,    -1,    47,    -1,    -1,    -1,    51,    -1,    -1,    -1,
      55,    56,    57,    58,    59,    60,    61,    -1,    -1,    -1,
      -1,    66,    -1,    -1,    69,    70,    -1,    72,    -1,    74,
      75,    76,    77,    78,    -1,    -1,    81,    -1,    -1,    -1,
      85,    -1,    87,    88,    -1,    -1,    91,    92,    -1,    -1,
      95,    -1,    97,    98,    99,   100,    -1,    -1,    -1,   104,
     105,   106,   107,   108,   109,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    -1,   122,    -1,   124,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    30,    31,    32,
      -1,    34,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      43,    44,    45,    -1,    47,    -1,    -1,    -1,    51,    -1,
      -1,    -1,    55,    56,    57,    58,    59,    60,    61,    -1,
      -1,    -1,    -1,    66,    -1,    -1,    69,    70,    -1,    72,
      -1,    74,    75,    76,    77,    78,    -1,    -1,    81,    -1,
      -1,    -1,    85,    -1,    87,    88,    -1,    -1,    91,    92,
      -1,    -1,    95,    -1,    97,    98,    99,   100,    -1,    -1,
      -1,   104,   105,   106,   107,   108,   109,    -1,    -1,    17,
      18,    -1,    -1,    -1,    22,    -1,    -1,    -1,    26,   122,
      -1,   124,    30,    31,    32,    -1,    34,    35,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    43,    44,    45,    -1,    47,
      -1,    -1,    -1,    51,    -1,    -1,    -1,    55,    -1,    -1,
      58,    59,    60,    61,    -1,    -1,    -1,    -1,    -1,    67,
      -1,    69,    70,    -1,    -1,    11,    74,    75,    76,    77,
      78,    17,    18,    -1,    -1,    -1,    -1,    85,    -1,    87,
      88,    89,    90,    -1,    -1,    31,    -1,    95,    -1,    97,
      98,    99,    -1,    -1,    -1,    -1,   104,   105,   106,   107,
     108,    -1,    -1,    49,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    59,    60,    61,    -1,    -1,    -1,    -1,
      -1,    -1,   130,    -1,    70,    -1,    -1,    -1,    -1,    75,
      -1,    77,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    85,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    95,
      -1,    97,    -1,    -1,    17,    18,    -1,    -1,   104,    22,
     106,   107,   108,    26,    -1,    -1,    -1,    30,    31,    32,
      -1,    34,    35,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      43,    44,    45,    -1,    47,    -1,    -1,    -1,    51,    -1,
      -1,    -1,    55,    -1,    -1,    58,    59,    60,    61,    -1,
      -1,    -1,    -1,    -1,    67,    -1,    69,    70,    -1,    -1,
      -1,    74,    75,    76,    77,    78,    -1,    -1,    -1,    -1,
      -1,    -1,    85,    -1,    87,    88,    89,    90,    -1,    -1,
      -1,    -1,    95,    -1,    97,    98,    99,    -1,    -1,    -1,
      -1,   104,   105,   106,   107,   108
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    17,    18,   110,   136,   137,   138,   291,   137,     0,
     138,   139,   122,   140,   141,    11,    12,   123,   142,   143,
     293,    42,   123,   143,   124,    18,    28,    52,    54,    63,
     144,   145,   146,    12,    68,    96,    96,    64,    96,     3,
     146,   125,    29,    53,   147,   148,   159,   160,    25,   126,
     161,   162,   291,   293,    50,    65,   151,   152,   126,   126,
     127,   122,    57,   153,   154,   156,   157,   158,   291,   293,
      31,    49,    59,    60,    61,    70,    75,    77,    85,    95,
      97,   104,   106,   107,   108,   149,   150,   164,   166,   206,
     219,   291,   293,   162,   123,   126,   156,    57,   127,   122,
      18,   150,     3,   118,   119,   122,   130,   191,   192,   285,
     287,   288,   122,   191,   291,   158,   123,   120,    36,   179,
     191,   285,   285,    17,    18,    22,    26,    30,    32,    34,
      35,    43,    44,    45,    47,    51,    55,    58,    67,    69,
      74,    76,    78,    87,    88,    89,    90,    98,    99,   105,
     165,   167,   168,   194,   198,   199,   200,   215,   216,   217,
     218,   219,   287,   291,    27,    86,   103,   289,     3,    17,
      18,   194,   118,   119,   286,    52,    63,   290,   167,     3,
     141,   155,   122,   129,   129,   122,    46,    93,    93,   122,
      82,   122,    79,   122,    62,    93,    92,   122,   124,   224,
     225,   244,   122,   224,   123,   127,   128,   223,   225,   226,
      15,    16,   122,   194,    12,   122,   163,   286,   286,   123,
       8,     9,    10,    12,    13,    14,    15,    16,    17,    18,
      40,    56,    74,   100,   122,   207,   208,   210,   211,   212,
     250,   283,   284,   293,   294,   295,    19,    20,   181,   182,
      18,   291,    18,    19,    20,   201,   202,   203,   291,   123,
     274,   275,   293,    33,   122,   117,   176,   178,   190,   195,
     285,   293,   117,   280,   281,   282,   283,   293,   200,   276,
     277,   293,   225,    38,   172,   173,   175,   190,   195,   293,
      17,    18,    25,    30,    39,    40,    48,    51,    57,    66,
      69,    72,    81,    91,   109,   117,   122,   124,   165,   193,
     208,   216,   227,   228,   229,   230,   231,   232,   233,   234,
     235,   243,   244,   245,   246,   247,   249,   251,   252,   261,
     262,   264,   266,   267,   268,    79,   172,    79,     3,   191,
     168,   291,   293,   225,    74,   122,   169,   170,   194,   210,
     211,   287,   293,   128,   131,    25,    40,   117,   124,   235,
     236,   237,   238,   239,   240,   241,   242,   191,   129,   129,
     207,   209,   128,    15,    16,   122,    18,    19,    41,    80,
     183,   184,   191,   204,   205,    18,   183,   191,   204,   205,
     123,   127,   129,   129,   129,   123,   127,   293,   278,   279,
     293,   132,   123,   127,   196,   197,   195,   123,   127,   124,
     123,   127,   124,    79,   123,   127,    41,    80,   272,   273,
     195,   129,   129,   111,    93,    33,   191,    33,   225,   191,
       9,   293,     9,    37,    38,   291,   230,   223,   223,   125,
     127,   114,   115,   220,   112,   113,   221,   111,   116,   133,
     265,   122,   292,   293,   123,   292,   179,   191,     3,   171,
     123,   127,   286,   128,   291,   293,   111,   207,   127,   237,
     123,   127,   220,   221,   111,     3,   293,   293,     7,   213,
     214,   293,   207,   169,   122,   129,   226,   191,   272,   226,
     272,   129,   272,   272,   102,   226,   102,   180,   180,   272,
     272,   109,   185,   186,   182,   201,   201,   202,   275,   123,
     127,   124,   211,   283,   293,     4,   178,   198,   223,   282,
     211,   283,   277,   211,   283,   195,     4,   175,   207,   272,
     234,   122,    48,   207,   225,   253,   122,   254,   255,   256,
     123,   129,   125,   117,   232,   233,   234,   133,   116,    71,
     248,   249,   134,   269,   270,   285,   285,   163,   213,   170,
     194,   207,   241,   237,   125,   117,   239,   240,   241,   207,
       7,   123,   169,    18,   201,   272,    19,    20,   272,   180,
     272,   272,    94,   279,    12,   211,    12,   174,   125,   125,
     125,   125,   174,   263,    33,   117,   257,   258,   294,   295,
     291,   127,   133,   129,   271,   293,   123,   127,   197,   197,
     127,   123,   129,   272,   122,   125,   125,   128,   177,   178,
     173,   213,   207,   127,   123,   127,   222,   225,   123,   230,
     271,   129,   270,   237,   201,   187,     5,   127,     5,   257,
     258,    23,    80,    84,   259,   260,   293,     6,    21,   130,
     188,   189,   203,   178,   123,   188,   123,   189,   131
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
     172,   172,   173,   173,   173,   174,   174,   175,   175,   175,
     175,   176,   176,   176,   177,   177,   178,   178,   178,   179,
     180,   180,   181,   181,   182,   182,   182,   182,   182,   182,
     182,   182,   182,   182,   182,   182,   182,   182,   183,   183,
     184,   184,   184,   185,   185,   187,   186,   188,   188,   189,
     189,   189,   189,   190,   190,   190,   191,   192,   193,   194,
     195,   196,   197,   198,   198,   199,   199,   199,   199,   199,
     199,   199,   199,   199,   200,   200,   200,   200,   200,   200,
     200,   201,   201,   202,   203,   203,   204,   204,   204,   205,
     205,   206,   206,   207,   207,   208,   208,   208,   209,   208,
     210,   210,   210,   210,   210,   210,   210,   211,   211,   211,
     211,   211,   211,   212,   212,   212,   213,   213,   214,   214,
     215,   215,   216,   216,   216,   216,   216,   216,   216,   216,
     216,   216,   216,   216,   216,   216,   216,   216,   216,   217,
     217,   217,   218,   218,   218,   218,   218,   218,   219,   219,
     219,   219,   219,   219,   219,   219,   219,   219,   219,   219,
     219,   219,   220,   220,   221,   221,   222,   222,   223,   223,
     224,   224,   224,   225,   226,   226,   227,   227,   228,   229,
     229,   229,   229,   230,   230,   231,   231,   232,   232,   233,
     233,   234,   234,   235,   235,   235,   235,   235,   235,   235,
     235,   236,   236,   236,   236,   236,   237,   237,   238,   238,
     239,   239,   240,   240,   241,   241,   242,   242,   243,   244,
     245,   245,   246,   247,   247,   248,   248,   249,   250,   250,
     251,   251,   251,   252,   252,   253,   254,   254,   255,   256,
     257,   257,   258,   259,   259,   260,   260,   260,   261,   261,
     261,   263,   262,   264,   264,   264,   265,   265,   265,   265,
     266,   266,   267,   267,   268,   269,   269,   270,   270,   271,
     271,   272,   272,   273,   273,   274,   274,   275,   276,   276,
     277,   277,   278,   278,   279,   279,   280,   281,   281,   282,
     282,   282,   282,   282,   283,   283,   284,   285,   285,   285,
     285,   286,   286,   286,   287,   288,   289,   289,   289,   289,
     290,   290,   290,   291,   291,   292,   292,   293,   294,   295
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
       0,     1,     1,     3,     6,     0,     2,     3,     2,     3,
       1,     1,     3,     6,     1,     3,     2,     1,     1,     5,
       0,     1,     1,     3,     1,     2,     3,     4,     4,     5,
       4,     3,     3,     3,     3,     4,     3,     3,     1,     2,
       3,     5,     4,     0,     1,     0,     6,     1,     2,     1,
       1,     1,     3,     1,     3,     3,     1,     2,     2,     2,
       3,     0,     2,     1,     1,     1,     4,     4,     4,     6,
       6,     1,     4,     3,     1,     1,     3,     3,     3,     5,
       5,     1,     3,     1,     1,     1,     1,     3,     3,     1,
       3,     4,     7,     1,     2,     1,     1,     3,     0,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     4,     2,
       2,     3,     3,     1,     1,     1,     1,     2,     1,     1,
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
       2,     1,     2,     3,     3,     1,     1,     1,     3,     5,
       1,     3,     3,     0,     1,     1,     1,     1,     1,     1,
       1,     0,     5,     2,     3,     5,     1,     2,     2,     3,
       1,     1,     3,     5,     4,     1,     3,     2,     3,     1,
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
#line 330 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 1988 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 333 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 1994 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 331 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2000 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 331 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2006 "asn1p_y.c"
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
#line 492 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2278 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 495 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2286 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 501 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2296 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 506 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2305 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 523 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2311 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 528 "asn1p_y.y"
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
#line 2334 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 553 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2340 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 554 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2346 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 558 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2354 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 561 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2362 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 567 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2373 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 573 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2384 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 582 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2393 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 586 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2402 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 590 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2411 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 600 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2417 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 601 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2425 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 610 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2433 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 613 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2441 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 622 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2449 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 625 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2457 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 628 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2465 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 631 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2473 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 635 "asn1p_y.y"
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
#line 2495 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 658 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2501 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 659 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2509 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 668 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2524 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 681 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2532 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 684 "asn1p_y.y"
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
#line 2547 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 701 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2559 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 708 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2571 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 722 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2583 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 729 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2594 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 735 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2607 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 747 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2617 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 760 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2623 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 764 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2635 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 774 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2643 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 780 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2649 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 784 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2659 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 789 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2668 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 796 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2674 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 797 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2687 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 808 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2700 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 819 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2710 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 824 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2719 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 831 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2730 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 837 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2741 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 843 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2752 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 853 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2758 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 854 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2772 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 866 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2780 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 869 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2788 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 872 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2798 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 880 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2808 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 885 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2817 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 892 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2828 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 898 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2839 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 904 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2850 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 913 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2856 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 916 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 2869 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 924 "asn1p_y.y"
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
#line 2891 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 954 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2903 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 964 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2916 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 972 "asn1p_y.y"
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
#line 2947 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 998 "asn1p_y.y"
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
#line 2973 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1031 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 2985 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1038 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 2997 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1055 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3008 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1062 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3019 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1071 "asn1p_y.y"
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
#line 3035 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1082 "asn1p_y.y"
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
#line 3050 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1095 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3060 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1100 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3070 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1105 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3080 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1110 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3091 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1116 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3102 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1125 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3112 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1130 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3121 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1138 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3132 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: SimpleValue  */
#line 1144 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3145 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: DefinedValue  */
#line 1152 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3158 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: Identifier ':' Value  */
#line 1160 "asn1p_y.y"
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
#line 3177 "asn1p_y.c"
    break;

  case 88: /* $@2: %empty  */
#line 1174 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3183 "asn1p_y.c"
    break;

  case 89: /* ActualParameter: '{' $@2 Opaque  */
#line 1174 "asn1p_y.y"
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
#line 3199 "asn1p_y.c"
    break;

  case 90: /* optComponentTypeLists: %empty  */
#line 1202 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3205 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: ComponentTypeLists  */
#line 1203 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3211 "asn1p_y.c"
    break;

  case 92: /* ComponentTypeLists: ComponentType  */
#line 1206 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3221 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1211 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3233 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1218 "asn1p_y.y"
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
#line 3248 "asn1p_y.c"
    break;

  case 95: /* optVersionNumber: %empty  */
#line 1232 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3254 "asn1p_y.c"
    break;

  case 96: /* optVersionNumber: "number" ':'  */
#line 1233 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3260 "asn1p_y.c"
    break;

  case 97: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1237 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3273 "asn1p_y.c"
    break;

  case 98: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1245 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3284 "asn1p_y.c"
    break;

  case 99: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1251 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3297 "asn1p_y.c"
    break;

  case 100: /* ComponentType: ExtensionAndException  */
#line 1259 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3305 "asn1p_y.c"
    break;

  case 101: /* AlternativeTypeLists: AlternativeType  */
#line 1265 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3315 "asn1p_y.c"
    break;

  case 102: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1270 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3327 "asn1p_y.c"
    break;

  case 103: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1281 "asn1p_y.y"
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
#line 3349 "asn1p_y.c"
    break;

  case 104: /* AlternativeGroupTypes: AlternativeType  */
#line 1301 "asn1p_y.y"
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
#line 3365 "asn1p_y.c"
    break;

  case 105: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1312 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3379 "asn1p_y.c"
    break;

  case 106: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1324 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3390 "asn1p_y.c"
    break;

  case 107: /* AlternativeType: ExtensionAndException  */
#line 1330 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3398 "asn1p_y.c"
    break;

  case 108: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1333 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3407 "asn1p_y.c"
    break;

  case 109: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1340 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3419 "asn1p_y.c"
    break;

  case 110: /* optUNIQUE: %empty  */
#line 1350 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3425 "asn1p_y.c"
    break;

  case 111: /* optUNIQUE: TOK_UNIQUE  */
#line 1351 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3431 "asn1p_y.c"
    break;

  case 112: /* FieldSpec: ClassField  */
#line 1355 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3443 "asn1p_y.c"
    break;

  case 113: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1362 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3452 "asn1p_y.c"
    break;

  case 114: /* ClassField: TOK_typefieldreference  */
#line 1372 "asn1p_y.y"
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
#line 3467 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1382 "asn1p_y.y"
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
#line 3482 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1393 "asn1p_y.y"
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
#line 3498 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1406 "asn1p_y.y"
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
#line 3513 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1422 "asn1p_y.y"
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
#line 3539 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1448 "asn1p_y.y"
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
#line 3566 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1477 "asn1p_y.y"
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
#line 3582 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1490 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3596 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1501 "asn1p_y.y"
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
#line 3611 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1513 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3625 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1524 "asn1p_y.y"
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
#line 3640 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1536 "asn1p_y.y"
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
#line 3666 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1559 "asn1p_y.y"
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
#line 3681 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1571 "asn1p_y.y"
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
#line 3696 "asn1p_y.c"
    break;

  case 129: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1585 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3705 "asn1p_y.c"
    break;

  case 130: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1592 "asn1p_y.y"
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
#line 3730 "asn1p_y.c"
    break;

  case 131: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1612 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3743 "asn1p_y.c"
    break;

  case 132: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1620 "asn1p_y.y"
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
#line 3762 "asn1p_y.c"
    break;

  case 133: /* optWithSyntax: %empty  */
#line 1637 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3768 "asn1p_y.c"
    break;

  case 134: /* optWithSyntax: WithSyntax  */
#line 1638 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3776 "asn1p_y.c"
    break;

  case 135: /* $@3: %empty  */
#line 1645 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3782 "asn1p_y.c"
    break;

  case 136: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1647 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3790 "asn1p_y.c"
    break;

  case 137: /* WithSyntaxList: WithSyntaxToken  */
#line 1653 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3799 "asn1p_y.c"
    break;

  case 138: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1657 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3808 "asn1p_y.c"
    break;

  case 139: /* WithSyntaxToken: TOK_whitespace  */
#line 1664 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3817 "asn1p_y.c"
    break;

  case 140: /* WithSyntaxToken: TOK_Literal  */
#line 1668 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3831 "asn1p_y.c"
    break;

  case 141: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1677 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3840 "asn1p_y.c"
    break;

  case 142: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1681 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3848 "asn1p_y.c"
    break;

  case 143: /* ExtensionAndException: "..."  */
#line 1687 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3861 "asn1p_y.c"
    break;

  case 144: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1695 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3875 "asn1p_y.c"
    break;

  case 145: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1704 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3889 "asn1p_y.c"
    break;

  case 147: /* TaggedType: optTag UntaggedType  */
#line 1718 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3900 "asn1p_y.c"
    break;

  case 148: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1727 "asn1p_y.y"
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
#line 3924 "asn1p_y.c"
    break;

  case 149: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1749 "asn1p_y.y"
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
#line 3948 "asn1p_y.c"
    break;

  case 150: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1771 "asn1p_y.y"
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
#line 3975 "asn1p_y.c"
    break;

  case 151: /* NSTD_IndirectMarker: %empty  */
#line 1796 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 3984 "asn1p_y.c"
    break;

  case 152: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1803 "asn1p_y.y"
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
#line 4005 "asn1p_y.c"
    break;

  case 156: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1827 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4016 "asn1p_y.c"
    break;

  case 157: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1833 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4027 "asn1p_y.c"
    break;

  case 158: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1839 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4038 "asn1p_y.c"
    break;

  case 159: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1845 "asn1p_y.y"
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
#line 4057 "asn1p_y.c"
    break;

  case 160: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1859 "asn1p_y.y"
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
#line 4076 "asn1p_y.c"
    break;

  case 161: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1873 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4087 "asn1p_y.c"
    break;

  case 162: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1879 "asn1p_y.y"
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
#line 4104 "asn1p_y.c"
    break;

  case 163: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1891 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4116 "asn1p_y.c"
    break;

  case 164: /* ComplexTypeReference: TOK_typereference  */
#line 1906 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4129 "asn1p_y.c"
    break;

  case 165: /* ComplexTypeReference: TOK_capitalreference  */
#line 1914 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4142 "asn1p_y.c"
    break;

  case 166: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1922 "asn1p_y.y"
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
#line 4158 "asn1p_y.c"
    break;

  case 167: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1933 "asn1p_y.y"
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
#line 4174 "asn1p_y.c"
    break;

  case 168: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1944 "asn1p_y.y"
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
#line 4198 "asn1p_y.c"
    break;

  case 169: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1969 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4207 "asn1p_y.c"
    break;

  case 170: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1973 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4216 "asn1p_y.c"
    break;

  case 171: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 1980 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4229 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 1988 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4241 "asn1p_y.c"
    break;

  case 174: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2001 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4250 "asn1p_y.c"
    break;

  case 175: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2006 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4259 "asn1p_y.c"
    break;

  case 176: /* FieldName: TOK_typefieldreference  */
#line 2015 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4269 "asn1p_y.c"
    break;

  case 177: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2020 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4279 "asn1p_y.c"
    break;

  case 178: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2025 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4289 "asn1p_y.c"
    break;

  case 179: /* DefinedObjectClass: TOK_capitalreference  */
#line 2033 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4299 "asn1p_y.c"
    break;

  case 180: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2039 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4310 "asn1p_y.c"
    break;

  case 181: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2054 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4323 "asn1p_y.c"
    break;

  case 182: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2063 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4337 "asn1p_y.c"
    break;

  case 184: /* Value: TOK_CONTAINING Value  */
#line 2076 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4348 "asn1p_y.c"
    break;

  case 187: /* NonContainingValue: Identifier ':' Value  */
#line 2087 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4361 "asn1p_y.c"
    break;

  case 188: /* $@4: %empty  */
#line 2095 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4367 "asn1p_y.c"
    break;

  case 189: /* NonContainingValue: '{' $@4 Opaque  */
#line 2095 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
	}
#line 4377 "asn1p_y.c"
    break;

  case 190: /* SimpleValue: TOK_NULL  */
#line 2103 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4387 "asn1p_y.c"
    break;

  case 191: /* SimpleValue: TOK_FALSE  */
#line 2108 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4397 "asn1p_y.c"
    break;

  case 192: /* SimpleValue: TOK_TRUE  */
#line 2113 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4407 "asn1p_y.c"
    break;

  case 198: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2127 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4417 "asn1p_y.c"
    break;

  case 199: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2133 "asn1p_y.y"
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
#line 4440 "asn1p_y.c"
    break;

  case 200: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2151 "asn1p_y.y"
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
#line 4463 "asn1p_y.c"
    break;

  case 201: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2175 "asn1p_y.y"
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
#line 4482 "asn1p_y.c"
    break;

  case 202: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2189 "asn1p_y.y"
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
#line 4501 "asn1p_y.c"
    break;

  case 203: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2207 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4511 "asn1p_y.c"
    break;

  case 204: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2212 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4521 "asn1p_y.c"
    break;

  case 205: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2217 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4531 "asn1p_y.c"
    break;

  case 206: /* Opaque: OpaqueFirstToken  */
#line 2224 "asn1p_y.y"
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
#line 4547 "asn1p_y.c"
    break;

  case 207: /* Opaque: Opaque TOK_opaque  */
#line 2235 "asn1p_y.y"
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
#line 4564 "asn1p_y.c"
    break;

  case 209: /* OpaqueFirstToken: Identifier  */
#line 2250 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4573 "asn1p_y.c"
    break;

  case 210: /* BasicTypeId: TOK_NULL  */
#line 2256 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4579 "asn1p_y.c"
    break;

  case 212: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2262 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4585 "asn1p_y.c"
    break;

  case 213: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2263 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4591 "asn1p_y.c"
    break;

  case 214: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2264 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4597 "asn1p_y.c"
    break;

  case 215: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2265 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4603 "asn1p_y.c"
    break;

  case 216: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2266 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4609 "asn1p_y.c"
    break;

  case 217: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2267 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4615 "asn1p_y.c"
    break;

  case 218: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2268 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4621 "asn1p_y.c"
    break;

  case 219: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2269 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4627 "asn1p_y.c"
    break;

  case 220: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2270 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4633 "asn1p_y.c"
    break;

  case 221: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2271 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4639 "asn1p_y.c"
    break;

  case 222: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2272 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4645 "asn1p_y.c"
    break;

  case 223: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2273 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4651 "asn1p_y.c"
    break;

  case 224: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2274 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4657 "asn1p_y.c"
    break;

  case 225: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2275 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4663 "asn1p_y.c"
    break;

  case 226: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2276 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4669 "asn1p_y.c"
    break;

  case 229: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2285 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4675 "asn1p_y.c"
    break;

  case 230: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2286 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4681 "asn1p_y.c"
    break;

  case 231: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2287 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4687 "asn1p_y.c"
    break;

  case 232: /* BuiltinType: BasicTypeId  */
#line 2291 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4698 "asn1p_y.c"
    break;

  case 233: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2297 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4708 "asn1p_y.c"
    break;

  case 234: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2302 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4718 "asn1p_y.c"
    break;

  case 235: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2307 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4728 "asn1p_y.c"
    break;

  case 236: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2312 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4738 "asn1p_y.c"
    break;

  case 237: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2317 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4749 "asn1p_y.c"
    break;

  case 238: /* BasicString: TOK_BMPString  */
#line 2326 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4755 "asn1p_y.c"
    break;

  case 239: /* BasicString: TOK_GeneralString  */
#line 2327 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4764 "asn1p_y.c"
    break;

  case 240: /* BasicString: TOK_GraphicString  */
#line 2331 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4773 "asn1p_y.c"
    break;

  case 241: /* BasicString: TOK_IA5String  */
#line 2335 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4779 "asn1p_y.c"
    break;

  case 242: /* BasicString: TOK_ISO646String  */
#line 2336 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4785 "asn1p_y.c"
    break;

  case 243: /* BasicString: TOK_NumericString  */
#line 2337 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4791 "asn1p_y.c"
    break;

  case 244: /* BasicString: TOK_PrintableString  */
#line 2338 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4797 "asn1p_y.c"
    break;

  case 245: /* BasicString: TOK_T61String  */
#line 2339 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4806 "asn1p_y.c"
    break;

  case 246: /* BasicString: TOK_TeletexString  */
#line 2343 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4812 "asn1p_y.c"
    break;

  case 247: /* BasicString: TOK_UniversalString  */
#line 2344 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4818 "asn1p_y.c"
    break;

  case 248: /* BasicString: TOK_UTF8String  */
#line 2345 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4824 "asn1p_y.c"
    break;

  case 249: /* BasicString: TOK_VideotexString  */
#line 2346 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 4833 "asn1p_y.c"
    break;

  case 250: /* BasicString: TOK_VisibleString  */
#line 2350 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 4839 "asn1p_y.c"
    break;

  case 251: /* BasicString: TOK_ObjectDescriptor  */
#line 2351 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 4845 "asn1p_y.c"
    break;

  case 256: /* optConstraint: %empty  */
#line 2363 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4851 "asn1p_y.c"
    break;

  case 258: /* optManyConstraints: %empty  */
#line 2368 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4857 "asn1p_y.c"
    break;

  case 260: /* optSizeOrConstraint: %empty  */
#line 2373 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 4863 "asn1p_y.c"
    break;

  case 262: /* optSizeOrConstraint: SizeConstraint  */
#line 2375 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 4871 "asn1p_y.c"
    break;

  case 263: /* Constraint: '(' ConstraintSpec ')'  */
#line 2381 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 4879 "asn1p_y.c"
    break;

  case 265: /* ManyConstraints: ManyConstraints Constraint  */
#line 2388 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 4891 "asn1p_y.c"
    break;

  case 269: /* ElementSetSpecs: "..."  */
#line 2402 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 4900 "asn1p_y.c"
    break;

  case 271: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2407 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 4911 "asn1p_y.c"
    break;

  case 272: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2413 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 4924 "asn1p_y.c"
    break;

  case 274: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2425 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 4932 "asn1p_y.c"
    break;

  case 276: /* Unions: Unions UnionMark Intersections  */
#line 2432 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4940 "asn1p_y.c"
    break;

  case 278: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2439 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4948 "asn1p_y.c"
    break;

  case 280: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2447 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 4956 "asn1p_y.c"
    break;

  case 282: /* Elements: '(' ElementSetSpec ')'  */
#line 2454 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 4969 "asn1p_y.c"
    break;

  case 283: /* SubtypeElements: SingleValue  */
#line 2465 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 4980 "asn1p_y.c"
    break;

  case 284: /* SubtypeElements: ContainedSubtype  */
#line 2471 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 4991 "asn1p_y.c"
    break;

  case 290: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2484 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5003 "asn1p_y.c"
    break;

  case 291: /* VSElementSetSpecs: "..."  */
#line 2494 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5012 "asn1p_y.c"
    break;

  case 293: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2499 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5023 "asn1p_y.c"
    break;

  case 294: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2505 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5036 "asn1p_y.c"
    break;

  case 295: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2514 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5047 "asn1p_y.c"
    break;

  case 297: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2524 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5055 "asn1p_y.c"
    break;

  case 299: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2531 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5063 "asn1p_y.c"
    break;

  case 301: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2538 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5071 "asn1p_y.c"
    break;

  case 303: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2545 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5079 "asn1p_y.c"
    break;

  case 305: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2552 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5092 "asn1p_y.c"
    break;

  case 307: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2564 "asn1p_y.y"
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
#line 5107 "asn1p_y.c"
    break;

  case 308: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2578 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5115 "asn1p_y.c"
    break;

  case 309: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2583 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5123 "asn1p_y.c"
    break;

  case 310: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2588 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5133 "asn1p_y.c"
    break;

  case 311: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2593 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5147 "asn1p_y.c"
    break;

  case 312: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2605 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5159 "asn1p_y.c"
    break;

  case 314: /* LowerEndValue: TOK_MIN  */
#line 2615 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5168 "asn1p_y.c"
    break;

  case 316: /* UpperEndValue: TOK_MAX  */
#line 2622 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5177 "asn1p_y.c"
    break;

  case 318: /* BitStringValue: TOK_bstring  */
#line 2630 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5187 "asn1p_y.c"
    break;

  case 319: /* BitStringValue: TOK_hstring  */
#line 2635 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5197 "asn1p_y.c"
    break;

  case 320: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2643 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5207 "asn1p_y.c"
    break;

  case 321: /* ContainedSubtype: DefinedUntaggedType  */
#line 2649 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5217 "asn1p_y.c"
    break;

  case 322: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2655 "asn1p_y.y"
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
#line 5232 "asn1p_y.c"
    break;

  case 323: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2672 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5240 "asn1p_y.c"
    break;

  case 324: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2675 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5250 "asn1p_y.c"
    break;

  case 328: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2683 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5256 "asn1p_y.c"
    break;

  case 329: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2685 "asn1p_y.y"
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
#line 5273 "asn1p_y.c"
    break;

  case 330: /* TypeConstraints: NamedConstraint  */
#line 2698 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5283 "asn1p_y.c"
    break;

  case 331: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2703 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5292 "asn1p_y.c"
    break;

  case 332: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2709 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5305 "asn1p_y.c"
    break;

  case 333: /* optPresenceConstraint: %empty  */
#line 2723 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5311 "asn1p_y.c"
    break;

  case 334: /* optPresenceConstraint: PresenceConstraint  */
#line 2724 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5317 "asn1p_y.c"
    break;

  case 335: /* PresenceConstraint: TOK_PRESENT  */
#line 2728 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5325 "asn1p_y.c"
    break;

  case 336: /* PresenceConstraint: TOK_ABSENT  */
#line 2731 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5333 "asn1p_y.c"
    break;

  case 337: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2734 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5341 "asn1p_y.c"
    break;

  case 341: /* $@5: %empty  */
#line 2749 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5347 "asn1p_y.c"
    break;

  case 342: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2749 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5360 "asn1p_y.c"
    break;

  case 343: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2760 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5373 "asn1p_y.c"
    break;

  case 344: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2768 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5384 "asn1p_y.c"
    break;

  case 345: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2774 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5398 "asn1p_y.c"
    break;

  case 346: /* ConstraintRangeSpec: ".."  */
#line 2786 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5404 "asn1p_y.c"
    break;

  case 347: /* ConstraintRangeSpec: ".." '<'  */
#line 2787 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5410 "asn1p_y.c"
    break;

  case 348: /* ConstraintRangeSpec: '<' ".."  */
#line 2788 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5416 "asn1p_y.c"
    break;

  case 349: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2789 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5422 "asn1p_y.c"
    break;

  case 350: /* TableConstraint: SimpleTableConstraint  */
#line 2792 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5430 "asn1p_y.c"
    break;

  case 351: /* TableConstraint: ComponentRelationConstraint  */
#line 2795 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5438 "asn1p_y.c"
    break;

  case 352: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2804 "asn1p_y.y"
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
#line 5456 "asn1p_y.c"
    break;

  case 353: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2818 "asn1p_y.y"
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
#line 5477 "asn1p_y.c"
    break;

  case 354: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2837 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5485 "asn1p_y.c"
    break;

  case 355: /* AtNotationList: AtNotationElement  */
#line 2843 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5496 "asn1p_y.c"
    break;

  case 356: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2849 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5509 "asn1p_y.c"
    break;

  case 357: /* AtNotationElement: '@' ComponentIdList  */
#line 2863 "asn1p_y.y"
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
#line 5525 "asn1p_y.c"
    break;

  case 358: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2874 "asn1p_y.y"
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
#line 5542 "asn1p_y.c"
    break;

  case 359: /* ComponentIdList: Identifier  */
#line 2890 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5550 "asn1p_y.c"
    break;

  case 360: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2893 "asn1p_y.y"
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
#line 5566 "asn1p_y.c"
    break;

  case 361: /* optMarker: %empty  */
#line 2913 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5575 "asn1p_y.c"
    break;

  case 362: /* optMarker: Marker  */
#line 2917 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5581 "asn1p_y.c"
    break;

  case 363: /* Marker: TOK_OPTIONAL  */
#line 2921 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5590 "asn1p_y.c"
    break;

  case 364: /* Marker: TOK_DEFAULT Value  */
#line 2925 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5599 "asn1p_y.c"
    break;

  case 365: /* IdentifierList: IdentifierElement  */
#line 2932 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5609 "asn1p_y.c"
    break;

  case 366: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 2937 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5618 "asn1p_y.c"
    break;

  case 367: /* IdentifierElement: Identifier  */
#line 2943 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5630 "asn1p_y.c"
    break;

  case 368: /* NamedNumberList: NamedNumber  */
#line 2952 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5640 "asn1p_y.c"
    break;

  case 369: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 2957 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5649 "asn1p_y.c"
    break;

  case 370: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 2964 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5662 "asn1p_y.c"
    break;

  case 371: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 2972 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5675 "asn1p_y.c"
    break;

  case 372: /* NamedBitList: NamedBit  */
#line 2982 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5685 "asn1p_y.c"
    break;

  case 373: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 2987 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5694 "asn1p_y.c"
    break;

  case 374: /* NamedBit: Identifier '(' "number" ')'  */
#line 2994 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5707 "asn1p_y.c"
    break;

  case 375: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3002 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5720 "asn1p_y.c"
    break;

  case 376: /* Enumerations: UniverationList  */
#line 3012 "asn1p_y.y"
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
#line 5738 "asn1p_y.c"
    break;

  case 377: /* UniverationList: UniverationElement  */
#line 3027 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5748 "asn1p_y.c"
    break;

  case 378: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3032 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5757 "asn1p_y.c"
    break;

  case 379: /* UniverationElement: Identifier  */
#line 3039 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5769 "asn1p_y.c"
    break;

  case 380: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3046 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5782 "asn1p_y.c"
    break;

  case 381: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3054 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5795 "asn1p_y.c"
    break;

  case 382: /* UniverationElement: SignedNumber  */
#line 3062 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 5807 "asn1p_y.c"
    break;

  case 383: /* UniverationElement: "..."  */
#line 3069 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 5820 "asn1p_y.c"
    break;

  case 384: /* SignedNumber: "number"  */
#line 3080 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5829 "asn1p_y.c"
    break;

  case 385: /* SignedNumber: "negative number"  */
#line 3084 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 5838 "asn1p_y.c"
    break;

  case 386: /* RealValue: TOK_realnumber  */
#line 3091 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 5847 "asn1p_y.c"
    break;

  case 387: /* optTag: %empty  */
#line 3122 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5853 "asn1p_y.c"
    break;

  case 388: /* optTag: Tag optJerInstructions  */
#line 3123 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 5862 "asn1p_y.c"
    break;

  case 389: /* optTag: TOK_jer_base64 optTag  */
#line 3127 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5872 "asn1p_y.c"
    break;

  case 390: /* optTag: TOK_jer_instruction optTag  */
#line 3132 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5882 "asn1p_y.c"
    break;

  case 391: /* optJerInstructions: %empty  */
#line 3140 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 5888 "asn1p_y.c"
    break;

  case 392: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3141 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 5898 "asn1p_y.c"
    break;

  case 393: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3146 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 5908 "asn1p_y.c"
    break;

  case 394: /* Tag: TagTypeValue TagPlicit  */
#line 3154 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 5917 "asn1p_y.c"
    break;

  case 395: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3161 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 5926 "asn1p_y.c"
    break;

  case 396: /* TagClass: %empty  */
#line 3167 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 5932 "asn1p_y.c"
    break;

  case 397: /* TagClass: TOK_UNIVERSAL  */
#line 3168 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 5938 "asn1p_y.c"
    break;

  case 398: /* TagClass: TOK_APPLICATION  */
#line 3169 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 5944 "asn1p_y.c"
    break;

  case 399: /* TagClass: TOK_PRIVATE  */
#line 3170 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 5950 "asn1p_y.c"
    break;

  case 400: /* TagPlicit: %empty  */
#line 3174 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 5956 "asn1p_y.c"
    break;

  case 401: /* TagPlicit: TOK_IMPLICIT  */
#line 3175 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 5962 "asn1p_y.c"
    break;

  case 402: /* TagPlicit: TOK_EXPLICIT  */
#line 3176 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 5968 "asn1p_y.c"
    break;

  case 403: /* TypeRefName: TOK_typereference  */
#line 3180 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5977 "asn1p_y.c"
    break;

  case 404: /* TypeRefName: TOK_capitalreference  */
#line 3184 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5986 "asn1p_y.c"
    break;

  case 405: /* optIdentifier: %empty  */
#line 3192 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 5992 "asn1p_y.c"
    break;

  case 406: /* optIdentifier: Identifier  */
#line 3193 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6000 "asn1p_y.c"
    break;

  case 407: /* Identifier: "identifier"  */
#line 3199 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6009 "asn1p_y.c"
    break;

  case 408: /* IdentifierAsReference: Identifier  */
#line 3206 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6019 "asn1p_y.c"
    break;

  case 409: /* IdentifierAsValue: IdentifierAsReference  */
#line 3213 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6027 "asn1p_y.c"
    break;


#line 6031 "asn1p_y.c"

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

#line 3217 "asn1p_y.y"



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


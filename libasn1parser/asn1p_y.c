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
static int parameterized_set_text(const asn1p_constraint_t *ct);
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


#line 235 "asn1p_y.c"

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
  YYSYMBOL_Type = 193,                     /* Type  */
  YYSYMBOL_TaggedType = 194,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 195,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 196,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 197,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 198,      /* NSTD_IndirectMarker  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 199, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 200,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 201,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 202,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 203, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 204, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 205,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 206,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 207,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 208,          /* ValueAssignment  */
  YYSYMBOL_Value = 209,                    /* Value  */
  YYSYMBOL_NonContainingValue = 210,       /* NonContainingValue  */
  YYSYMBOL_211_4 = 211,                    /* $@4  */
  YYSYMBOL_SimpleValue = 212,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 213,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 214, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 215,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 216,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 217,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 218,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 219, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 220,              /* BuiltinType  */
  YYSYMBOL_BasicString = 221,              /* BasicString  */
  YYSYMBOL_UnionMark = 222,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 223,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 224,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 225,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 226,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 227,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 228,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 229,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 230,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 231,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 232,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 233,                   /* Unions  */
  YYSYMBOL_Intersections = 234,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 235,     /* IntersectionElements  */
  YYSYMBOL_Elements = 236,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 237,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 238,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 239,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 240,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 241,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 242,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 243,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 244,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 245,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 246,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 247,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 248,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 249,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 250,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 251,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 252,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 253,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 254,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 255,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 256,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 257,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 258,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 259,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 260,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 261,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 262,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 263,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 264,    /* UserDefinedConstraint  */
  YYSYMBOL_265_5 = 265,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 266,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 267,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 268,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 269,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 270, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 271,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 272,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 273,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 274,                /* optMarker  */
  YYSYMBOL_Marker = 275,                   /* Marker  */
  YYSYMBOL_IdentifierList = 276,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 277,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 278,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 279,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 280,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 281,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 282,             /* Enumerations  */
  YYSYMBOL_UniverationList = 283,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 284,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 285,             /* SignedNumber  */
  YYSYMBOL_RealValue = 286,                /* RealValue  */
  YYSYMBOL_optTag = 287,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 288,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 289,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 290,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 291,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 292,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 293,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 294,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 295,            /* optIdentifier  */
  YYSYMBOL_Identifier = 296,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 297,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 298         /* IdentifierAsValue  */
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
#define YYLAST   1821

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  137
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  162
/* YYNRULES -- Number of rules.  */
#define YYNRULES  421
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  677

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
       0,   501,   501,   504,   510,   515,   532,   532,   562,   563,
     567,   570,   576,   582,   591,   595,   599,   609,   610,   619,
     622,   631,   634,   637,   640,   644,   667,   668,   677,   690,
     693,   710,   717,   731,   738,   744,   756,   769,   770,   773,
     783,   789,   790,   793,   798,   805,   806,   817,   828,   833,
     840,   846,   852,   862,   863,   875,   878,   881,   889,   894,
     901,   907,   913,   922,   925,   933,   963,   973,   981,  1007,
    1040,  1047,  1064,  1071,  1080,  1091,  1104,  1109,  1114,  1119,
    1125,  1134,  1139,  1146,  1147,  1153,  1156,  1164,  1172,  1186,
    1186,  1215,  1216,  1219,  1224,  1231,  1245,  1246,  1250,  1258,
    1264,  1272,  1278,  1283,  1294,  1314,  1325,  1337,  1343,  1346,
    1353,  1363,  1364,  1368,  1375,  1385,  1395,  1406,  1419,  1435,
    1461,  1490,  1503,  1514,  1526,  1537,  1549,  1572,  1584,  1597,
    1598,  1605,  1625,  1633,  1650,  1651,  1658,  1657,  1666,  1670,
    1677,  1681,  1690,  1694,  1700,  1708,  1717,  1728,  1731,  1740,
    1762,  1784,  1809,  1816,  1835,  1836,  1839,  1840,  1846,  1852,
    1858,  1872,  1886,  1892,  1904,  1919,  1927,  1935,  1946,  1957,
    1982,  1986,  1994,  1998,  2002,  2007,  2020,  2028,  2037,  2041,
    2046,  2055,  2060,  2065,  2073,  2079,  2094,  2103,  2115,  2116,
    2125,  2126,  2127,  2135,  2135,  2144,  2149,  2154,  2159,  2160,
    2161,  2162,  2166,  2168,  2175,  2183,  2189,  2207,  2231,  2245,
    2263,  2267,  2275,  2280,  2285,  2292,  2303,  2317,  2318,  2324,
    2325,  2330,  2331,  2332,  2333,  2334,  2335,  2336,  2337,  2338,
    2339,  2340,  2341,  2342,  2343,  2344,  2345,  2346,  2353,  2354,
    2355,  2359,  2365,  2370,  2375,  2380,  2385,  2394,  2395,  2399,
    2403,  2404,  2405,  2406,  2407,  2411,  2412,  2413,  2414,  2418,
    2419,  2426,  2426,  2427,  2427,  2431,  2432,  2436,  2437,  2441,
    2442,  2443,  2449,  2455,  2456,  2465,  2465,  2467,  2470,  2474,
    2475,  2481,  2492,  2493,  2499,  2500,  2506,  2507,  2514,  2515,
    2521,  2522,  2533,  2539,  2545,  2546,  2548,  2549,  2550,  2552,
    2562,  2566,  2567,  2573,  2582,  2591,  2592,  2598,  2599,  2605,
    2606,  2612,  2613,  2619,  2620,  2631,  2632,  2646,  2651,  2656,
    2661,  2673,  2682,  2683,  2689,  2690,  2695,  2698,  2703,  2711,
    2717,  2723,  2740,  2743,  2749,  2750,  2750,  2751,  2753,  2766,
    2771,  2777,  2791,  2792,  2796,  2799,  2802,  2810,  2811,  2812,
    2817,  2816,  2828,  2836,  2842,  2854,  2855,  2856,  2857,  2860,
    2863,  2872,  2886,  2905,  2913,  2938,  2944,  2958,  2969,  2985,
    2988,  3008,  3012,  3016,  3020,  3027,  3032,  3038,  3047,  3052,
    3059,  3067,  3077,  3082,  3089,  3097,  3107,  3122,  3127,  3134,
    3141,  3149,  3157,  3164,  3175,  3179,  3186,  3217,  3218,  3222,
    3226,  3231,  3239,  3240,  3245,  3257,  3269,  3276,  3282,  3283,
    3284,  3285,  3289,  3290,  3291,  3295,  3299,  3307,  3308,  3314,
    3321,  3328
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

#define YYPACT_NINF (-497)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-417)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
     116,  -497,  -497,   139,    69,   139,  -497,  -497,   139,  -497,
    -497,   -20,    31,    93,  -497,  -497,  -497,  -497,    57,  -497,
      22,   261,  -497,  -497,   151,   120,   152,   208,   129,   213,
     238,   261,  -497,   233,  -497,  -497,  -497,  -497,  -497,   310,
    -497,  -497,   276,   123,   314,  -497,   322,  -497,   268,  -497,
     287,  -497,   274,  -497,  -497,   334,  1619,  -497,  -497,  -497,
     275,   281,  -497,   295,   275,  -497,    25,  -497,   306,  -497,
    -497,   420,  -497,  -497,  -497,  -497,  -497,  -497,  -497,  -497,
    -497,  -497,  -497,  -497,  -497,  1619,  -497,  -497,  -497,  -497,
    -497,    92,   321,  -497,  -497,  -497,  -497,   139,   275,   332,
     325,  -497,   114,   167,   167,   693,   126,   456,  -497,  1711,
    -497,   360,    65,   693,   461,   -20,  -497,  -497,  -497,   350,
    -497,  -497,  -497,  -497,  -497,   364,   413,   368,   451,   407,
    -497,   437,   401,  -497,  -497,  -497,   457,   425,  -497,  -497,
     491,   462,  -497,   510,   487,  -497,  -497,    27,   158,  -497,
    -497,  -497,  -497,    -1,  -497,   459,   473,  -497,    83,  -497,
    -497,  -497,  -497,  -497,  1711,  -497,  -497,  -497,  -497,   586,
     477,   471,   472,  -497,   360,   360,   474,  -497,  -497,  -497,
     143,   452,  -497,  -497,   495,   349,   499,    72,   572,   481,
    -497,   128,  -497,   293,   415,   610,  -497,  -497,   473,   262,
     888,   541,  -497,  -497,   262,   542,    46,   693,   275,  -497,
    -497,   473,  -497,  -497,   600,   496,   492,  1007,  -497,  -497,
    -497,  -497,   167,  -497,  -497,  -497,  -497,  -497,  -497,  -497,
    -497,  -497,   500,   507,   452,  -497,  -497,  -497,  -497,  -497,
    -497,  -497,  -497,  -497,  -497,  -497,  -497,   509,    97,  -497,
     458,    78,   150,  -497,  -497,   511,  -497,  -497,  -497,   513,
    -497,  -497,   517,  -497,  -497,  -497,  -497,   249,  -497,  -497,
     610,   610,   506,   259,  -497,  -497,  -497,  -497,   167,  -497,
     505,   512,  -497,  -497,   524,  -497,   323,  -497,   525,  -497,
     571,   529,   526,  -497,  -497,    50,   167,   528,   533,   543,
     573,   630,   167,   631,  -497,   473,   167,  -497,  -497,    81,
     658,   508,  -497,   139,  1245,   473,  -497,  -497,   473,   546,
    -497,  -497,   545,   449,   466,  -497,   557,  -497,  -497,  -497,
    -497,  -497,    87,   136,  -497,  -497,  -497,   551,  -497,  -497,
     558,  -497,   610,   556,   610,   114,   680,  -497,  -497,  -497,
    -497,   559,  -497,   348,  -497,  -497,  -497,  -497,  -497,   360,
     554,   275,  -497,   575,   452,   564,  1126,  -497,   561,   565,
     449,   466,  -497,   582,  -497,   695,   335,   610,  -497,   493,
     452,  -497,  -497,   600,   131,  -497,   167,  -497,    50,   473,
      50,    98,    50,   216,   592,   592,    98,    50,   593,   495,
     563,   563,   563,  -497,   610,  -497,   408,  -497,   577,   516,
    -497,   106,  1711,   473,  -497,  -497,   293,   516,  -497,   610,
     516,   167,  -497,   312,   452,  -497,  -497,  -497,    50,   494,
     464,  1483,  -497,   587,   664,   452,  -497,  -497,  -497,  -497,
    -497,   473,   591,   232,   589,  -497,  -497,  -497,   599,  -497,
    -497,  1483,  -497,  -497,  1483,  1483,   584,   602,  1602,   595,
     595,   167,  -497,  -497,   167,  -497,  -497,   477,   493,  -497,
     600,   785,   452,  -497,  -497,  1364,  -497,  1126,   596,  -497,
     603,  1364,  1364,  1364,   452,  -497,   604,   609,  -497,   727,
    -497,  -497,  -497,   430,   600,   502,    14,  -497,  -497,   473,
    -497,   570,  -497,  -497,    50,   -32,  -497,    50,    50,  -497,
    -497,   639,  -497,  -497,  -497,   517,   517,  -497,  -497,  -497,
     610,   532,  -497,  -497,  -497,   722,  -497,  -497,  -497,  -497,
     614,   616,  -497,   617,   618,  -497,   722,  -497,  -497,  -497,
    -497,  -497,   702,  -497,  -497,  -497,    45,  -497,  -497,  -497,
    -497,   139,  -497,   619,   466,  -497,  -497,  -497,   612,  -497,
    -497,  -497,    30,   431,  -497,   432,  -497,  -497,  -497,   727,
    -497,  -497,  -497,  -497,  -497,  -497,   620,   466,  -497,  -497,
    -497,   600,   600,  -497,  -497,   433,   621,   517,  -497,  -497,
    -497,  -497,    50,  -497,  -497,   627,  -497,   632,   633,   628,
     128,  -497,  -497,  -497,  -497,   318,   493,   452,   634,   438,
    -497,  -497,   473,   636,  1245,  -497,   610,   626,  -497,  -497,
     595,  -497,  -497,  -497,  1126,   439,   446,  -497,   563,  -497,
    -497,  -497,  -497,  -497,     4,  -497,    34,   727,  -497,   610,
    -497,   610,   214,  -497,  -497,  -497,   626,   610,  -497,  -497,
    -497,  -497,   517,    54,  -497,   128,  -497,   448,  -497,  -497,
    -497,  -497,  -497,  -497,  -497,  -497,  -497,    54,    59,  -497,
    -497,  -497,  -497,    85,  -497,  -497,  -497
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   415,   416,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   419,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    53,     0,     0,    27,    37,    54,     0,    57,
       0,    58,    60,    62,     7,    41,     0,    38,    56,    55,
       0,     0,    40,     0,    42,    43,     0,    48,    50,    52,
     247,     0,   248,   249,   250,   251,   252,   260,   253,   254,
     255,   256,   257,   258,   259,    28,    29,    33,    31,    32,
      36,   397,   397,    59,    61,    39,    44,     0,     0,     0,
      35,    30,   397,   397,   397,     0,   408,     0,   147,     0,
     399,   402,   412,     0,     0,    45,    49,    51,    34,     0,
      71,    70,   400,   401,   172,   165,   166,     0,   162,     0,
     221,     0,     0,   232,   234,   235,     0,   239,   226,   230,
       0,   238,   219,     0,     0,   222,   225,   269,   269,   231,
     233,   229,   155,     0,    74,     0,   267,   154,    66,   241,
     220,   237,   156,   236,     0,    76,   410,   411,   409,     0,
       0,   165,   166,   148,   402,   402,   398,   414,   413,   406,
       0,     0,    46,    47,     0,     0,     0,     0,     0,   240,
     228,   397,   227,     0,     0,     0,   224,   223,     0,   397,
       0,     0,   270,   271,   397,     0,   397,     0,     0,   150,
     273,   268,    68,    69,     0,     0,     0,     0,    64,   403,
     404,   405,   397,   327,   212,   328,   203,   394,   395,   396,
     213,   214,     0,     0,     0,   196,   195,   197,   193,   186,
     188,   190,   191,   200,   201,   198,   199,   420,   421,   202,
     397,   397,     0,   113,   173,   416,   175,   167,   174,   416,
     179,   180,   169,   176,   178,   168,   246,     0,   375,   377,
       0,     0,   144,     0,   102,   108,   109,   152,   397,   393,
       0,   386,   387,   392,   389,   164,     0,   378,     0,   318,
       0,     0,    92,    93,   101,   371,   397,   165,   166,     0,
       0,     0,   397,     0,   239,     0,   397,   238,   323,     0,
       0,     0,   278,   193,     0,   267,   330,   326,   267,     0,
     275,   277,   279,   282,   284,   286,   288,   290,   294,   295,
     297,   298,     0,   292,   293,   296,   276,   347,   349,   348,
     359,   360,   417,     0,   417,   397,     0,    75,    78,    77,
     274,   195,    89,     0,    81,    83,    86,    87,    85,   402,
     420,     0,   407,     0,     0,   300,     0,   315,     0,   301,
     305,   307,   309,   311,   313,     0,     0,     0,   189,     0,
       0,   206,   207,     0,   184,   181,   397,   116,   371,   129,
     371,   371,   371,   184,   111,   111,   371,   371,   134,     0,
       0,     0,     0,   245,     0,   163,     0,   382,     0,     0,
     157,   397,     0,   267,   107,   243,     0,     0,   242,     0,
       0,   397,   158,   397,     0,   373,    99,   372,   371,     0,
       0,     0,   240,     0,   352,     0,   317,   329,   319,   320,
     299,     0,     0,     0,     0,   149,   331,   272,     0,   261,
     262,     0,   263,   264,     0,     0,   355,     0,     0,     0,
       0,   397,   418,   159,   397,    73,    72,     0,     0,    67,
       0,     0,     0,    80,    79,     0,   316,     0,     0,    63,
       0,     0,     0,     0,     0,   204,   208,   209,   217,   194,
     215,   218,   192,     0,     0,     0,   371,   117,   127,   130,
     125,     0,   124,   128,   371,   111,   112,   371,   371,   122,
     123,     0,   110,   135,   114,   170,   171,   177,   376,   244,
       0,     0,   145,   146,   420,    96,   103,   153,   151,   388,
       0,     0,   379,     0,     0,   100,    96,    94,   374,    98,
     283,   350,     0,   353,   334,   332,     0,   333,   335,   336,
     361,     0,   291,   280,   285,   287,   289,   356,   357,   325,
     321,   324,     0,     0,   365,     0,   152,   152,    65,    90,
      82,    84,    88,   306,   304,   314,   302,   308,   310,   312,
     187,     0,     0,   216,   205,     0,   185,   131,   126,   182,
     183,   119,   371,   121,   118,     0,   383,     0,     0,     0,
     397,   391,   390,   381,   380,   397,     0,     0,     0,     0,
     339,   421,   265,     0,     0,   358,     0,   367,   369,   364,
       0,   363,   160,   161,     0,     0,     0,   133,     0,   120,
     136,   384,   385,    97,     0,   105,     0,   351,   354,     0,
     337,     0,   342,   266,   362,   281,   368,     0,   366,   303,
     210,   211,   132,     0,   104,   397,    95,     0,   340,   345,
     346,   344,   341,   343,   370,   140,   141,     0,     0,   138,
     142,   106,   338,     0,   137,   139,   143
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -497,  -497,   763,   441,  -497,  -497,   652,  -497,   750,  -497,
    -497,   743,  -497,  -497,  -497,   690,  -497,  -497,  -497,  -497,
    -497,   712,  -497,   679,  -497,  -497,  -497,   718,   319,  -497,
     -94,  -497,   666,   574,  -345,   317,  -497,   585,   183,   255,
     372,  -497,  -497,  -385,   453,  -348,  -497,   397,   555,  -497,
    -497,  -497,  -497,   140,  -496,  -181,   -62,  -497,  -497,   -76,
    -191,  -497,    29,   396,  -497,   622,  -350,   409,  -317,   569,
     576,  -497,  -179,  -171,  -497,  -180,  -209,  -497,  -436,  -497,
    -497,   -85,  -497,  -497,    53,   440,  -344,  -497,  -251,   667,
     -86,    36,  -497,  -497,  -497,  -311,  -497,   361,   369,  -328,
    -188,  -497,  -359,  -497,   333,   342,  -150,  -497,  -497,   450,
    -497,  -497,  -497,  -497,   370,  -497,  -497,  -497,  -497,  -497,
    -497,  -497,   187,   188,  -497,  -497,  -497,  -497,  -497,  -497,
    -497,  -497,  -497,  -497,   373,   215,   220,   -53,  -497,  -497,
     435,  -497,   418,  -497,   320,  -497,  -497,   427,  -140,  -497,
    -102,  -139,  -160,   -91,  -497,  -497,  -497,   -39,   497,   -12,
    -468,  -435
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    85,    86,    56,    57,    63,    64,
     183,    65,    66,    67,    46,    47,    50,    51,   218,    87,
     315,    88,   153,   154,   353,   354,   468,   291,   292,   600,
     293,   273,   634,   274,   120,   507,   252,   253,   388,   389,
     512,   513,   653,   668,   669,   275,   107,   108,   316,   355,
     276,   412,   413,   156,   157,   158,   262,   263,   264,   391,
     392,    89,   239,   317,   379,   241,   242,   243,   489,   490,
     159,   318,   161,   162,   163,   451,   454,   642,   209,   201,
     210,   211,   319,   320,   321,   322,   323,   324,   325,   326,
     367,   368,   369,   370,   371,   372,   373,   374,   328,   329,
     330,   331,   332,   560,   333,   244,   334,   335,   545,   547,
     548,   549,   609,   610,   662,   663,   336,   337,   606,   338,
     458,   339,   340,   341,   563,   564,   617,   426,   427,   267,
     268,   286,   287,   406,   407,   280,   281,   282,   245,   246,
     109,   176,   110,   111,   112,   169,   179,     7,   461,   247,
     248,   249
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   122,   123,   444,    52,   357,    20,   478,   295,   654,
     240,   152,   327,   295,   164,   152,    68,    91,   294,   152,
     160,    52,   164,   294,   160,    68,   526,   482,   160,   155,
     114,    53,   569,   173,   356,   219,   220,   155,   493,   656,
     121,    15,    15,    69,    92,    16,    91,   508,    53,   345,
     515,   516,    69,   283,   358,   378,    15,   424,   115,    68,
     665,   202,   202,   240,   445,   665,   165,   446,    15,     9,
     152,    16,   506,    92,   165,   260,   261,   666,   611,   160,
     260,   261,   666,    15,    97,   221,    69,   414,   215,   277,
     438,   665,    15,   424,   200,   102,   425,   277,   393,   385,
     212,   213,   277,   540,    12,   428,   260,   261,   666,    90,
     525,   612,   289,   152,   381,   382,   164,    15,   574,   177,
     152,   198,   160,   359,   206,   350,   327,   556,   207,   160,
     178,   155,   425,   655,    15,     1,     2,    21,    90,    15,
     200,   424,     1,     2,   346,   587,   257,   265,    24,   585,
      48,   199,   119,   200,    98,   166,    17,   592,     1,     2,
     375,   616,   528,   423,   608,    33,   103,   104,   165,   348,
     637,   611,   675,   611,   357,   269,   277,   675,   106,   278,
     425,   284,    22,   288,   674,   476,   667,   296,   390,   395,
      34,   667,   296,   240,   277,    37,   349,   266,   103,   104,
     522,   492,   360,   356,   612,   456,   612,   214,   530,   240,
     106,   533,   103,   104,   167,   635,   105,   667,   676,   436,
     471,   383,   457,   358,   106,   272,   103,   104,     3,   501,
     535,   168,   295,   482,   103,   104,   625,   626,   106,   659,
     434,    39,   294,   327,   437,   538,   106,   272,   103,   104,
      35,    49,   198,   240,  -322,   494,   543,   200,   405,   408,
     106,   357,   495,   327,   240,   649,   327,   327,   222,   523,
     671,  -322,   207,    15,   443,   398,   283,   531,   652,   399,
     534,    25,   204,   466,   200,   357,    15,   103,   104,   152,
     356,    26,   359,   572,     1,     2,   660,   439,   160,   106,
     661,   240,   290,   645,    15,   580,    36,   227,   228,   277,
     358,    38,   598,   240,   356,    27,   536,    28,   152,   277,
     504,   277,   473,    15,   497,   573,    29,   160,   -26,    15,
     462,    43,   462,   579,   358,   498,   670,   500,   502,   503,
     494,    42,   200,   509,   510,    15,    15,   495,   485,   474,
     670,   670,   290,     1,     2,   544,   670,   550,   290,   566,
      41,   254,   567,   551,   486,   487,    54,   491,     1,   255,
     256,   360,   357,   357,   403,   539,   152,   152,   404,   359,
     221,   272,   103,   104,   410,   160,   160,   -91,   411,    55,
     257,   265,   269,    62,   106,   571,    58,   524,    61,   278,
     152,   356,   356,   359,   284,   524,    94,   288,   524,   160,
     350,   296,   279,   350,   295,    59,    60,   486,   487,   350,
     496,   358,   358,    95,   294,   499,   327,   124,   638,   505,
      99,   272,   103,   104,   171,   172,   240,   272,   103,   104,
     100,   103,   104,   588,   106,   113,    10,   118,   418,    10,
     106,   591,   419,   106,   593,   594,   491,   117,   360,   170,
     223,   224,   225,    15,   181,   226,   227,   228,   229,   230,
     231,   232,   233,   469,   184,    15,   258,   470,   384,   385,
     174,   175,   360,     1,   259,   260,   261,   152,   152,  -415,
     359,   359,   187,  -415,   234,   185,   160,   160,   277,   188,
     488,   386,   189,   277,    15,    15,   254,   485,   408,   524,
     235,   258,   613,     1,   255,   256,   250,   251,     1,   259,
     260,   261,   586,   260,   261,   191,   643,    15,   236,   226,
     227,   228,   190,   519,   524,   232,   233,   520,  -416,   629,
     387,   192,  -416,    15,   186,   226,   597,   441,   442,   193,
     618,   232,   233,   277,   237,   584,   619,   621,   627,   470,
     620,   620,   470,   640,   650,   449,   450,   641,   470,   360,
     360,   651,   194,   672,   196,   470,   238,   641,   103,   104,
     452,   453,   197,  -115,   260,   261,   195,  -115,   278,   208,
     106,   589,   590,   296,   491,   622,   623,   203,   203,   200,
     216,   217,   185,   186,   618,   271,   106,   270,   223,   224,
     225,    15,   124,   226,   227,   228,   229,   230,   231,   297,
     298,    15,   342,   344,   127,   362,   361,   524,   128,   524,
     415,   376,   129,    70,   130,   664,   131,   132,   377,   380,
     409,   416,   400,   278,   401,   133,   134,   135,   402,   136,
     417,   420,   421,   137,   422,   423,   431,   138,   235,   429,
     139,    72,    73,    74,   430,   433,   435,   440,   432,   140,
     455,   141,    75,   447,   448,   459,   351,    76,   143,    77,
     144,   463,   460,   467,   472,  -219,   479,    78,   475,   145,
     146,   147,   148,   477,   480,   483,   506,    79,   484,    80,
     149,   150,   237,   521,   511,   124,    81,   151,    82,    83,
      84,   541,   125,   126,   542,   546,   552,   127,   553,   557,
     558,   128,   576,   575,   352,   129,    70,   130,   581,   131,
     132,   562,   106,   582,   583,   595,   599,   607,   133,   134,
     135,   601,   136,   602,   603,   604,   137,   615,   614,   624,
     138,   630,   628,   139,    72,    73,    74,   647,   633,   631,
     632,   644,   140,   639,   141,    75,     8,   182,    23,   142,
      76,   143,    77,   144,    40,   101,    96,   116,    93,   180,
      78,   347,   145,   146,   147,   148,   568,   570,   636,   343,
      79,   605,    80,   149,   150,   537,   514,   124,   465,    81,
     151,    82,    83,    84,   171,   172,   394,   673,   527,   127,
     481,   517,   554,   128,   577,   205,   285,   129,    70,   130,
     396,   131,   132,   555,   578,   106,   657,   397,   561,   658,
     133,   134,   135,   565,   136,   648,   646,   532,   137,   518,
     596,   464,   138,   529,     0,   139,    72,    73,    74,     0,
       0,     0,     0,     0,   140,     0,   141,    75,     0,     0,
       0,   142,    76,   143,    77,   144,     0,     0,     0,     0,
       0,     0,    78,     0,   145,   146,   147,   148,     0,     0,
       0,     0,    79,     0,    80,   149,   150,     0,     0,     0,
       0,    81,   151,    82,    83,    84,   223,   224,   225,    15,
     124,   226,   227,   228,   229,   230,   231,   297,   298,     0,
       0,     0,     0,     0,     0,   299,     0,   106,     0,     0,
     300,    70,   130,     0,   131,     0,     0,     0,     0,   301,
     302,     0,     0,   133,   134,   135,     0,   136,   303,     0,
       0,   304,     0,     0,     0,   138,   235,   305,   139,    72,
      73,    74,     0,     0,     0,     0,   306,     0,     0,   307,
      75,     0,   308,     0,   236,    76,   143,    77,   144,     0,
       0,   309,     0,     0,     0,    78,     0,   145,   146,     0,
       0,   310,   198,     0,     0,    79,     0,    80,   149,   150,
     237,     0,     0,     0,    81,   151,    82,    83,    84,   311,
       0,     0,     0,     0,     0,     0,     0,   312,     0,     0,
       0,     0,   313,     0,   314,   223,   224,   225,    15,   124,
     226,   227,   228,   229,   230,   231,   297,   298,     0,     0,
       0,     0,     0,     0,   363,     0,     0,     0,     0,   300,
      70,   130,     0,   131,     0,     0,     0,     0,     0,   364,
       0,     0,   133,   134,   135,     0,   136,     0,     0,     0,
     304,     0,     0,     0,   138,   235,   305,   139,    72,    73,
      74,     0,     0,     0,     0,   306,     0,     0,   307,    75,
       0,   308,     0,   236,    76,   143,    77,   144,     0,     0,
     309,     0,     0,     0,    78,     0,   145,   146,     0,     0,
     310,   198,     0,     0,    79,     0,    80,   149,   150,   237,
       0,     0,     0,    81,   151,    82,    83,    84,   311,     0,
       0,     0,     0,     0,     0,     0,   365,     0,     0,     0,
       0,   238,     0,   366,   223,   224,   225,    15,   124,   226,
     227,   228,   229,   230,   231,   297,   298,     0,     0,     0,
       0,     0,     0,   363,     0,     0,     0,     0,   300,    70,
     130,     0,   131,     0,     0,     0,     0,     0,   364,     0,
       0,   133,   134,   135,     0,   136,     0,     0,     0,   304,
       0,     0,     0,   138,   235,   305,   139,    72,    73,    74,
       0,     0,     0,     0,   306,     0,     0,   307,    75,     0,
     308,     0,   236,    76,   143,    77,   144,     0,     0,   309,
       0,     0,     0,    78,     0,   145,   146,     0,     0,   310,
     198,     0,     0,    79,     0,    80,   149,   150,   237,     0,
       0,     0,    81,   151,    82,    83,    84,   311,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
     238,     0,   366,   223,   224,   225,    15,   124,   226,   227,
     228,   229,   230,   231,   297,   298,     0,     0,     0,     0,
       0,     0,   299,     0,     0,     0,     0,   300,    70,   130,
       0,   131,     0,     0,     0,     0,     0,     0,     0,     0,
     133,   134,   135,     0,   136,     0,     0,     0,   304,     0,
       0,     0,   138,   235,   305,   139,    72,    73,    74,     0,
       0,     0,     0,   306,     0,     0,   307,    75,     0,   308,
       0,   236,    76,   143,    77,   144,     0,     0,   309,     0,
       0,     0,    78,     0,   145,   146,     0,     0,   310,   198,
       0,     0,    79,     0,    80,   149,   150,   237,     0,     0,
       0,    81,   151,    82,    83,    84,   311,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,   238,
       0,   314,   223,   224,   225,    15,   124,   226,   227,   228,
     229,   230,   231,   297,   298,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,   300,    70,   130,     0,
     131,     0,     0,     0,     0,     0,   364,     0,     0,   133,
     134,   135,     0,   136,     0,     0,     0,   304,     0,     0,
       0,   138,   235,   305,   139,    72,    73,    74,     0,     0,
       0,     0,   306,     0,     0,   307,    75,     0,   308,     0,
     236,    76,   143,    77,   144,     0,     0,   309,     0,     0,
       0,    78,     0,   145,   146,     0,     0,   310,   198,     0,
       0,    79,     0,    80,   149,   150,   237,     0,     0,     0,
      81,   151,    82,    83,    84,   311,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   238,     0,
     366,   223,   224,   225,    15,   124,   226,   227,   228,   229,
     230,   231,   297,   298,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   300,    70,   130,     0,   131,
       0,     0,     0,     0,     0,     0,     0,     0,   133,   134,
     135,     0,   136,     0,     0,     0,   304,     0,     0,     0,
     138,   235,   305,   139,    72,    73,    74,     0,     0,     0,
       0,   306,     0,     0,   307,    75,     0,   308,     0,   236,
      76,   143,    77,   144,     0,     0,   309,     0,     0,     0,
      78,     0,   145,   146,     0,     0,   310,   198,     0,     0,
      79,     0,    80,   149,   150,   237,     0,     0,     0,    81,
     151,    82,    83,    84,   311,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   238,     0,   314,
     223,   224,   225,    15,     0,   226,   227,   228,   229,   230,
     231,   232,   233,     0,     0,     0,     0,     0,     0,     0,
      15,     0,     0,     0,     0,     0,     0,     0,     1,     2,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    70,     0,     0,     0,     0,     0,     0,     0,
     235,     0,     0,     0,     0,     0,     0,     0,     0,     0,
      71,     0,     0,     0,     0,   559,     0,     0,   236,     0,
      72,    73,    74,     0,     0,     0,     0,     0,     0,     0,
       0,    75,     0,     0,     0,     0,    76,     0,    77,     0,
       0,     0,     0,     0,   237,     0,    78,     0,     0,     0,
       0,     0,     0,     0,     0,     0,    79,     0,    80,     0,
       0,     0,     0,   124,     0,    81,   238,    82,    83,    84,
     171,   172,     0,     0,     0,   127,     0,     0,     0,   128,
       0,     0,     0,   129,    70,   130,     0,   131,   132,     0,
       0,     0,     0,     0,     0,     0,   133,   134,   135,     0,
     136,     0,     0,     0,   137,     0,     0,     0,   138,     0,
       0,   139,    72,    73,    74,     0,     0,     0,     0,     0,
     140,     0,   141,    75,     0,     0,     0,   142,    76,   143,
      77,   144,     0,     0,     0,     0,     0,     0,    78,     0,
     145,   146,   147,   148,     0,     0,     0,     0,    79,     0,
      80,   149,   150,     0,     0,     0,     0,    81,   151,    82,
      83,    84
};

static const yytype_int16 yycheck[] =
{
      12,   103,   104,   314,    43,   214,    18,   366,   199,     5,
     181,   105,   200,   204,   105,   109,    55,    56,   199,   113,
     105,    60,   113,   204,   109,    64,   411,   371,   113,   105,
      92,    43,   468,   109,   214,   174,   175,   113,   383,     5,
     102,    11,    11,    55,    56,    14,    85,   395,    60,     3,
     400,   401,    64,   193,   214,   234,    11,    43,    97,    98,
       6,   147,   148,   234,   315,     6,   105,   318,    11,     0,
     164,    14,   104,    85,   113,    21,    22,    23,   546,   164,
      21,    22,    23,    11,    59,   176,    98,   278,   164,   191,
       9,     6,    11,    43,   126,     3,    82,   199,    20,    21,
      17,    18,   204,   431,   124,   296,    21,    22,    23,    56,
       4,   546,   198,   207,    17,    18,   207,    11,   477,    54,
     214,    94,   207,   214,   125,   211,   314,   455,   129,   214,
      65,   207,    82,   129,    11,    19,    20,    44,    85,    11,
     126,    43,    19,    20,   206,   495,   185,   186,   126,   494,
      27,   124,    38,   126,   129,    29,   125,   505,    19,    20,
     222,   131,   413,   129,   119,    14,   120,   121,   207,   208,
     606,   639,   668,   641,   383,   187,   278,   673,   132,   191,
      82,   193,   125,   195,   125,   364,   132,   199,   250,   251,
      70,   132,   204,   364,   296,    66,   208,   125,   120,   121,
     409,   380,   214,   383,   639,   118,   641,   124,   417,   380,
     132,   420,   120,   121,    88,   600,   124,   132,   133,   305,
     359,   124,   135,   383,   132,   119,   120,   121,   112,   131,
     421,   105,   423,   577,   120,   121,   581,   582,   132,    25,
     302,     3,   423,   431,   306,   424,   132,   119,   120,   121,
      98,   128,    94,   424,   118,   124,   435,   126,   270,   271,
     132,   470,   131,   451,   435,   624,   454,   455,   125,   409,
     655,   135,   129,    11,   313,   125,   416,   417,   628,   129,
     420,    20,   124,   345,   126,   494,    11,   120,   121,   383,
     470,    30,   383,   472,    19,    20,    82,   309,   383,   132,
      86,   472,    40,   614,    11,   484,    98,    14,    15,   411,
     470,    98,   521,   484,   494,    54,     4,    56,   412,   421,
     104,   423,   361,    11,   386,   475,    65,   412,    52,    11,
     342,    55,   344,   483,   494,   388,   653,   390,   391,   392,
     124,    31,   126,   396,   397,    11,    11,   131,    13,   361,
     667,   668,    40,    19,    20,   441,   673,   125,    40,   461,
     127,    12,   464,   131,   376,   377,    52,   379,    19,    20,
      21,   383,   581,   582,   125,   428,   470,   471,   129,   470,
     471,   119,   120,   121,   125,   470,   471,   125,   129,    67,
     429,   430,   404,    59,   132,   471,   128,   409,   124,   411,
     494,   581,   582,   494,   416,   417,   125,   419,   420,   494,
     496,   423,   119,   499,   605,   128,   129,   429,   430,   505,
     384,   581,   582,   128,   605,   389,   614,    12,   607,   393,
     124,   119,   120,   121,    19,    20,   607,   119,   120,   121,
      20,   120,   121,   496,   132,   124,     5,   122,   125,     8,
     132,   504,   129,   132,   507,   508,   468,   125,   470,     3,
       8,     9,    10,    11,     3,    13,    14,    15,    16,    17,
      18,    19,    20,   125,   124,    11,    12,   129,    20,    21,
     120,   121,   494,    19,    20,    21,    22,   581,   582,   125,
     581,   582,   124,   129,    42,   131,   581,   582,   600,    48,
       7,    43,    95,   605,    11,    11,    12,    13,   520,   521,
      58,    12,   551,    19,    20,    21,    21,    22,    19,    20,
      21,    22,    20,    21,    22,   124,   612,    11,    76,    13,
      14,    15,    95,   125,   546,    19,    20,   129,   125,   592,
      82,    84,   129,    11,   131,    13,    14,    39,    40,   124,
     562,    19,    20,   655,   102,   125,   125,   125,   125,   129,
     129,   129,   129,   125,   125,   116,   117,   129,   129,   581,
     582,   125,    81,   125,    64,   129,   124,   129,   120,   121,
     114,   115,    95,   125,    21,    22,   124,   129,   600,   130,
     132,    21,    22,   605,   606,   566,   567,   147,   148,   126,
      14,   124,   131,   131,   616,   124,   132,    35,     8,     9,
      10,    11,    12,    13,    14,    15,    16,    17,    18,    19,
      20,    11,    81,    81,    24,   133,   130,   639,    28,   641,
     125,   131,    32,    33,    34,   647,    36,    37,   131,   130,
     134,   129,   131,   655,   131,    45,    46,    47,   131,    49,
     126,   126,    81,    53,   125,   129,   113,    57,    58,   131,
      60,    61,    62,    63,   131,    35,    35,     9,    95,    69,
     113,    71,    72,   127,   129,   124,    76,    77,    78,    79,
      80,   125,   124,     3,   130,   126,   125,    87,   113,    89,
      90,    91,    92,   129,   129,   113,   104,    97,     3,    99,
     100,   101,   102,   126,   111,    12,   106,   107,   108,   109,
     110,   124,    19,    20,    50,   124,   127,    24,   119,   135,
     118,    28,   119,   127,   124,    32,    33,    34,   124,    36,
      37,   136,   132,   124,     7,    96,    14,    35,    45,    46,
      47,   127,    49,   127,   127,   127,    53,   135,   129,   129,
      57,   124,   131,    60,    61,    62,    63,   131,   130,   127,
     127,   125,    69,   129,    71,    72,     3,   115,    18,    76,
      77,    78,    79,    80,    31,    85,    64,    98,    60,   113,
      87,   207,    89,    90,    91,    92,   467,   470,   605,   204,
      97,   536,    99,   100,   101,   423,   399,    12,   345,   106,
     107,   108,   109,   110,    19,    20,   251,   667,   412,    24,
     370,   402,   451,    28,   481,   148,   194,    32,    33,    34,
     251,    36,    37,   454,   482,   132,   639,   251,   458,   641,
      45,    46,    47,   460,    49,   620,   616,   419,    53,   404,
     520,   344,    57,   416,    -1,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    -1,    69,    -1,    71,    72,    -1,    -1,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    -1,    -1,
      -1,    -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,
      -1,    -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,
      -1,   106,   107,   108,   109,   110,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    -1,
      -1,    -1,    -1,    -1,    -1,    27,    -1,   132,    -1,    -1,
      32,    33,    34,    -1,    36,    -1,    -1,    -1,    -1,    41,
      42,    -1,    -1,    45,    46,    47,    -1,    49,    50,    -1,
      -1,    53,    -1,    -1,    -1,    57,    58,    59,    60,    61,
      62,    63,    -1,    -1,    -1,    -1,    68,    -1,    -1,    71,
      72,    -1,    74,    -1,    76,    77,    78,    79,    80,    -1,
      -1,    83,    -1,    -1,    -1,    87,    -1,    89,    90,    -1,
      -1,    93,    94,    -1,    -1,    97,    -1,    99,   100,   101,
     102,    -1,    -1,    -1,   106,   107,   108,   109,   110,   111,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   119,    -1,    -1,
      -1,    -1,   124,    -1,   126,     8,     9,    10,    11,    12,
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
      -1,   124,    -1,   126,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    -1,    -1,    -1,
      -1,    -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,
      34,    -1,    36,    -1,    -1,    -1,    -1,    -1,    42,    -1,
      -1,    45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,
      -1,    -1,    -1,    57,    58,    59,    60,    61,    62,    63,
      -1,    -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,
      74,    -1,    76,    77,    78,    79,    80,    -1,    -1,    83,
      -1,    -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,
      94,    -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,
      -1,    -1,   106,   107,   108,   109,   110,   111,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     124,    -1,   126,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,
      -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      45,    46,    47,    -1,    49,    -1,    -1,    -1,    53,    -1,
      -1,    -1,    57,    58,    59,    60,    61,    62,    63,    -1,
      -1,    -1,    -1,    68,    -1,    -1,    71,    72,    -1,    74,
      -1,    76,    77,    78,    79,    80,    -1,    -1,    83,    -1,
      -1,    -1,    87,    -1,    89,    90,    -1,    -1,    93,    94,
      -1,    -1,    97,    -1,    99,   100,   101,   102,    -1,    -1,
      -1,   106,   107,   108,   109,   110,   111,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,
      -1,   126,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,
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
      -1,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,
      57,    58,    59,    60,    61,    62,    63,    -1,    -1,    -1,
      -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,
      87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,
      97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   124,    -1,   126,
       8,     9,    10,    11,    -1,    13,    14,    15,    16,    17,
      18,    19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      11,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    19,    20,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    33,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      58,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      51,    -1,    -1,    -1,    -1,    73,    -1,    -1,    76,    -1,
      61,    62,    63,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    72,    -1,    -1,    -1,    -1,    77,    -1,    79,    -1,
      -1,    -1,    -1,    -1,   102,    -1,    87,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    97,    -1,    99,    -1,
      -1,    -1,    -1,    12,    -1,   106,   124,   108,   109,   110,
      19,    20,    -1,    -1,    -1,    24,    -1,    -1,    -1,    28,
      -1,    -1,    -1,    32,    33,    34,    -1,    36,    37,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    -1,
      -1,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    -1,
      69,    -1,    71,    72,    -1,    -1,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    -1,    -1,    -1,    -1,    87,    -1,
      89,    90,    91,    92,    -1,    -1,    -1,    -1,    97,    -1,
      99,   100,   101,    -1,    -1,    -1,    -1,   106,   107,   108,
     109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   138,   139,   140,   294,   139,     0,
     140,   141,   124,   142,   143,    11,    14,   125,   144,   145,
     296,    44,   125,   145,   126,    20,    30,    54,    56,    65,
     146,   147,   148,    14,    70,    98,    98,    66,    98,     3,
     148,   127,    31,    55,   149,   150,   161,   162,    27,   128,
     163,   164,   294,   296,    52,    67,   153,   154,   128,   128,
     129,   124,    59,   155,   156,   158,   159,   160,   294,   296,
      33,    51,    61,    62,    63,    72,    77,    79,    87,    97,
      99,   106,   108,   109,   110,   151,   152,   166,   168,   208,
     221,   294,   296,   164,   125,   128,   158,    59,   129,   124,
      20,   152,     3,   120,   121,   124,   132,   193,   194,   287,
     289,   290,   291,   124,   193,   294,   160,   125,   122,    38,
     181,   193,   287,   287,    12,    19,    20,    24,    28,    32,
      34,    36,    37,    45,    46,    47,    49,    53,    57,    60,
      69,    71,    76,    78,    80,    89,    90,    91,    92,   100,
     101,   107,   167,   169,   170,   196,   200,   201,   202,   217,
     218,   219,   220,   221,   290,   294,    29,    88,   105,   292,
       3,    19,    20,   196,   120,   121,   288,    54,    65,   293,
     169,     3,   143,   157,   124,   131,   131,   124,    48,    95,
      95,   124,    84,   124,    81,   124,    64,    95,    94,   124,
     126,   226,   227,   246,   124,   226,   125,   129,   130,   225,
     227,   228,    17,    18,   124,   196,    14,   124,   165,   288,
     288,   290,   125,     8,     9,    10,    13,    14,    15,    16,
      17,    18,    19,    20,    42,    58,    76,   102,   124,   209,
     210,   212,   213,   214,   252,   285,   286,   296,   297,   298,
      21,    22,   183,   184,    12,    20,    21,   294,    12,    20,
      21,    22,   203,   204,   205,   294,   125,   276,   277,   296,
      35,   124,   119,   178,   180,   192,   197,   287,   296,   119,
     282,   283,   284,   285,   296,   202,   278,   279,   296,   227,
      40,   174,   175,   177,   192,   197,   296,    19,    20,    27,
      32,    41,    42,    50,    53,    59,    68,    71,    74,    83,
      93,   111,   119,   124,   126,   167,   195,   210,   218,   229,
     230,   231,   232,   233,   234,   235,   236,   237,   245,   246,
     247,   248,   249,   251,   253,   254,   263,   264,   266,   268,
     269,   270,    81,   174,    81,     3,   193,   170,   294,   296,
     227,    76,   124,   171,   172,   196,   212,   213,   289,   290,
     296,   130,   133,    27,    42,   119,   126,   237,   238,   239,
     240,   241,   242,   243,   244,   193,   131,   131,   209,   211,
     130,    17,    18,   124,    20,    21,    43,    82,   185,   186,
     193,   206,   207,    20,   185,   193,   206,   207,   125,   129,
     131,   131,   131,   125,   129,   296,   280,   281,   296,   134,
     125,   129,   198,   199,   197,   125,   129,   126,   125,   129,
     126,    81,   125,   129,    43,    82,   274,   275,   197,   131,
     131,   113,    95,    35,   193,    35,   227,   193,     9,   296,
       9,    39,    40,   294,   232,   225,   225,   127,   129,   116,
     117,   222,   114,   115,   223,   113,   118,   135,   267,   124,
     124,   295,   296,   125,   295,   181,   193,     3,   173,   125,
     129,   288,   130,   294,   296,   113,   209,   129,   239,   125,
     129,   222,   223,   113,     3,    13,   296,   296,     7,   215,
     216,   296,   209,   171,   124,   131,   228,   193,   274,   228,
     274,   131,   274,   274,   104,   228,   104,   182,   182,   274,
     274,   111,   187,   188,   184,   203,   203,   204,   277,   125,
     129,   126,   213,   285,   296,     4,   180,   200,   225,   284,
     213,   285,   279,   213,   285,   197,     4,   177,   209,   274,
     236,   124,    50,   209,   227,   255,   124,   256,   257,   258,
     125,   131,   127,   119,   234,   235,   236,   135,   118,    73,
     250,   251,   136,   271,   272,   271,   287,   287,   165,   215,
     172,   196,   209,   243,   239,   127,   119,   241,   242,   243,
     209,   124,   124,     7,   125,   171,    20,   203,   274,    21,
      22,   274,   182,   274,   274,    96,   281,    14,   213,    14,
     176,   127,   127,   127,   127,   176,   265,    35,   119,   259,
     260,   297,   298,   294,   129,   135,   131,   273,   296,   125,
     129,   125,   199,   199,   129,   171,   171,   125,   131,   274,
     124,   127,   127,   130,   179,   180,   175,   215,   209,   129,
     125,   129,   224,   227,   125,   232,   273,   131,   272,   239,
     125,   125,   203,   189,     5,   129,     5,   259,   260,    25,
      82,    86,   261,   262,   296,     6,    23,   132,   190,   191,
     205,   180,   125,   190,   125,   191,   133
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
     191,   191,   191,   191,   192,   192,   192,   193,   194,   195,
     196,   197,   198,   199,   200,   200,   201,   201,   201,   201,
     201,   201,   201,   201,   201,   202,   202,   202,   202,   202,
     202,   202,   202,   202,   202,   202,   203,   203,   204,   205,
     205,   206,   206,   206,   207,   207,   208,   208,   209,   209,
     210,   210,   210,   211,   210,   212,   212,   212,   212,   212,
     212,   212,   213,   213,   213,   213,   213,   213,   213,   213,
     213,   213,   214,   214,   214,   215,   215,   216,   216,   217,
     217,   218,   218,   218,   218,   218,   218,   218,   218,   218,
     218,   218,   218,   218,   218,   218,   218,   218,   219,   219,
     219,   220,   220,   220,   220,   220,   220,   221,   221,   221,
     221,   221,   221,   221,   221,   221,   221,   221,   221,   221,
     221,   222,   222,   223,   223,   224,   224,   225,   225,   226,
     226,   226,   227,   228,   228,   229,   229,   230,   231,   231,
     231,   231,   232,   232,   233,   233,   234,   234,   235,   235,
     236,   236,   237,   237,   237,   237,   237,   237,   237,   237,
     238,   238,   238,   238,   238,   239,   239,   240,   240,   241,
     241,   242,   242,   243,   243,   244,   244,   245,   246,   247,
     247,   248,   249,   249,   250,   250,   251,   252,   252,   253,
     253,   253,   254,   254,   255,   256,   256,   257,   258,   259,
     259,   260,   261,   261,   262,   262,   262,   263,   263,   263,
     265,   264,   266,   266,   266,   267,   267,   267,   267,   268,
     268,   269,   269,   270,   270,   271,   271,   272,   272,   273,
     273,   274,   274,   275,   275,   276,   276,   277,   278,   278,
     279,   279,   280,   280,   281,   281,   282,   283,   283,   284,
     284,   284,   284,   284,   285,   285,   286,   287,   287,   287,
     287,   287,   288,   288,   288,   289,   290,   291,   292,   292,
     292,   292,   293,   293,   293,   294,   294,   295,   295,   296,
     297,   298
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
       5,     5,     1,     3,     3,     3,     1,     3,     1,     1,
       1,     1,     3,     3,     1,     3,     4,     7,     1,     2,
       1,     1,     3,     0,     3,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     3,     4,     2,     2,     3,     3,
       6,     6,     1,     1,     1,     1,     2,     1,     1,     1,
       1,     1,     1,     2,     2,     1,     1,     2,     2,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       2,     1,     4,     4,     5,     4,     3,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     0,     1,     0,     1,     0,
       1,     1,     3,     1,     2,     1,     1,     1,     1,     1,
       3,     5,     1,     3,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     1,     1,     1,     1,     1,     1,     2,
       1,     1,     3,     5,     3,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     2,     2,     2,     2,
       2,     3,     1,     1,     1,     1,     1,     1,     1,     2,
       1,     2,     3,     3,     1,     1,     1,     3,     5,     1,
       3,     3,     0,     1,     1,     1,     1,     1,     1,     1,
       0,     5,     2,     3,     5,     1,     2,     2,     3,     1,
       1,     3,     5,     4,     4,     1,     3,     2,     3,     1,
       3,     0,     1,     1,     2,     1,     3,     1,     1,     3,
       4,     4,     1,     3,     4,     4,     1,     1,     3,     1,
       4,     4,     1,     1,     1,     1,     1,     0,     2,     1,
       2,     2,     0,     2,     2,     3,     2,     4,     0,     1,
       1,     1,     0,     1,     1,     1,     1,     0,     1,     1,
       1,     1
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
#line 339 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2061 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 342 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2067 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 340 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2073 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 340 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2079 "asn1p_y.c"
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
#line 501 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2351 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 504 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2359 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 510 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2369 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 515 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2378 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 532 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2384 "asn1p_y.c"
    break;

  case 7: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN optModuleBody TOK_END  */
#line 537 "asn1p_y.y"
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
#line 2407 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 562 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2413 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 563 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2419 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 567 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2427 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 570 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2435 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 576 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2446 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 582 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2457 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 591 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2466 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 595 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2475 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 599 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2484 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 609 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2490 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 610 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2498 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 619 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2506 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 622 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2514 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 631 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2522 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 634 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2530 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 637 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2538 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 640 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2546 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 644 "asn1p_y.y"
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
#line 2568 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 667 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2574 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 668 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2582 "asn1p_y.c"
    break;

  case 28: /* ModuleBody: optExports optImports AssignmentList  */
#line 677 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2597 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 690 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2605 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: AssignmentList Assignment  */
#line 693 "asn1p_y.y"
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
#line 2620 "asn1p_y.c"
    break;

  case 31: /* Assignment: DataTypeReference  */
#line 710 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2632 "asn1p_y.c"
    break;

  case 32: /* Assignment: ValueAssignment  */
#line 717 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2644 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueSetTypeAssignment  */
#line 731 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2656 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 738 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2667 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 744 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2680 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 756 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2690 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 769 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2696 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 773 "asn1p_y.y"
                                            {
		if(!saved_aid && 0)
			return asn1p_report("Unterminated IMPORTS FROM, "
					"expected semicolon ';'");
		saved_aid = 0;
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2708 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 783 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2716 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 789 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2722 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 793 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2732 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 798 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2741 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 805 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2747 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 806 "asn1p_y.y"
                           {
		if((yyvsp[0].a_oid) && (yyvsp[0].a_oid)->arcs_count == 0) {
			asn1p_oid_free((yyvsp[0].a_oid));
			(yyval.a_aid).oid = 0;
		} else {
			(yyval.a_aid).oid = (yyvsp[0].a_oid);
		}
	}
#line 2760 "asn1p_y.c"
    break;

  case 47: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier  */
#line 817 "asn1p_y.y"
                                                            {
		(yyval.a_xports) = (yyvsp[-3].a_xports);
		(yyval.a_xports)->fromModuleName = (yyvsp[-1].tv_str);
		(yyval.a_xports)->identifier = (yyvsp[0].a_aid);
		/* This stupid thing is used for look-back hack. */
		saved_aid = (yyval.a_xports)->identifier.oid ? 0 : &((yyval.a_xports)->identifier);
		checkmem((yyval.a_xports));
	}
#line 2773 "asn1p_y.c"
    break;

  case 48: /* ImportsList: ImportsElement  */
#line 828 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2783 "asn1p_y.c"
    break;

  case 49: /* ImportsList: ImportsList ',' ImportsElement  */
#line 833 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2792 "asn1p_y.c"
    break;

  case 50: /* ImportsElement: TypeRefName  */
#line 840 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2803 "asn1p_y.c"
    break;

  case 51: /* ImportsElement: TypeRefName '{' '}'  */
#line 846 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2814 "asn1p_y.c"
    break;

  case 52: /* ImportsElement: Identifier  */
#line 852 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2825 "asn1p_y.c"
    break;

  case 53: /* optExports: %empty  */
#line 862 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2831 "asn1p_y.c"
    break;

  case 54: /* optExports: ExportsDefinition  */
#line 863 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2845 "asn1p_y.c"
    break;

  case 55: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 875 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2853 "asn1p_y.c"
    break;

  case 56: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 878 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2861 "asn1p_y.c"
    break;

  case 57: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 881 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2871 "asn1p_y.c"
    break;

  case 58: /* ExportsBody: ExportsElement  */
#line 889 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2881 "asn1p_y.c"
    break;

  case 59: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 894 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2890 "asn1p_y.c"
    break;

  case 60: /* ExportsElement: TypeRefName  */
#line 901 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2901 "asn1p_y.c"
    break;

  case 61: /* ExportsElement: TypeRefName '{' '}'  */
#line 907 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2912 "asn1p_y.c"
    break;

  case 62: /* ExportsElement: Identifier  */
#line 913 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 2923 "asn1p_y.c"
    break;

  case 63: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 922 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 2929 "asn1p_y.c"
    break;

  case 64: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 925 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 2942 "asn1p_y.c"
    break;

  case 65: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 933 "asn1p_y.y"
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
#line 2964 "asn1p_y.c"
    break;

  case 66: /* DefinedType: ComplexTypeReference  */
#line 963 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2976 "asn1p_y.c"
    break;

  case 67: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 973 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 2989 "asn1p_y.c"
    break;

  case 68: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 981 "asn1p_y.y"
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
#line 3020 "asn1p_y.c"
    break;

  case 69: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1007 "asn1p_y.y"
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
#line 3046 "asn1p_y.c"
    break;

  case 70: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1040 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3058 "asn1p_y.c"
    break;

  case 71: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1047 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3070 "asn1p_y.c"
    break;

  case 72: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1064 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3081 "asn1p_y.c"
    break;

  case 73: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1071 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3092 "asn1p_y.c"
    break;

  case 74: /* ParameterArgumentList: ParameterArgumentName  */
#line 1080 "asn1p_y.y"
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
#line 3108 "asn1p_y.c"
    break;

  case 75: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1091 "asn1p_y.y"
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
#line 3123 "asn1p_y.c"
    break;

  case 76: /* ParameterArgumentName: TypeRefName  */
#line 1104 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3133 "asn1p_y.c"
    break;

  case 77: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1109 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3143 "asn1p_y.c"
    break;

  case 78: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1114 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3153 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1119 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3164 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1125 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3175 "asn1p_y.c"
    break;

  case 81: /* ActualParameterList: ActualParameter  */
#line 1134 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3185 "asn1p_y.c"
    break;

  case 82: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1139 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3194 "asn1p_y.c"
    break;

  case 84: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1147 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3205 "asn1p_y.c"
    break;

  case 85: /* ActualParameter: TagBeforeTag  */
#line 1153 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3213 "asn1p_y.c"
    break;

  case 86: /* ActualParameter: SimpleValue  */
#line 1156 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3226 "asn1p_y.c"
    break;

  case 87: /* ActualParameter: DefinedValue  */
#line 1164 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3239 "asn1p_y.c"
    break;

  case 88: /* ActualParameter: Identifier ':' Value  */
#line 1172 "asn1p_y.y"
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
#line 3258 "asn1p_y.c"
    break;

  case 89: /* $@2: %empty  */
#line 1186 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3264 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: '{' $@2 Opaque  */
#line 1186 "asn1p_y.y"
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
#line 3281 "asn1p_y.c"
    break;

  case 91: /* optComponentTypeLists: %empty  */
#line 1215 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3287 "asn1p_y.c"
    break;

  case 92: /* optComponentTypeLists: ComponentTypeLists  */
#line 1216 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3293 "asn1p_y.c"
    break;

  case 93: /* ComponentTypeLists: ComponentType  */
#line 1219 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3303 "asn1p_y.c"
    break;

  case 94: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1224 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3315 "asn1p_y.c"
    break;

  case 95: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1231 "asn1p_y.y"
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
#line 3330 "asn1p_y.c"
    break;

  case 96: /* optVersionNumber: %empty  */
#line 1245 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3336 "asn1p_y.c"
    break;

  case 97: /* optVersionNumber: "number" ':'  */
#line 1246 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3342 "asn1p_y.c"
    break;

  case 98: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1250 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3355 "asn1p_y.c"
    break;

  case 99: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1258 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3366 "asn1p_y.c"
    break;

  case 100: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1264 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3379 "asn1p_y.c"
    break;

  case 101: /* ComponentType: ExtensionAndException  */
#line 1272 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3387 "asn1p_y.c"
    break;

  case 102: /* AlternativeTypeLists: AlternativeType  */
#line 1278 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3397 "asn1p_y.c"
    break;

  case 103: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1283 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3409 "asn1p_y.c"
    break;

  case 104: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1294 "asn1p_y.y"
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
#line 3431 "asn1p_y.c"
    break;

  case 105: /* AlternativeGroupTypes: AlternativeType  */
#line 1314 "asn1p_y.y"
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
#line 3447 "asn1p_y.c"
    break;

  case 106: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1325 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3461 "asn1p_y.c"
    break;

  case 107: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1337 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3472 "asn1p_y.c"
    break;

  case 108: /* AlternativeType: ExtensionAndException  */
#line 1343 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3480 "asn1p_y.c"
    break;

  case 109: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1346 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3489 "asn1p_y.c"
    break;

  case 110: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1353 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3501 "asn1p_y.c"
    break;

  case 111: /* optUNIQUE: %empty  */
#line 1363 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3507 "asn1p_y.c"
    break;

  case 112: /* optUNIQUE: TOK_UNIQUE  */
#line 1364 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3513 "asn1p_y.c"
    break;

  case 113: /* FieldSpec: ClassField  */
#line 1368 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3525 "asn1p_y.c"
    break;

  case 114: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1375 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3534 "asn1p_y.c"
    break;

  case 115: /* ClassField: TOK_typefieldreference  */
#line 1385 "asn1p_y.y"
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
#line 3549 "asn1p_y.c"
    break;

  case 116: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1395 "asn1p_y.y"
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
#line 3564 "asn1p_y.c"
    break;

  case 117: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1406 "asn1p_y.y"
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
#line 3580 "asn1p_y.c"
    break;

  case 118: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1419 "asn1p_y.y"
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
#line 3595 "asn1p_y.c"
    break;

  case 119: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1435 "asn1p_y.y"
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
#line 3621 "asn1p_y.c"
    break;

  case 120: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1461 "asn1p_y.y"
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
#line 3648 "asn1p_y.c"
    break;

  case 121: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1490 "asn1p_y.y"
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
#line 3664 "asn1p_y.c"
    break;

  case 122: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1503 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3678 "asn1p_y.c"
    break;

  case 123: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1514 "asn1p_y.y"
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
#line 3693 "asn1p_y.c"
    break;

  case 124: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1526 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3707 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1537 "asn1p_y.y"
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
#line 3722 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1549 "asn1p_y.y"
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
#line 3748 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1572 "asn1p_y.y"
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
#line 3763 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1584 "asn1p_y.y"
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
#line 3778 "asn1p_y.c"
    break;

  case 130: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1598 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3787 "asn1p_y.c"
    break;

  case 131: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1605 "asn1p_y.y"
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
#line 3812 "asn1p_y.c"
    break;

  case 132: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1625 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3825 "asn1p_y.c"
    break;

  case 133: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1633 "asn1p_y.y"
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
#line 3844 "asn1p_y.c"
    break;

  case 134: /* optWithSyntax: %empty  */
#line 1650 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 3850 "asn1p_y.c"
    break;

  case 135: /* optWithSyntax: WithSyntax  */
#line 1651 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 3858 "asn1p_y.c"
    break;

  case 136: /* $@3: %empty  */
#line 1658 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 3864 "asn1p_y.c"
    break;

  case 137: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1660 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 3872 "asn1p_y.c"
    break;

  case 138: /* WithSyntaxList: WithSyntaxToken  */
#line 1666 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3881 "asn1p_y.c"
    break;

  case 139: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1670 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 3890 "asn1p_y.c"
    break;

  case 140: /* WithSyntaxToken: TOK_whitespace  */
#line 1677 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 3899 "asn1p_y.c"
    break;

  case 141: /* WithSyntaxToken: TOK_Literal  */
#line 1681 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 3913 "asn1p_y.c"
    break;

  case 142: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1690 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 3922 "asn1p_y.c"
    break;

  case 143: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1694 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 3930 "asn1p_y.c"
    break;

  case 144: /* ExtensionAndException: "..."  */
#line 1700 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3943 "asn1p_y.c"
    break;

  case 145: /* ExtensionAndException: "..." '!' DefinedValue  */
#line 1708 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3957 "asn1p_y.c"
    break;

  case 146: /* ExtensionAndException: "..." '!' SignedNumber  */
#line 1717 "asn1p_y.y"
                                         {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 3971 "asn1p_y.c"
    break;

  case 148: /* TaggedType: optTag UntaggedType  */
#line 1731 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 3982 "asn1p_y.c"
    break;

  case 149: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1740 "asn1p_y.y"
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
#line 4006 "asn1p_y.c"
    break;

  case 150: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1762 "asn1p_y.y"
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
#line 4030 "asn1p_y.c"
    break;

  case 151: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1784 "asn1p_y.y"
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
#line 4057 "asn1p_y.c"
    break;

  case 152: /* NSTD_IndirectMarker: %empty  */
#line 1809 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4066 "asn1p_y.c"
    break;

  case 153: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1816 "asn1p_y.y"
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
#line 4087 "asn1p_y.c"
    break;

  case 157: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1840 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4098 "asn1p_y.c"
    break;

  case 158: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1846 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4109 "asn1p_y.c"
    break;

  case 159: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1852 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4120 "asn1p_y.c"
    break;

  case 160: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1858 "asn1p_y.y"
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
#line 4139 "asn1p_y.c"
    break;

  case 161: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 1872 "asn1p_y.y"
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
#line 4158 "asn1p_y.c"
    break;

  case 162: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 1886 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4169 "asn1p_y.c"
    break;

  case 163: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 1892 "asn1p_y.y"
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
#line 4186 "asn1p_y.c"
    break;

  case 164: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 1904 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4198 "asn1p_y.c"
    break;

  case 165: /* ComplexTypeReference: TOK_typereference  */
#line 1919 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4211 "asn1p_y.c"
    break;

  case 166: /* ComplexTypeReference: TOK_capitalreference  */
#line 1927 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4224 "asn1p_y.c"
    break;

  case 167: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 1935 "asn1p_y.y"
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
#line 4240 "asn1p_y.c"
    break;

  case 168: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 1946 "asn1p_y.y"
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
#line 4256 "asn1p_y.c"
    break;

  case 169: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1957 "asn1p_y.y"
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
#line 4280 "asn1p_y.c"
    break;

  case 170: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1982 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4289 "asn1p_y.c"
    break;

  case 171: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1986 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4298 "asn1p_y.c"
    break;

  case 172: /* ComplexTypeReference: TOK_typefromobject  */
#line 1994 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4307 "asn1p_y.c"
    break;

  case 173: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 1998 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4316 "asn1p_y.c"
    break;

  case 174: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2002 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4325 "asn1p_y.c"
    break;

  case 175: /* ComplexTypeReference: TOK_typereference '.' TOK_typefieldreference  */
#line 2007 "asn1p_y.y"
                                                       {
		fprintf(stderr,
			"FATAL: %s:%d: %s.%s: the types of the objects of a set "
			"are not a type, a type field is taken from one object "
			"only (X.681 15.5)\n",
			ASN_FILENAME, yylineno, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		free((yyvsp[-2].tv_str));
		free((yyvsp[0].tv_str));
		YYABORT;
	}
#line 4340 "asn1p_y.c"
    break;

  case 176: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2020 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4353 "asn1p_y.c"
    break;

  case 177: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2028 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4365 "asn1p_y.c"
    break;

  case 179: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2041 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4374 "asn1p_y.c"
    break;

  case 180: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2046 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4383 "asn1p_y.c"
    break;

  case 181: /* FieldName: TOK_typefieldreference  */
#line 2055 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4393 "asn1p_y.c"
    break;

  case 182: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2060 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4403 "asn1p_y.c"
    break;

  case 183: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2065 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4413 "asn1p_y.c"
    break;

  case 184: /* DefinedObjectClass: TOK_capitalreference  */
#line 2073 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4423 "asn1p_y.c"
    break;

  case 185: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2079 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4434 "asn1p_y.c"
    break;

  case 186: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2094 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4447 "asn1p_y.c"
    break;

  case 187: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2103 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4461 "asn1p_y.c"
    break;

  case 189: /* Value: TOK_CONTAINING Value  */
#line 2116 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4472 "asn1p_y.c"
    break;

  case 192: /* NonContainingValue: Identifier ':' Value  */
#line 2127 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4485 "asn1p_y.c"
    break;

  case 193: /* $@4: %empty  */
#line 2135 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4491 "asn1p_y.c"
    break;

  case 194: /* NonContainingValue: '{' $@4 Opaque  */
#line 2135 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4502 "asn1p_y.c"
    break;

  case 195: /* SimpleValue: TOK_NULL  */
#line 2144 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4512 "asn1p_y.c"
    break;

  case 196: /* SimpleValue: TOK_FALSE  */
#line 2149 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4522 "asn1p_y.c"
    break;

  case 197: /* SimpleValue: TOK_TRUE  */
#line 2154 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4532 "asn1p_y.c"
    break;

  case 203: /* DefinedValue: TOK_valuefromobject  */
#line 2168 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4544 "asn1p_y.c"
    break;

  case 204: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2175 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4556 "asn1p_y.c"
    break;

  case 205: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2183 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4566 "asn1p_y.c"
    break;

  case 206: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2189 "asn1p_y.y"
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
#line 4589 "asn1p_y.c"
    break;

  case 207: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2207 "asn1p_y.y"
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
#line 4612 "asn1p_y.c"
    break;

  case 208: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2231 "asn1p_y.y"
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
#line 4631 "asn1p_y.c"
    break;

  case 209: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2245 "asn1p_y.y"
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
#line 4650 "asn1p_y.c"
    break;

  case 210: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2263 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4659 "asn1p_y.c"
    break;

  case 211: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2267 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4668 "asn1p_y.c"
    break;

  case 212: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2275 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4678 "asn1p_y.c"
    break;

  case 213: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2280 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 4688 "asn1p_y.c"
    break;

  case 214: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2285 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 4698 "asn1p_y.c"
    break;

  case 215: /* Opaque: OpaqueFirstToken  */
#line 2292 "asn1p_y.y"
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
#line 4714 "asn1p_y.c"
    break;

  case 216: /* Opaque: Opaque TOK_opaque  */
#line 2303 "asn1p_y.y"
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
#line 4731 "asn1p_y.c"
    break;

  case 218: /* OpaqueFirstToken: Identifier  */
#line 2318 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 4740 "asn1p_y.c"
    break;

  case 219: /* BasicTypeId: TOK_NULL  */
#line 2324 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 4746 "asn1p_y.c"
    break;

  case 221: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2330 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 4752 "asn1p_y.c"
    break;

  case 222: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2331 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 4758 "asn1p_y.c"
    break;

  case 223: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2332 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 4764 "asn1p_y.c"
    break;

  case 224: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2333 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 4770 "asn1p_y.c"
    break;

  case 225: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2334 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 4776 "asn1p_y.c"
    break;

  case 226: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2335 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 4782 "asn1p_y.c"
    break;

  case 227: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2336 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 4788 "asn1p_y.c"
    break;

  case 228: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2337 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 4794 "asn1p_y.c"
    break;

  case 229: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2338 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 4800 "asn1p_y.c"
    break;

  case 230: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2339 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 4806 "asn1p_y.c"
    break;

  case 231: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2340 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 4812 "asn1p_y.c"
    break;

  case 232: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2341 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 4818 "asn1p_y.c"
    break;

  case 233: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2342 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 4824 "asn1p_y.c"
    break;

  case 234: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2343 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 4830 "asn1p_y.c"
    break;

  case 235: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2344 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 4836 "asn1p_y.c"
    break;

  case 238: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2353 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 4842 "asn1p_y.c"
    break;

  case 239: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2354 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 4848 "asn1p_y.c"
    break;

  case 240: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2355 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 4854 "asn1p_y.c"
    break;

  case 241: /* BuiltinType: BasicTypeId  */
#line 2359 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4865 "asn1p_y.c"
    break;

  case 242: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2365 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4875 "asn1p_y.c"
    break;

  case 243: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2370 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4885 "asn1p_y.c"
    break;

  case 244: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2375 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4895 "asn1p_y.c"
    break;

  case 245: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2380 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4905 "asn1p_y.c"
    break;

  case 246: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2385 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 4916 "asn1p_y.c"
    break;

  case 247: /* BasicString: TOK_BMPString  */
#line 2394 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 4922 "asn1p_y.c"
    break;

  case 248: /* BasicString: TOK_GeneralString  */
#line 2395 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 4931 "asn1p_y.c"
    break;

  case 249: /* BasicString: TOK_GraphicString  */
#line 2399 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 4940 "asn1p_y.c"
    break;

  case 250: /* BasicString: TOK_IA5String  */
#line 2403 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 4946 "asn1p_y.c"
    break;

  case 251: /* BasicString: TOK_ISO646String  */
#line 2404 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 4952 "asn1p_y.c"
    break;

  case 252: /* BasicString: TOK_NumericString  */
#line 2405 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 4958 "asn1p_y.c"
    break;

  case 253: /* BasicString: TOK_PrintableString  */
#line 2406 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 4964 "asn1p_y.c"
    break;

  case 254: /* BasicString: TOK_T61String  */
#line 2407 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 4973 "asn1p_y.c"
    break;

  case 255: /* BasicString: TOK_TeletexString  */
#line 2411 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 4979 "asn1p_y.c"
    break;

  case 256: /* BasicString: TOK_UniversalString  */
#line 2412 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 4985 "asn1p_y.c"
    break;

  case 257: /* BasicString: TOK_UTF8String  */
#line 2413 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 4991 "asn1p_y.c"
    break;

  case 258: /* BasicString: TOK_VideotexString  */
#line 2414 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5000 "asn1p_y.c"
    break;

  case 259: /* BasicString: TOK_VisibleString  */
#line 2418 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5006 "asn1p_y.c"
    break;

  case 260: /* BasicString: TOK_ObjectDescriptor  */
#line 2419 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5012 "asn1p_y.c"
    break;

  case 265: /* optConstraint: %empty  */
#line 2431 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5018 "asn1p_y.c"
    break;

  case 267: /* optManyConstraints: %empty  */
#line 2436 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5024 "asn1p_y.c"
    break;

  case 269: /* optSizeOrConstraint: %empty  */
#line 2441 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5030 "asn1p_y.c"
    break;

  case 271: /* optSizeOrConstraint: SizeConstraint  */
#line 2443 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5038 "asn1p_y.c"
    break;

  case 272: /* Constraint: '(' ConstraintSpec ')'  */
#line 2449 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5046 "asn1p_y.c"
    break;

  case 274: /* ManyConstraints: ManyConstraints Constraint  */
#line 2456 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5058 "asn1p_y.c"
    break;

  case 278: /* ElementSetSpecs: "..."  */
#line 2470 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5067 "asn1p_y.c"
    break;

  case 280: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2475 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5078 "asn1p_y.c"
    break;

  case 281: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2481 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5091 "asn1p_y.c"
    break;

  case 283: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2493 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5099 "asn1p_y.c"
    break;

  case 285: /* Unions: Unions UnionMark Intersections  */
#line 2500 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5107 "asn1p_y.c"
    break;

  case 287: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2507 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5115 "asn1p_y.c"
    break;

  case 289: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2515 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5123 "asn1p_y.c"
    break;

  case 291: /* Elements: '(' ElementSetSpec ')'  */
#line 2522 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5136 "asn1p_y.c"
    break;

  case 292: /* SubtypeElements: SingleValue  */
#line 2533 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5147 "asn1p_y.c"
    break;

  case 293: /* SubtypeElements: ContainedSubtype  */
#line 2539 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5158 "asn1p_y.c"
    break;

  case 299: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2552 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5170 "asn1p_y.c"
    break;

  case 300: /* VSElementSetSpecs: "..."  */
#line 2562 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5179 "asn1p_y.c"
    break;

  case 302: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2567 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5190 "asn1p_y.c"
    break;

  case 303: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2573 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5203 "asn1p_y.c"
    break;

  case 304: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2582 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5214 "asn1p_y.c"
    break;

  case 306: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2592 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5222 "asn1p_y.c"
    break;

  case 308: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2599 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5230 "asn1p_y.c"
    break;

  case 310: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2606 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5238 "asn1p_y.c"
    break;

  case 312: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2613 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5246 "asn1p_y.c"
    break;

  case 314: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2620 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5259 "asn1p_y.c"
    break;

  case 316: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2632 "asn1p_y.y"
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
#line 5274 "asn1p_y.c"
    break;

  case 317: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2646 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5282 "asn1p_y.c"
    break;

  case 318: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2651 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5290 "asn1p_y.c"
    break;

  case 319: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2656 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5300 "asn1p_y.c"
    break;

  case 320: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2661 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5314 "asn1p_y.c"
    break;

  case 321: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2673 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5326 "asn1p_y.c"
    break;

  case 323: /* LowerEndValue: TOK_MIN  */
#line 2683 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5335 "asn1p_y.c"
    break;

  case 325: /* UpperEndValue: TOK_MAX  */
#line 2690 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5344 "asn1p_y.c"
    break;

  case 327: /* BitStringValue: TOK_bstring  */
#line 2698 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5354 "asn1p_y.c"
    break;

  case 328: /* BitStringValue: TOK_hstring  */
#line 2703 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5364 "asn1p_y.c"
    break;

  case 329: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2711 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5374 "asn1p_y.c"
    break;

  case 330: /* ContainedSubtype: DefinedUntaggedType  */
#line 2717 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5384 "asn1p_y.c"
    break;

  case 331: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2723 "asn1p_y.y"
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
#line 5399 "asn1p_y.c"
    break;

  case 332: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2740 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5407 "asn1p_y.c"
    break;

  case 333: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2743 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5417 "asn1p_y.c"
    break;

  case 337: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2751 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5423 "asn1p_y.c"
    break;

  case 338: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2753 "asn1p_y.y"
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
#line 5440 "asn1p_y.c"
    break;

  case 339: /* TypeConstraints: NamedConstraint  */
#line 2766 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5450 "asn1p_y.c"
    break;

  case 340: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2771 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5459 "asn1p_y.c"
    break;

  case 341: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2777 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5472 "asn1p_y.c"
    break;

  case 342: /* optPresenceConstraint: %empty  */
#line 2791 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5478 "asn1p_y.c"
    break;

  case 343: /* optPresenceConstraint: PresenceConstraint  */
#line 2792 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5484 "asn1p_y.c"
    break;

  case 344: /* PresenceConstraint: TOK_PRESENT  */
#line 2796 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5492 "asn1p_y.c"
    break;

  case 345: /* PresenceConstraint: TOK_ABSENT  */
#line 2799 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5500 "asn1p_y.c"
    break;

  case 346: /* PresenceConstraint: TOK_OPTIONAL  */
#line 2802 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5508 "asn1p_y.c"
    break;

  case 350: /* $@5: %empty  */
#line 2817 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5514 "asn1p_y.c"
    break;

  case 351: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 2817 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5527 "asn1p_y.c"
    break;

  case 352: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 2828 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5540 "asn1p_y.c"
    break;

  case 353: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 2836 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5551 "asn1p_y.c"
    break;

  case 354: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 2842 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5565 "asn1p_y.c"
    break;

  case 355: /* ConstraintRangeSpec: ".."  */
#line 2854 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5571 "asn1p_y.c"
    break;

  case 356: /* ConstraintRangeSpec: ".." '<'  */
#line 2855 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5577 "asn1p_y.c"
    break;

  case 357: /* ConstraintRangeSpec: '<' ".."  */
#line 2856 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5583 "asn1p_y.c"
    break;

  case 358: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 2857 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5589 "asn1p_y.c"
    break;

  case 359: /* TableConstraint: SimpleTableConstraint  */
#line 2860 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5597 "asn1p_y.c"
    break;

  case 360: /* TableConstraint: ComponentRelationConstraint  */
#line 2863 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5605 "asn1p_y.c"
    break;

  case 361: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 2872 "asn1p_y.y"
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
#line 5623 "asn1p_y.c"
    break;

  case 362: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 2886 "asn1p_y.y"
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
#line 5644 "asn1p_y.c"
    break;

  case 363: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 2905 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5652 "asn1p_y.c"
    break;

  case 364: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 2913 "asn1p_y.y"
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
#line 5679 "asn1p_y.c"
    break;

  case 365: /* AtNotationList: AtNotationElement  */
#line 2938 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 5690 "asn1p_y.c"
    break;

  case 366: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 2944 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5703 "asn1p_y.c"
    break;

  case 367: /* AtNotationElement: '@' ComponentIdList  */
#line 2958 "asn1p_y.y"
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
#line 5719 "asn1p_y.c"
    break;

  case 368: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 2969 "asn1p_y.y"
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
#line 5736 "asn1p_y.c"
    break;

  case 369: /* ComponentIdList: Identifier  */
#line 2985 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 5744 "asn1p_y.c"
    break;

  case 370: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 2988 "asn1p_y.y"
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
#line 5760 "asn1p_y.c"
    break;

  case 371: /* optMarker: %empty  */
#line 3008 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 5769 "asn1p_y.c"
    break;

  case 372: /* optMarker: Marker  */
#line 3012 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 5775 "asn1p_y.c"
    break;

  case 373: /* Marker: TOK_OPTIONAL  */
#line 3016 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 5784 "asn1p_y.c"
    break;

  case 374: /* Marker: TOK_DEFAULT Value  */
#line 3020 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 5793 "asn1p_y.c"
    break;

  case 375: /* IdentifierList: IdentifierElement  */
#line 3027 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5803 "asn1p_y.c"
    break;

  case 376: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3032 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 5812 "asn1p_y.c"
    break;

  case 377: /* IdentifierElement: Identifier  */
#line 3038 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 5824 "asn1p_y.c"
    break;

  case 378: /* NamedNumberList: NamedNumber  */
#line 3047 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5834 "asn1p_y.c"
    break;

  case 379: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3052 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5843 "asn1p_y.c"
    break;

  case 380: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3059 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5856 "asn1p_y.c"
    break;

  case 381: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3067 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5869 "asn1p_y.c"
    break;

  case 382: /* NamedBitList: NamedBit  */
#line 3077 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5879 "asn1p_y.c"
    break;

  case 383: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3082 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5888 "asn1p_y.c"
    break;

  case 384: /* NamedBit: Identifier '(' "number" ')'  */
#line 3089 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 5901 "asn1p_y.c"
    break;

  case 385: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3097 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5914 "asn1p_y.c"
    break;

  case 386: /* Enumerations: UniverationList  */
#line 3107 "asn1p_y.y"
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
#line 5932 "asn1p_y.c"
    break;

  case 387: /* UniverationList: UniverationElement  */
#line 3122 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5942 "asn1p_y.c"
    break;

  case 388: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3127 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 5951 "asn1p_y.c"
    break;

  case 389: /* UniverationElement: Identifier  */
#line 3134 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 5963 "asn1p_y.c"
    break;

  case 390: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3141 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5976 "asn1p_y.c"
    break;

  case 391: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3149 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 5989 "asn1p_y.c"
    break;

  case 392: /* UniverationElement: SignedNumber  */
#line 3157 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6001 "asn1p_y.c"
    break;

  case 393: /* UniverationElement: "..."  */
#line 3164 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6014 "asn1p_y.c"
    break;

  case 394: /* SignedNumber: "number"  */
#line 3175 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6023 "asn1p_y.c"
    break;

  case 395: /* SignedNumber: "negative number"  */
#line 3179 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6032 "asn1p_y.c"
    break;

  case 396: /* RealValue: TOK_realnumber  */
#line 3186 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6041 "asn1p_y.c"
    break;

  case 397: /* optTag: %empty  */
#line 3217 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6047 "asn1p_y.c"
    break;

  case 398: /* optTag: Tag optJerInstructions  */
#line 3218 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 6056 "asn1p_y.c"
    break;

  case 399: /* optTag: TagBeforeTag  */
#line 3222 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 6065 "asn1p_y.c"
    break;

  case 400: /* optTag: TOK_jer_base64 optTag  */
#line 3226 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6075 "asn1p_y.c"
    break;

  case 401: /* optTag: TOK_jer_instruction optTag  */
#line 3231 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6085 "asn1p_y.c"
    break;

  case 402: /* optJerInstructions: %empty  */
#line 3239 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6091 "asn1p_y.c"
    break;

  case 403: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3240 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6101 "asn1p_y.c"
    break;

  case 404: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3245 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6111 "asn1p_y.c"
    break;

  case 405: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3257 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 6125 "asn1p_y.c"
    break;

  case 406: /* Tag: TagTypeValue TagPlicit  */
#line 3269 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6134 "asn1p_y.c"
    break;

  case 407: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3276 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6143 "asn1p_y.c"
    break;

  case 408: /* TagClass: %empty  */
#line 3282 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6149 "asn1p_y.c"
    break;

  case 409: /* TagClass: TOK_UNIVERSAL  */
#line 3283 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6155 "asn1p_y.c"
    break;

  case 410: /* TagClass: TOK_APPLICATION  */
#line 3284 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6161 "asn1p_y.c"
    break;

  case 411: /* TagClass: TOK_PRIVATE  */
#line 3285 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6167 "asn1p_y.c"
    break;

  case 412: /* TagPlicit: %empty  */
#line 3289 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6173 "asn1p_y.c"
    break;

  case 413: /* TagPlicit: TOK_IMPLICIT  */
#line 3290 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6179 "asn1p_y.c"
    break;

  case 414: /* TagPlicit: TOK_EXPLICIT  */
#line 3291 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6185 "asn1p_y.c"
    break;

  case 415: /* TypeRefName: TOK_typereference  */
#line 3295 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6194 "asn1p_y.c"
    break;

  case 416: /* TypeRefName: TOK_capitalreference  */
#line 3299 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6203 "asn1p_y.c"
    break;

  case 417: /* optIdentifier: %empty  */
#line 3307 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6209 "asn1p_y.c"
    break;

  case 418: /* optIdentifier: Identifier  */
#line 3308 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6217 "asn1p_y.c"
    break;

  case 419: /* Identifier: "identifier"  */
#line 3314 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6226 "asn1p_y.c"
    break;

  case 420: /* IdentifierAsReference: Identifier  */
#line 3321 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6236 "asn1p_y.c"
    break;

  case 421: /* IdentifierAsValue: IdentifierAsReference  */
#line 3328 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6244 "asn1p_y.c"
    break;


#line 6248 "asn1p_y.c"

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

#line 3332 "asn1p_y.y"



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

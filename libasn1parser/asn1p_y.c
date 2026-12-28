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
  YYSYMBOL_SelectionType = 197,            /* SelectionType  */
  YYSYMBOL_TaggedType = 198,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 199,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 200,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 201,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 202,      /* NSTD_IndirectMarker  */
  YYSYMBOL_ElementSelection = 203,         /* ElementSelection  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 204, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 205,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 206,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ComplexTypeReference = 207,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 208, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 209, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 210,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 211,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 212,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 213,          /* ValueAssignment  */
  YYSYMBOL_Value = 214,                    /* Value  */
  YYSYMBOL_NonContainingValue = 215,       /* NonContainingValue  */
  YYSYMBOL_216_4 = 216,                    /* $@4  */
  YYSYMBOL_SimpleValue = 217,              /* SimpleValue  */
  YYSYMBOL_DefinedValue = 218,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 219, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 220,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 221,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 222,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 223,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 224, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 225,              /* BuiltinType  */
  YYSYMBOL_BasicString = 226,              /* BasicString  */
  YYSYMBOL_UnionMark = 227,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 228,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 229,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 230,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 231,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 232,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 233,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 234,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 235,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 236,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 237,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 238,                   /* Unions  */
  YYSYMBOL_Intersections = 239,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 240,     /* IntersectionElements  */
  YYSYMBOL_Elements = 241,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 242,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 243,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 244,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 245,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 246,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 247,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 248,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 249,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 250,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 251,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 252,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 253,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 254,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 255,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 256,              /* SingleValue  */
  YYSYMBOL_BitStringValue = 257,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 258,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 259,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 260,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 261,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 262,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 263,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 264,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 265,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 266,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 267,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 268,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 269,    /* UserDefinedConstraint  */
  YYSYMBOL_270_5 = 270,                    /* $@5  */
  YYSYMBOL_ContentsConstraint = 271,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 272,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 273,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 274,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 275, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 276,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 277,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 278,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 279,                /* optMarker  */
  YYSYMBOL_Marker = 280,                   /* Marker  */
  YYSYMBOL_IdentifierList = 281,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 282,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 283,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 284,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 285,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 286,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 287,             /* Enumerations  */
  YYSYMBOL_UniverationList = 288,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 289,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 290,             /* SignedNumber  */
  YYSYMBOL_RealValue = 291,                /* RealValue  */
  YYSYMBOL_optTag = 292,                   /* optTag  */
  YYSYMBOL_optJerInstructions = 293,       /* optJerInstructions  */
  YYSYMBOL_TagBeforeTag = 294,             /* TagBeforeTag  */
  YYSYMBOL_Tag = 295,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 296,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 297,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 298,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 299,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 300,            /* optIdentifier  */
  YYSYMBOL_Identifier = 301,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 302,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 303         /* IdentifierAsValue  */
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
#define YYLAST   1939

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  138
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  166
/* YYNRULES -- Number of rules.  */
#define YYNRULES  449
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  737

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
       0,   505,   505,   508,   514,   519,   536,   536,   566,   567,
     571,   574,   580,   586,   595,   599,   603,   613,   614,   623,
     626,   635,   638,   641,   644,   648,   671,   672,   681,   694,
     697,   714,   722,   737,   745,   751,   763,   776,   777,   780,
     786,   792,   793,   796,   801,   808,   809,   822,   839,   840,
     853,   868,   873,   880,   886,   892,   898,   908,   909,   921,
     924,   927,   935,   940,   947,   953,   959,   965,   974,   977,
     985,  1015,  1025,  1033,  1059,  1092,  1099,  1116,  1123,  1132,
    1143,  1156,  1161,  1166,  1171,  1177,  1186,  1191,  1198,  1199,
    1200,  1206,  1209,  1217,  1225,  1239,  1239,  1268,  1269,  1272,
    1277,  1284,  1298,  1299,  1303,  1311,  1319,  1325,  1331,  1339,
    1345,  1350,  1361,  1384,  1395,  1407,  1413,  1419,  1423,  1426,
    1433,  1443,  1444,  1448,  1455,  1465,  1475,  1486,  1499,  1515,
    1541,  1570,  1583,  1594,  1606,  1617,  1629,  1652,  1664,  1677,
    1678,  1685,  1705,  1713,  1730,  1731,  1738,  1737,  1746,  1750,
    1757,  1761,  1770,  1774,  1780,  1788,  1804,  1805,  1807,  1814,
    1814,  1821,  1826,  1840,  1849,  1871,  1893,  1918,  1929,  1933,
    1940,  1959,  1960,  1963,  1964,  1970,  1976,  1982,  1992,  2002,
    2015,  2029,  2039,  2049,  2062,  2076,  2082,  2094,  2109,  2117,
    2125,  2136,  2151,  2155,  2160,  2165,  2190,  2194,  2202,  2206,
    2210,  2217,  2225,  2234,  2238,  2243,  2252,  2257,  2262,  2270,
    2276,  2291,  2300,  2312,  2313,  2322,  2323,  2324,  2332,  2332,
    2341,  2346,  2351,  2356,  2357,  2358,  2359,  2363,  2365,  2372,
    2380,  2386,  2404,  2428,  2442,  2460,  2464,  2472,  2477,  2482,
    2489,  2500,  2514,  2515,  2521,  2522,  2527,  2528,  2529,  2530,
    2531,  2532,  2533,  2534,  2535,  2536,  2537,  2538,  2539,  2540,
    2541,  2542,  2543,  2550,  2551,  2552,  2556,  2562,  2567,  2572,
    2577,  2582,  2591,  2592,  2596,  2600,  2601,  2602,  2603,  2604,
    2608,  2609,  2610,  2611,  2615,  2616,  2623,  2623,  2624,  2624,
    2628,  2629,  2633,  2634,  2638,  2639,  2640,  2646,  2650,  2659,
    2660,  2669,  2669,  2671,  2674,  2678,  2679,  2685,  2696,  2697,
    2703,  2704,  2710,  2711,  2718,  2719,  2725,  2726,  2737,  2743,
    2749,  2750,  2756,  2770,  2771,  2772,  2774,  2784,  2788,  2789,
    2795,  2804,  2813,  2814,  2820,  2821,  2827,  2828,  2834,  2835,
    2841,  2842,  2853,  2854,  2868,  2873,  2878,  2883,  2895,  2904,
    2905,  2911,  2912,  2917,  2920,  2925,  2933,  2939,  2945,  2962,
    2965,  2971,  2972,  2972,  2973,  2975,  2988,  2993,  2999,  3013,
    3014,  3018,  3021,  3024,  3032,  3033,  3034,  3039,  3038,  3050,
    3058,  3064,  3076,  3077,  3078,  3079,  3082,  3085,  3094,  3108,
    3127,  3135,  3160,  3166,  3180,  3191,  3207,  3210,  3230,  3234,
    3238,  3242,  3249,  3254,  3260,  3269,  3274,  3281,  3289,  3299,
    3304,  3311,  3319,  3329,  3344,  3349,  3356,  3363,  3371,  3379,
    3386,  3395,  3407,  3411,  3418,  3449,  3450,  3454,  3458,  3463,
    3471,  3472,  3477,  3489,  3501,  3508,  3514,  3515,  3516,  3517,
    3521,  3522,  3523,  3527,  3531,  3539,  3540,  3546,  3553,  3560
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
  "ExceptionIdentification", "Type", "SelectionType", "TaggedType",
  "DefinedUntaggedType", "UntaggedType", "MaybeIndirectTaggedType",
  "NSTD_IndirectMarker", "ElementSelection",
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

#define YYPACT_NINF (-511)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-445)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      72,  -511,  -511,   225,    55,   225,  -511,  -511,   225,  -511,
    -511,   -63,    53,    95,  -511,  -511,  -511,  -511,    67,  -511,
     -44,   386,  -511,  -511,    96,    98,   132,   134,   191,   214,
     352,   386,  -511,   258,  -511,  -511,  -511,  -511,  -511,   369,
    -511,  -511,   325,    88,   356,  -511,   377,  -511,   323,  -511,
     290,  -511,   333,   338,  -511,   279,  1746,  -511,  -511,  -511,
     466,   347,   358,  -511,   374,   466,  -511,   149,  -511,   400,
     405,  -511,   521,  -511,  -511,  -511,  -511,  -511,  -511,  -511,
    -511,  -511,  -511,  -511,  -511,  -511,  1746,  -511,  -511,  -511,
    -511,  -511,    19,    38,  -511,  -511,  -511,  -511,  -511,   225,
     466,   429,   451,   456,  -511,   416,   446,   243,   243,   858,
     229,   593,  -511,  -511,  1829,  -511,   384,   313,   858,   599,
     250,  -511,  -511,  -511,  -511,   513,  -511,  -511,   119,  -511,
     384,  -511,  -511,   315,   454,   531,   557,   530,  -511,   565,
     536,  -511,  -511,  -511,   578,   539,  -511,  -511,   582,   540,
    -511,   602,   572,  -511,  -511,   -22,   219,  -511,  -511,  -511,
    -511,    28,  -511,   555,   543,  -511,    94,  -511,  -511,  -511,
    -511,  -511,  1829,  -511,  -511,  -511,  -511,   655,   546,   558,
     559,  -511,   384,   384,    36,  -511,  -511,  -511,   232,  1617,
    -511,  -511,   583,   522,  -511,   556,   538,   554,    12,   660,
     577,  -511,   172,  -511,   292,   542,   688,  -511,  -511,   543,
      83,   961,   623,  -511,  -511,    83,   624,    24,   858,   466,
    -511,  -511,   543,  -511,  -511,   664,   575,   580,  1081,  -511,
    -511,  -511,  -511,   262,   119,  -511,  -511,  -511,  -511,  -511,
    -511,  -511,  -511,  -511,   588,   591,  1617,  -511,  -511,  -511,
    -511,  -511,  -511,  -511,  -511,  -511,  -511,  -511,  -511,   584,
     125,  -511,   698,  -511,   586,   204,   342,  -511,  -511,  -511,
     596,   597,  -511,  -511,   598,  -511,  -511,  -511,  -511,   600,
     605,   598,  -511,  -511,   402,  -511,  -511,   688,   688,   446,
     603,   426,  -511,  -511,  -511,  -511,  -511,   119,   604,   608,
     601,  -511,  -511,   618,  -511,   484,  -511,   619,  -511,   666,
     622,   620,  -511,  -511,    42,    42,   119,   625,   626,   627,
     639,   665,   727,   119,   732,  -511,   543,   119,  -511,  -511,
     118,   759,   595,  -511,   225,  1305,   543,  -511,  -511,   543,
     -35,  -511,  -511,   645,   525,   534,  -511,   656,  -511,  -511,
    -511,  -511,  -511,   -77,    52,  -511,  -511,  -511,   651,  -511,
    -511,   654,  -511,   769,   657,   769,   416,   778,  -511,  -511,
    -511,  -511,   661,  -511,   485,  -511,  -511,  -511,  -511,  -511,
    -511,   384,   653,   466,  -511,   669,  1617,   662,  1201,  -511,
     667,   671,   525,   534,  -511,   674,  -511,    36,   788,   480,
     688,  -511,   505,  1617,  -511,  -511,   664,  -511,   170,  -511,
     119,  -511,    42,   543,    42,   200,    42,   297,   691,   691,
     200,    42,   685,   522,   631,   631,   631,   631,   631,  -511,
     688,  -511,   486,  -511,   677,  1684,  -511,    34,  1829,   543,
    -511,  -511,  1684,  -511,   292,   574,  -511,   688,   574,   243,
    -511,    78,  1617,  -511,  -511,  -511,  -511,    42,    42,   631,
     579,   477,  1513,  -511,   680,   756,  1617,  -511,  -511,  -511,
    -511,  -511,   543,   682,   116,   681,  -511,  -511,  -511,  1684,
     689,  -511,  -511,  1513,  -511,  -511,  1513,  1513,   678,   692,
    1633,   679,   679,   684,  -511,   243,   806,  -511,  -511,   243,
     806,  -511,  -511,   546,   505,  -511,   664,   766,  1617,  -511,
    -511,  1409,  -511,  1201,   690,  -511,   702,  1409,  1409,  1409,
     384,  1617,  -511,   697,   699,  -511,   818,  -511,  -511,  -511,
     487,   664,   548,   286,  -511,  -511,   543,  -511,   633,  -511,
    -511,    42,   223,  -511,    42,    42,  -511,  -511,   734,  -511,
    -511,  -511,   598,   598,  -511,   598,   598,  -511,  -511,   688,
     520,  -511,   700,  -511,  -511,  -511,   819,  -511,  -511,  -511,
    -511,  -511,   704,   706,  -511,   708,   711,  -511,   819,  -511,
    -511,  -511,  -511,   598,  -511,  -511,   805,  -511,  -511,  -511,
      45,  -511,  -511,  -511,  -511,   225,  -511,   713,   717,   534,
    -511,  -511,  -511,   712,  -511,  -511,  -511,    46,   492,  -511,
     493,   806,  -511,   384,   684,  -511,  -511,   384,  -511,  -511,
     818,  -511,  -511,  -511,  -511,  -511,  -511,   719,   534,  -511,
    -511,  -511,   664,   664,  -511,  -511,   498,   718,   598,  -511,
    -511,  -511,  -511,    42,  -511,  -511,   726,  -511,   724,   731,
    1617,   723,   172,  -511,  -511,  -511,  -511,   293,   505,  1617,
     730,   500,  -511,  -511,   543,   735,  -511,  1305,  -511,   688,
     736,  -511,  -511,   679,  -511,  -511,  -511,  -511,    39,  -511,
      39,  1201,   501,   506,  -511,   631,  -511,  -511,  -511,  -511,
    -511,  -511,    31,  -511,    35,   818,  -511,   688,  -511,   688,
     310,  -511,  -511,  -511,   736,   688,  -511,  -511,  -511,  -511,
    -511,  -511,   598,   127,  -511,   172,  -511,   507,  -511,  -511,
    -511,  -511,  -511,  -511,  -511,  -511,  -511,   127,   113,  -511,
    -511,  -511,  -511,   206,  -511,  -511,  -511
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   443,   444,     0,     0,     3,     4,     6,     2,     1,
       5,     8,     0,     0,     9,   447,    16,    11,     0,    12,
      14,    17,    10,    13,     0,     0,     0,     0,     0,     0,
       0,    18,    19,     0,    25,    23,    21,    24,    22,     0,
      20,    15,    57,     0,     0,    27,    37,    58,     0,    61,
       0,    62,    64,    66,     7,    41,     0,    38,    60,    59,
       0,     0,     0,    40,     0,    42,    43,     0,    51,    53,
      55,   272,     0,   273,   274,   275,   276,   277,   285,   278,
     279,   280,   281,   282,   283,   284,    28,    29,    33,    31,
      32,    36,   425,   425,    63,    65,    67,    39,    44,     0,
       0,     0,     0,    35,    30,   425,     0,   425,   425,     0,
     436,     0,   160,   159,     0,   427,   430,   440,     0,     0,
      45,    52,    54,    56,    34,     0,    76,    75,   425,   428,
     430,   429,   198,   188,   189,     0,   185,     0,   246,     0,
       0,   257,   259,   260,     0,   264,   251,   255,     0,   263,
     244,     0,     0,   247,   250,   294,   294,   256,   258,   254,
     172,     0,    79,     0,   292,   171,    71,   266,   245,   262,
     173,   261,     0,    81,   438,   439,   437,     0,     0,   188,
     189,   163,   430,   430,   426,   442,   441,   434,     0,     0,
      47,    46,    48,     0,   161,   426,     0,     0,     0,     0,
     265,   253,   425,   252,     0,     0,     0,   249,   248,     0,
     425,     0,     0,   295,   296,   425,     0,   425,     0,     0,
     165,   299,   293,    73,    74,     0,     0,     0,     0,    69,
     431,   432,   162,   433,   425,   354,   237,   355,   228,   422,
     423,   424,   238,   239,     0,     0,     0,   221,   220,   222,
     218,   211,   213,   215,   216,   225,   226,   223,   224,   448,
     449,   227,     0,    50,   425,   425,     0,   123,   433,   199,
     443,   444,   204,   205,   192,   201,   203,   190,   200,   443,
     444,   195,   191,   271,     0,   402,   404,     0,     0,   447,
     154,     0,   110,   118,   117,   119,   167,   425,   420,     0,
     413,   414,   419,   416,   187,     0,   405,     0,   345,     0,
       0,    98,    99,   109,   398,   398,   425,   447,   188,   189,
       0,     0,     0,   425,     0,   264,     0,   425,   263,   350,
       0,     0,     0,   304,   218,     0,   292,   357,   353,   292,
       0,   301,   303,   305,   308,   310,   312,   314,   316,   320,
     321,   324,   325,     0,   318,   319,   323,   302,   374,   376,
     375,   386,   387,   445,     0,   445,   425,     0,    80,    83,
      82,   300,   220,    95,     0,    86,    89,    88,    92,    93,
      91,   430,   448,     0,   435,     0,     0,   327,     0,   342,
       0,   328,   332,   334,   336,   338,   340,     0,     0,     0,
       0,   214,     0,     0,   231,   232,     0,    49,   209,   206,
     425,   126,   398,   139,   398,   398,   398,   209,   121,   121,
     398,   398,   144,     0,     0,     0,     0,     0,     0,   270,
       0,   186,     0,   409,     0,     0,   174,   425,     0,   292,
     116,   115,     0,   268,     0,     0,   267,     0,     0,   425,
     175,   425,     0,   400,   106,   399,   107,   398,   398,     0,
       0,     0,     0,   265,     0,   379,     0,   344,   356,   346,
     347,   326,     0,     0,     0,     0,   164,   358,   297,     0,
       0,   286,   287,     0,   288,   289,     0,     0,   382,     0,
       0,     0,     0,   447,   177,   425,   446,   176,   181,   425,
     446,    78,    77,     0,     0,    72,     0,     0,     0,    85,
      84,     0,   343,     0,     0,    68,     0,     0,     0,     0,
     430,     0,   229,   233,   234,   242,   219,   240,   243,   217,
       0,     0,     0,   398,   127,   137,   140,   135,     0,   134,
     138,   398,   121,   122,   398,   398,   132,   133,     0,   120,
     145,   124,   194,   196,   202,   193,   197,   403,   269,     0,
       0,   155,     0,   156,   157,   448,   102,   111,   170,   166,
     421,   415,     0,     0,   406,     0,     0,   108,   102,   100,
     401,   105,   104,   322,   309,   377,     0,   380,   361,   359,
       0,   360,   362,   363,   388,     0,   317,     0,   306,   311,
     313,   315,   383,   384,   352,   348,   351,     0,     0,   392,
       0,   167,   167,   430,     0,   178,   167,   430,   182,    70,
      96,    87,    90,    94,   333,   331,   341,   329,   335,   337,
     339,   212,     0,     0,   241,   230,     0,   210,   141,   136,
     207,   208,   129,   398,   131,   128,     0,   410,     0,     0,
       0,     0,   425,   418,   417,   408,   407,   425,     0,     0,
       0,     0,   366,   449,   290,     0,   298,     0,   385,     0,
     394,   396,   391,     0,   390,   169,   168,   180,   426,   184,
     426,     0,     0,     0,   143,     0,   130,   146,   411,   412,
     158,   103,     0,   113,     0,   378,   381,     0,   364,     0,
     369,   291,   389,   307,   395,     0,   393,   179,   183,   330,
     235,   236,   142,     0,   112,   425,   101,     0,   367,   372,
     373,   371,   368,   370,   397,   150,   151,     0,     0,   148,
     152,   114,   365,     0,   147,   149,   153
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -511,  -511,   859,   423,  -511,  -511,   744,  -511,   851,  -511,
    -511,   840,  -511,  -511,  -511,   793,  -511,  -511,  -511,  -511,
    -511,  -511,   815,  -511,   781,  -511,  -511,  -511,   823,   381,
    -511,  -203,  -511,   767,   670,  -355,   383,  -511,   672,   236,
     318,   447,  -511,  -511,  -419,   535,  -380,  -511,   474,   635,
    -511,  -511,  -511,  -511,   175,  -273,  -186,  -363,    -3,  -150,
    -511,  -511,     8,  -196,  -511,  -319,    -8,   468,  -511,   703,
    -190,   483,  -204,   647,   648,  -511,  -185,  -180,  -511,  -157,
      11,  -511,  -476,  -511,  -511,  -114,  -511,  -511,    -2,   518,
    -377,  -511,   -73,   758,  -151,    49,  -511,  -511,  -511,  -320,
    -511,   433,   431,  -356,  -198,  -511,  -362,  -511,   406,   404,
    -189,  -511,  -511,   503,  -511,  -511,  -511,  -511,   434,  -511,
    -511,  -511,  -511,  -511,  -511,  -511,   228,   227,  -511,  -511,
    -511,  -511,  -511,  -511,  -511,  -511,  -511,  -511,   436,   259,
     264,   106,  -511,  -511,   509,  -511,   494,  -511,   372,  -511,
    -511,   496,    66,  -511,  -106,  -113,  -152,   -97,  -511,  -511,
    -511,   -23,   581,   -12,  -510,  -477
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    13,    14,    18,    19,    30,
      31,    32,    44,    45,    86,    87,    56,    57,    64,    65,
     192,   263,    66,    67,    68,    46,    47,    50,    51,   229,
      88,   160,    89,   161,   162,   374,   375,   504,   310,   311,
     652,   312,   291,   692,   292,   126,   544,   266,   267,   412,
     413,   549,   550,   713,   728,   729,   293,   561,   111,   112,
     113,   337,   377,   295,   438,   494,   439,   164,   165,   166,
     274,   275,   276,   415,   416,    90,   251,   338,   402,   253,
     254,   255,   526,   527,   167,   168,   169,   170,   171,   483,
     486,   700,   220,   212,   221,   222,   340,   341,   342,   343,
     344,   345,   346,   347,   389,   390,   391,   392,   393,   394,
     395,   396,   349,   350,   351,   352,   353,   605,   354,   256,
     355,   356,   589,   591,   592,   593,   661,   662,   722,   723,
     357,   358,   658,   359,   490,   360,   361,   362,   608,   609,
     670,   454,   455,   284,   285,   305,   306,   432,   433,   299,
     300,   301,   257,   258,   114,   397,   115,   116,   117,   177,
     187,     7,   495,   259,   260,   261
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   129,   131,   184,   213,   213,    20,   281,   336,   252,
     130,   130,   172,   348,   315,   475,   518,   195,   567,   315,
      52,   172,   105,    15,   313,   336,   514,   366,   620,   313,
     106,    53,    69,    92,   232,   106,   714,    52,   566,   545,
     716,   488,    69,    70,    93,   289,   498,   106,    53,   106,
     614,   530,   294,    70,    91,     9,    15,    15,   308,   489,
     314,   401,    12,    92,    15,   314,   252,    16,   378,   230,
     231,   371,   209,   380,    93,   376,   120,    69,    15,   570,
     663,    16,   578,    24,    91,   452,   173,   233,    70,   289,
     119,     1,     2,   478,   289,   173,   296,   339,   268,    15,
     479,   441,   127,   210,   296,   211,   584,     1,     2,   296,
      33,   223,   224,   664,   339,    48,   597,   163,   309,   725,
     458,   172,   181,   309,   453,   194,   163,   469,   381,    15,
     106,   601,   336,   725,   272,   273,   726,   348,   283,    21,
     107,   108,   404,   405,   109,   107,   108,   440,   272,   273,
     726,   625,   110,   290,   217,   107,   108,   110,   218,   107,
     108,   715,   643,   118,   660,   451,   457,   110,    34,   110,
    -349,   110,   110,   277,   282,   467,   636,   615,   669,    17,
     226,   618,   695,   289,     3,   336,   286,   663,  -349,   663,
     297,   296,   303,    22,   307,   173,   369,   290,   316,   107,
     108,   512,   290,   316,   107,   108,   252,   370,    99,   -97,
     296,   110,   725,   382,   367,   106,   110,    49,   529,   225,
     664,   339,   664,   252,   417,   409,   163,   272,   273,   726,
      35,   398,    36,   693,   552,   553,   379,   555,   556,   734,
     107,   108,   594,   452,     1,     2,   727,   232,   595,   378,
     406,   518,   110,   577,   380,   315,   376,    37,   174,   336,
     727,   414,   419,   476,   348,   313,   477,   580,   507,   583,
     302,   281,   252,  -430,   339,   431,   434,   682,   683,   100,
     336,   587,   453,   336,   336,   348,   252,   294,   348,   348,
      15,   290,   675,   107,   108,   531,   731,   211,     1,     2,
     520,   314,   532,    15,   289,   110,   239,   240,   336,   381,
     336,   474,    38,   209,   336,   336,   336,   175,   470,   709,
     465,   588,   624,   623,   468,   107,   108,   543,   252,   452,
     630,   296,   538,   309,   176,   719,   631,   110,    63,   727,
     736,   252,   638,   296,   215,   296,   211,   703,   339,   378,
     211,   496,   130,   500,   380,    39,   376,   232,   234,   707,
     509,   708,   218,   502,   107,   108,   569,   185,   453,   339,
     190,   510,   339,   339,   378,    12,   110,   -26,   186,   380,
      43,   376,   371,   182,   183,   371,    41,   523,   524,   612,
     528,   371,   720,   616,   382,  -430,   721,   339,   613,   339,
      42,   541,   617,   339,   339,   339,    25,   534,    54,   381,
     233,   298,   290,   211,   107,   108,    26,   379,   286,    59,
      60,   456,   531,   565,   211,   297,   110,   106,    10,   532,
     565,    10,   303,   565,   381,   307,   565,   277,   282,   316,
      27,  -443,    28,   562,    55,  -443,   563,   196,   523,   524,
     562,    29,    58,   563,   125,   735,   572,   533,    61,   575,
     735,   315,   536,    62,   336,   690,   542,   565,   422,   348,
     252,   313,   423,    95,   696,   378,   378,    15,   336,   252,
     380,   380,   376,   376,    96,     1,     2,   562,    15,   278,
     563,    15,   528,   522,   382,   712,   279,   280,   272,   273,
     678,   564,   294,    97,   680,   182,   183,   314,   564,   730,
     302,   573,   525,   701,   576,   622,    15,   379,   535,   382,
     537,   539,   540,   730,   730,   101,   546,   547,   429,   730,
     102,    15,   430,   238,   648,   381,   381,   107,   108,   244,
     245,   103,   379,   264,   265,   564,   296,   434,   565,   110,
     269,   296,   436,   339,   132,   122,   437,   270,   271,   272,
     273,   179,   180,   581,   582,   294,   278,   339,   637,   272,
     273,   649,   665,   279,   280,   272,   273,   123,   565,   124,
    -444,   268,   128,   268,  -444,    15,   197,   238,   239,   240,
      15,   269,   522,   244,   245,   671,   178,   106,   270,   271,
     272,   273,   189,   676,   677,   199,   408,   409,   679,   296,
     446,   505,   558,   635,   447,   506,   559,   506,   672,   674,
     382,   382,   673,   673,   684,   200,   698,   710,   506,   410,
     699,   506,   711,   732,   472,   473,   506,   699,   193,   639,
     297,   481,   482,   379,   379,   316,   528,   642,   484,   485,
     644,   645,   272,   273,   640,   641,   198,   671,   214,   214,
     201,   202,   203,   205,   204,   206,   207,   208,   411,   227,
     211,   228,   235,   236,   237,   289,   132,   238,   239,   240,
     241,   242,   243,   318,   319,   565,   219,   565,   135,   110,
     196,   197,   136,   724,   262,   287,   137,    71,   138,    15,
     139,   140,   288,   297,   363,   365,   383,   107,   108,   141,
     142,   143,  -125,   144,   384,   403,  -125,   145,   407,   110,
     399,   146,   247,   400,   147,    73,    74,    75,   424,   425,
     426,   444,   427,   148,   443,   149,    76,   428,   435,   442,
     372,    77,   151,    78,   152,   445,   448,   449,   450,   686,
     451,    79,   462,   153,   154,   155,   156,   459,   460,   461,
     463,    80,   464,    81,   157,   158,   249,   466,   471,   487,
      82,   159,    83,    84,    85,   480,   491,   106,   132,   492,
     493,   503,   511,   497,   508,   179,   180,   519,  -244,   373,
     135,   521,   513,   515,   136,   543,   548,   110,   137,    71,
     138,   516,   139,   140,   560,   585,   586,   590,   598,   596,
     603,   141,   142,   143,   602,   144,   607,   614,   626,   145,
     611,   627,   632,   146,   633,   634,   147,    73,    74,    75,
     646,   650,   653,   651,   654,   148,   655,   149,    76,   656,
     659,   666,   150,    77,   151,    78,   152,   667,   668,   681,
     685,   687,   688,    79,   691,   153,   154,   155,   156,   689,
     697,   702,     8,    80,   191,    81,   157,   158,   705,    23,
     132,    40,    82,   159,    83,    84,    85,   133,   134,   104,
      98,   121,   135,    94,   619,   188,   136,   364,   368,   621,
     137,    71,   138,   694,   139,   140,   657,   551,   579,   110,
     418,   501,   733,   141,   142,   143,   568,   144,   304,   554,
     517,   145,   420,   421,   216,   146,   599,   600,   147,    73,
      74,    75,   629,   628,   606,   717,   718,   148,   610,   149,
      76,   647,   706,   704,   150,    77,   151,    78,   152,   557,
     571,   574,     0,     0,     0,    79,   499,   153,   154,   155,
     156,     0,     0,     0,     0,    80,     0,    81,   157,   158,
       0,     0,     0,     0,    82,   159,    83,    84,    85,   235,
     236,   237,   317,   132,   238,   239,   240,   241,   242,   243,
     318,   319,     0,     0,     0,     0,     0,     0,   320,     0,
       0,   110,     0,   321,    71,   138,     0,   139,     0,     0,
       0,     0,   322,   323,     0,     0,   141,   142,   143,     0,
     144,   324,     0,     0,   325,     0,     0,     0,   146,   247,
     326,   147,    73,    74,    75,     0,     0,     0,     0,   327,
       0,     0,   328,    76,     0,   329,     0,   248,    77,   151,
      78,   152,     0,     0,   330,     0,     0,     0,    79,     0,
     153,   154,     0,     0,   331,   209,     0,     0,    80,     0,
      81,   157,   158,   249,     0,     0,     0,    82,   159,    83,
      84,    85,   332,     0,     0,     0,     0,     0,     0,     0,
     333,     0,     0,     0,     0,     0,   334,     0,   335,   235,
     236,   237,   317,   132,   238,   239,   240,   241,   242,   243,
     318,   319,     0,     0,     0,     0,     0,     0,   385,     0,
       0,     0,     0,   321,    71,   138,     0,   139,     0,     0,
       0,     0,     0,   386,     0,     0,   141,   142,   143,     0,
     144,     0,     0,     0,   325,     0,     0,     0,   146,   247,
     326,   147,    73,    74,    75,     0,     0,     0,     0,   327,
       0,     0,   328,    76,     0,   329,     0,   248,    77,   151,
      78,   152,     0,     0,   330,     0,     0,     0,    79,     0,
     153,   154,     0,     0,   331,   209,     0,     0,    80,     0,
      81,   157,   158,   249,     0,     0,     0,    82,   159,    83,
      84,    85,   332,     0,     0,     0,     0,     0,     0,     0,
     387,     0,     0,     0,     0,     0,   250,     0,   388,   235,
     236,   237,   317,   132,   238,   239,   240,   241,   242,   243,
     318,   319,     0,     0,     0,     0,     0,     0,   385,     0,
       0,     0,     0,   321,    71,   138,     0,   139,     0,     0,
       0,     0,     0,   386,     0,     0,   141,   142,   143,     0,
     144,     0,     0,     0,   325,     0,     0,     0,   146,   247,
     326,   147,    73,    74,    75,     0,     0,     0,     0,   327,
       0,     0,   328,    76,     0,   329,     0,   248,    77,   151,
      78,   152,     0,     0,   330,     0,     0,     0,    79,     0,
     153,   154,     0,     0,   331,   209,     0,     0,    80,     0,
      81,   157,   158,   249,     0,     0,     0,    82,   159,    83,
      84,    85,   332,   235,   236,   237,   317,   132,   238,   239,
     240,   241,   242,   243,   318,   319,   250,     0,   388,     0,
       0,     0,   320,     0,     0,     0,     0,   321,    71,   138,
       0,   139,     0,     0,     0,     0,     0,     0,     0,     0,
     141,   142,   143,     0,   144,     0,     0,     0,   325,     0,
       0,     0,   146,   247,   326,   147,    73,    74,    75,     0,
       0,     0,     0,   327,     0,     0,   328,    76,     0,   329,
       0,   248,    77,   151,    78,   152,     0,     0,   330,     0,
       0,     0,    79,     0,   153,   154,     0,     0,   331,   209,
       0,     0,    80,     0,    81,   157,   158,   249,     0,     0,
       0,    82,   159,    83,    84,    85,   332,   235,   236,   237,
     317,   132,   238,   239,   240,   241,   242,   243,   318,   319,
     250,     0,   335,     0,     0,     0,     0,     0,     0,     0,
       0,   321,    71,   138,     0,   139,     0,     0,     0,     0,
       0,   386,     0,     0,   141,   142,   143,     0,   144,     0,
       0,     0,   325,     0,     0,     0,   146,   247,   326,   147,
      73,    74,    75,     0,     0,     0,     0,   327,     0,     0,
     328,    76,     0,   329,     0,   248,    77,   151,    78,   152,
       0,     0,   330,     0,     0,     0,    79,     0,   153,   154,
       0,     0,   331,   209,     0,     0,    80,     0,    81,   157,
     158,   249,     0,     0,     0,    82,   159,    83,    84,    85,
     332,   235,   236,   237,   317,   132,   238,   239,   240,   241,
     242,   243,   318,   319,   250,     0,   388,     0,     0,     0,
       0,     0,     0,     0,     0,   321,    71,   138,     0,   139,
       0,     0,     0,     0,     0,     0,     0,     0,   141,   142,
     143,     0,   144,     0,     0,     0,   325,     0,     0,     0,
     146,   247,   326,   147,    73,    74,    75,     0,     0,     0,
       0,   327,     0,     0,   328,    76,     0,   329,     0,   248,
      77,   151,    78,   152,     0,     0,   330,     0,     0,     0,
      79,     0,   153,   154,     0,     0,   331,   209,     0,     0,
      80,     0,    81,   157,   158,   249,     0,     0,     0,    82,
     159,    83,    84,    85,   332,   235,   236,   237,    15,     0,
     238,   239,   240,   241,   242,   243,   244,   245,   250,     0,
     335,   235,   236,   237,    15,     0,   238,   239,   240,   241,
     242,   243,   244,   245,     0,     0,     0,     0,     0,   246,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   247,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   247,     0,   248,     0,    15,   132,   238,   239,   240,
       0,     0,     0,   318,   319,     0,   604,     0,   135,   248,
       0,     0,   136,     0,     0,     0,   137,    71,   138,   249,
     139,   140,     0,     0,     0,     0,     0,     0,     0,   141,
     142,   143,     0,   144,     0,   249,     0,   145,     0,     0,
       0,   146,   250,     0,   147,    73,    74,    75,     0,     0,
       0,     0,     0,   148,     0,   149,    76,    15,   250,     0,
     150,    77,   151,    78,   152,     1,     2,     0,     0,     0,
       0,    79,     0,   153,   154,   155,   156,     0,     0,    71,
       0,    80,     0,    81,   157,   158,     0,     0,     0,     0,
      82,   159,    83,    84,    85,     0,     0,    72,     0,     0,
       0,     0,     0,     0,     0,     0,     0,    73,    74,    75,
       0,     0,     0,     0,     0,     0,     0,     0,    76,     0,
       0,     0,     0,    77,     0,    78,     0,     0,     0,     0,
       0,     0,     0,    79,     0,     0,     0,     0,     0,     0,
       0,   132,     0,    80,     0,    81,     0,     0,   179,   180,
       0,     0,    82,   135,    83,    84,    85,   136,     0,     0,
       0,   137,    71,   138,     0,   139,   140,     0,     0,     0,
       0,     0,     0,     0,   141,   142,   143,     0,   144,     0,
       0,     0,   145,     0,     0,     0,   146,     0,     0,   147,
      73,    74,    75,     0,     0,     0,     0,     0,   148,     0,
     149,    76,     0,     0,     0,   150,    77,   151,    78,   152,
       0,     0,     0,     0,     0,     0,    79,     0,   153,   154,
     155,   156,     0,     0,     0,     0,    80,     0,    81,   157,
     158,     0,     0,     0,     0,    82,   159,    83,    84,    85
};

static const yytype_int16 yycheck[] =
{
      12,   107,   108,   116,   155,   156,    18,   197,   211,   189,
     107,   108,   109,   211,   210,   335,   393,   130,   437,   215,
      43,   118,     3,    11,   210,   228,   388,     3,   504,   215,
      11,    43,    55,    56,   184,    11,     5,    60,     4,   419,
       5,   118,    65,    55,    56,    11,   365,    11,    60,    11,
      11,   406,   202,    65,    56,     0,    11,    11,   209,   136,
     210,   246,   125,    86,    11,   215,   246,    14,   225,   182,
     183,   222,    94,   225,    86,   225,    99,   100,    11,   442,
     590,    14,     4,   127,    86,    43,   109,   184,   100,    11,
      93,    19,    20,   128,    11,   118,   202,   211,   195,    11,
     135,   297,   105,   125,   210,   127,   462,    19,    20,   215,
      14,    17,    18,   590,   228,    27,   479,   109,    40,     6,
     316,   218,   114,    40,    82,   128,   118,     9,   225,    11,
      11,   487,   335,     6,    21,    22,    23,   335,   126,    44,
     121,   122,    17,    18,   125,   121,   122,   297,    21,    22,
      23,   513,   133,   119,   126,   121,   122,   133,   130,   121,
     122,   130,   542,   125,   119,   130,   316,   133,    70,   133,
     118,   133,   133,   196,   197,   326,   531,   496,   132,   126,
     172,   500,   658,    11,   112,   388,   198,   697,   136,   699,
     202,   297,   204,   126,   206,   218,   219,   119,   210,   121,
     122,   386,   119,   215,   121,   122,   386,   219,    59,   126,
     316,   133,     6,   225,   217,    11,   133,   129,   403,   125,
     697,   335,   699,   403,    20,    21,   218,    21,    22,    23,
      98,   234,    98,   652,   424,   425,   225,   427,   428,   126,
     121,   122,   126,    43,    19,    20,   133,   397,   132,   406,
     125,   628,   133,   449,   406,   451,   406,    66,    29,   462,
     133,   264,   265,   336,   462,   451,   339,   452,   381,   459,
     204,   461,   452,    11,   388,   287,   288,   632,   633,   130,
     483,   466,    82,   486,   487,   483,   466,   437,   486,   487,
      11,   119,   611,   121,   122,   125,   715,   127,    19,    20,
     397,   451,   132,    11,    11,   133,    14,    15,   511,   406,
     513,   334,    98,    94,   517,   518,   519,    88,   330,   681,
     323,   472,   511,   508,   327,   121,   122,   104,   508,    43,
     519,   437,   132,    40,   105,    25,   521,   133,    59,   133,
     134,   521,   532,   449,   125,   451,   127,   667,   462,   506,
     127,   363,   449,   365,   506,     3,   506,   507,   126,   678,
     383,   680,   130,   366,   121,   122,   439,    54,    82,   483,
     120,   383,   486,   487,   531,   125,   133,    52,    65,   531,
      55,   531,   533,   121,   122,   536,   128,   399,   400,   495,
     402,   542,    82,   499,   406,   133,    86,   511,   495,   513,
      31,   104,   499,   517,   518,   519,    20,   410,    52,   506,
     507,   119,   119,   127,   121,   122,    30,   406,   430,   129,
     130,   315,   125,   435,   127,   437,   133,    11,     5,   132,
     442,     8,   444,   445,   531,   447,   448,   460,   461,   451,
      54,   126,    56,   435,    67,   130,   435,   132,   460,   461,
     442,    65,   129,   442,    38,   728,   445,   408,   125,   448,
     733,   657,   413,   125,   667,   650,   417,   479,   126,   667,
     650,   657,   130,   126,   659,   632,   633,    11,   681,   659,
     632,   633,   632,   633,   126,    19,    20,   479,    11,    12,
     479,    11,   504,    13,   506,   685,    19,    20,    21,    22,
     613,   435,   652,   129,   617,   121,   122,   657,   442,   713,
     444,   445,     7,   664,   448,   507,    11,   506,   412,   531,
     414,   415,   416,   727,   728,   125,   420,   421,   126,   733,
     125,    11,   130,    13,    14,   632,   633,   121,   122,    19,
      20,    20,   531,    21,    22,   479,   652,   559,   560,   133,
      12,   657,   126,   667,    12,   126,   130,    19,    20,    21,
      22,    19,    20,   457,   458,   715,    12,   681,    20,    21,
      22,   560,   595,    19,    20,    21,    22,   126,   590,   123,
     126,   678,   136,   680,   130,    11,   132,    13,    14,    15,
      11,    12,    13,    19,    20,   607,     3,    11,    19,    20,
      21,    22,     3,   611,   612,    48,    20,    21,   616,   715,
     126,   126,   126,   126,   130,   130,   130,   130,   126,   126,
     632,   633,   130,   130,   126,    95,   126,   126,   130,    43,
     130,   130,   126,   126,    39,    40,   130,   130,   125,   533,
     652,   116,   117,   632,   633,   657,   658,   541,   114,   115,
     544,   545,    21,    22,    21,    22,   125,   669,   155,   156,
      95,   125,    84,    81,   125,   125,    64,    95,    82,    14,
     127,   125,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,   697,   131,   699,    24,   133,
     132,   132,    28,   705,   111,    35,    32,    33,    34,    11,
      36,    37,   125,   715,    81,    81,   131,   121,   122,    45,
      46,    47,   126,    49,   134,   131,   130,    53,    20,   133,
     132,    57,    58,   132,    60,    61,    62,    63,   132,   132,
     132,   130,   132,    69,   126,    71,    72,   132,   135,   135,
      76,    77,    78,    79,    80,   127,   127,    81,   126,   643,
     130,    87,   113,    89,    90,    91,    92,   132,   132,   132,
      95,    97,    35,    99,   100,   101,   102,    35,     9,   113,
     106,   107,   108,   109,   110,   130,   125,    11,    12,   125,
      11,     3,   113,   126,   131,    19,    20,   113,   127,   125,
      24,     3,   130,   126,    28,   104,   111,   133,    32,    33,
      34,   130,    36,    37,   127,   125,    50,   125,   119,   128,
     118,    45,    46,    47,   136,    49,   137,    11,   128,    53,
     136,   119,   125,    57,   125,     7,    60,    61,    62,    63,
      96,   131,   128,    14,   128,    69,   128,    71,    72,   128,
      35,   128,    76,    77,    78,    79,    80,   130,   136,   130,
     132,   125,   128,    87,   131,    89,    90,    91,    92,   128,
     130,   126,     3,    97,   120,    99,   100,   101,   132,    18,
      12,    31,   106,   107,   108,   109,   110,    19,    20,    86,
      65,   100,    24,    60,   503,   118,    28,   215,   218,   506,
      32,    33,    34,   657,    36,    37,   578,   423,   451,   133,
     265,   366,   727,    45,    46,    47,   438,    49,   205,   426,
     392,    53,   265,   265,   156,    57,   483,   486,    60,    61,
      62,    63,   518,   517,   490,   697,   699,    69,   492,    71,
      72,   559,   673,   669,    76,    77,    78,    79,    80,   430,
     444,   447,    -1,    -1,    -1,    87,   365,    89,    90,    91,
      92,    -1,    -1,    -1,    -1,    97,    -1,    99,   100,   101,
      -1,    -1,    -1,    -1,   106,   107,   108,   109,   110,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    27,    -1,
      -1,   133,    -1,    32,    33,    34,    -1,    36,    -1,    -1,
      -1,    -1,    41,    42,    -1,    -1,    45,    46,    47,    -1,
      49,    50,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    68,
      -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,    -1,
      89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     119,    -1,    -1,    -1,    -1,    -1,   125,    -1,   127,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    27,    -1,
      -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,    -1,
      -1,    -1,    -1,    42,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    68,
      -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,    -1,
      89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
     119,    -1,    -1,    -1,    -1,    -1,   125,    -1,   127,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    -1,    -1,    -1,    -1,    -1,    -1,    27,    -1,
      -1,    -1,    -1,    32,    33,    34,    -1,    36,    -1,    -1,
      -1,    -1,    -1,    42,    -1,    -1,    45,    46,    47,    -1,
      49,    -1,    -1,    -1,    53,    -1,    -1,    -1,    57,    58,
      59,    60,    61,    62,    63,    -1,    -1,    -1,    -1,    68,
      -1,    -1,    71,    72,    -1,    74,    -1,    76,    77,    78,
      79,    80,    -1,    -1,    83,    -1,    -1,    -1,    87,    -1,
      89,    90,    -1,    -1,    93,    94,    -1,    -1,    97,    -1,
      99,   100,   101,   102,    -1,    -1,    -1,   106,   107,   108,
     109,   110,   111,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,   125,    -1,   127,    -1,
      -1,    -1,    27,    -1,    -1,    -1,    -1,    32,    33,    34,
      -1,    36,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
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
      -1,    42,    -1,    -1,    45,    46,    47,    -1,    49,    -1,
      -1,    -1,    53,    -1,    -1,    -1,    57,    58,    59,    60,
      61,    62,    63,    -1,    -1,    -1,    -1,    68,    -1,    -1,
      71,    72,    -1,    74,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    83,    -1,    -1,    -1,    87,    -1,    89,    90,
      -1,    -1,    93,    94,    -1,    -1,    97,    -1,    99,   100,
     101,   102,    -1,    -1,    -1,   106,   107,   108,   109,   110,
     111,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,   125,    -1,   127,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    32,    33,    34,    -1,    36,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,    46,
      47,    -1,    49,    -1,    -1,    -1,    53,    -1,    -1,    -1,
      57,    58,    59,    60,    61,    62,    63,    -1,    -1,    -1,
      -1,    68,    -1,    -1,    71,    72,    -1,    74,    -1,    76,
      77,    78,    79,    80,    -1,    -1,    83,    -1,    -1,    -1,
      87,    -1,    89,    90,    -1,    -1,    93,    94,    -1,    -1,
      97,    -1,    99,   100,   101,   102,    -1,    -1,    -1,   106,
     107,   108,   109,   110,   111,     8,     9,    10,    11,    -1,
      13,    14,    15,    16,    17,    18,    19,    20,   125,    -1,
     127,     8,     9,    10,    11,    -1,    13,    14,    15,    16,
      17,    18,    19,    20,    -1,    -1,    -1,    -1,    -1,    42,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    58,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    58,    -1,    76,    -1,    11,    12,    13,    14,    15,
      -1,    -1,    -1,    19,    20,    -1,    73,    -1,    24,    76,
      -1,    -1,    28,    -1,    -1,    -1,    32,    33,    34,   102,
      36,    37,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    45,
      46,    47,    -1,    49,    -1,   102,    -1,    53,    -1,    -1,
      -1,    57,   125,    -1,    60,    61,    62,    63,    -1,    -1,
      -1,    -1,    -1,    69,    -1,    71,    72,    11,   125,    -1,
      76,    77,    78,    79,    80,    19,    20,    -1,    -1,    -1,
      -1,    87,    -1,    89,    90,    91,    92,    -1,    -1,    33,
      -1,    97,    -1,    99,   100,   101,    -1,    -1,    -1,    -1,
     106,   107,   108,   109,   110,    -1,    -1,    51,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    61,    62,    63,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    72,    -1,
      -1,    -1,    -1,    77,    -1,    79,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    87,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    12,    -1,    97,    -1,    99,    -1,    -1,    19,    20,
      -1,    -1,   106,    24,   108,   109,   110,    28,    -1,    -1,
      -1,    32,    33,    34,    -1,    36,    37,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    45,    46,    47,    -1,    49,    -1,
      -1,    -1,    53,    -1,    -1,    -1,    57,    -1,    -1,    60,
      61,    62,    63,    -1,    -1,    -1,    -1,    -1,    69,    -1,
      71,    72,    -1,    -1,    -1,    76,    77,    78,    79,    80,
      -1,    -1,    -1,    -1,    -1,    -1,    87,    -1,    89,    90,
      91,    92,    -1,    -1,    -1,    -1,    97,    -1,    99,   100,
     101,    -1,    -1,    -1,    -1,   106,   107,   108,   109,   110
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    19,    20,   112,   139,   140,   141,   299,   140,     0,
     141,   142,   125,   143,   144,    11,    14,   126,   145,   146,
     301,    44,   126,   146,   127,    20,    30,    54,    56,    65,
     147,   148,   149,    14,    70,    98,    98,    66,    98,     3,
     149,   128,    31,    55,   150,   151,   163,   164,    27,   129,
     165,   166,   299,   301,    52,    67,   154,   155,   129,   129,
     130,   125,   125,    59,   156,   157,   160,   161,   162,   299,
     301,    33,    51,    61,    62,    63,    72,    77,    79,    87,
      97,    99,   106,   108,   109,   110,   152,   153,   168,   170,
     213,   226,   299,   301,   166,   126,   126,   129,   160,    59,
     130,   125,   125,    20,   153,     3,    11,   121,   122,   125,
     133,   196,   197,   198,   292,   294,   295,   296,   125,   196,
     299,   162,   126,   126,   123,    38,   183,   196,   136,   292,
     295,   292,    12,    19,    20,    24,    28,    32,    34,    36,
      37,    45,    46,    47,    49,    53,    57,    60,    69,    71,
      76,    78,    80,    89,    90,    91,    92,   100,   101,   107,
     169,   171,   172,   200,   205,   206,   207,   222,   223,   224,
     225,   226,   295,   299,    29,    88,   105,   297,     3,    19,
      20,   200,   121,   122,   293,    54,    65,   298,   171,     3,
     120,   144,   158,   125,   196,   293,   132,   132,   125,    48,
      95,    95,   125,    84,   125,    81,   125,    64,    95,    94,
     125,   127,   231,   232,   251,   125,   231,   126,   130,   131,
     230,   232,   233,    17,    18,   125,   200,    14,   125,   167,
     293,   293,   197,   295,   126,     8,     9,    10,    13,    14,
      15,    16,    17,    18,    19,    20,    42,    58,    76,   102,
     125,   214,   215,   217,   218,   219,   257,   290,   291,   301,
     302,   303,   111,   159,    21,    22,   185,   186,   295,    12,
      19,    20,    21,    22,   208,   209,   210,   299,    12,    19,
      20,   208,   299,   126,   281,   282,   301,    35,   125,    11,
     119,   180,   182,   194,   197,   201,   292,   301,   119,   287,
     288,   289,   290,   301,   207,   283,   284,   301,   232,    40,
     176,   177,   179,   194,   197,   201,   301,    11,    19,    20,
      27,    32,    41,    42,    50,    53,    59,    68,    71,    74,
      83,    93,   111,   119,   125,   127,   169,   199,   215,   223,
     234,   235,   236,   237,   238,   239,   240,   241,   242,   250,
     251,   252,   253,   254,   256,   258,   259,   268,   269,   271,
     273,   274,   275,    81,   176,    81,     3,   196,   172,   299,
     301,   232,    76,   125,   173,   174,   197,   200,   217,   218,
     294,   295,   301,   131,   134,    27,    42,   119,   127,   242,
     243,   244,   245,   246,   247,   248,   249,   293,   196,   132,
     132,   214,   216,   131,    17,    18,   125,    20,    20,    21,
      43,    82,   187,   188,   196,   211,   212,    20,   187,   196,
     211,   212,   126,   130,   132,   132,   132,   132,   132,   126,
     130,   301,   285,   286,   301,   135,   126,   130,   202,   204,
     197,   201,   135,   126,   130,   127,   126,   130,   127,    81,
     126,   130,    43,    82,   279,   280,   279,   197,   201,   132,
     132,   132,   113,    95,    35,   196,    35,   232,   196,     9,
     301,     9,    39,    40,   299,   237,   230,   230,   128,   135,
     130,   116,   117,   227,   114,   115,   228,   113,   118,   136,
     272,   125,   125,    11,   203,   300,   301,   126,   203,   300,
     301,   183,   196,     3,   175,   126,   130,   293,   131,   299,
     301,   113,   214,   130,   244,   126,   130,   227,   228,   113,
     295,     3,    13,   301,   301,     7,   220,   221,   301,   214,
     173,   125,   132,   233,   196,   279,   233,   279,   132,   279,
     279,   104,   233,   104,   184,   184,   279,   279,   111,   189,
     190,   186,   208,   208,   209,   208,   208,   282,   126,   130,
     127,   195,   200,   218,   290,   301,     4,   182,   205,   230,
     195,   289,   218,   290,   284,   218,   290,   201,     4,   179,
     214,   279,   279,   208,   241,   125,    50,   214,   232,   260,
     125,   261,   262,   263,   126,   132,   128,   195,   119,   239,
     240,   241,   136,   118,    73,   255,   256,   137,   276,   277,
     276,   136,   292,   295,    11,   203,   292,   295,   203,   167,
     220,   174,   200,   214,   248,   244,   128,   119,   246,   247,
     248,   214,   125,   125,     7,   126,   173,    20,   208,   279,
      21,    22,   279,   184,   279,   279,    96,   286,    14,   218,
     131,    14,   178,   128,   128,   128,   128,   178,   270,    35,
     119,   264,   265,   302,   303,   299,   128,   130,   136,   132,
     278,   301,   126,   130,   126,   203,   204,   204,   293,   204,
     293,   130,   173,   173,   126,   132,   279,   125,   128,   128,
     214,   131,   181,   182,   177,   220,   214,   130,   126,   130,
     229,   232,   126,   237,   278,   132,   277,   203,   203,   244,
     126,   126,   208,   191,     5,   130,     5,   264,   265,    25,
      82,    86,   266,   267,   301,     6,    23,   133,   192,   193,
     210,   182,   126,   192,   126,   193,   134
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
     174,   174,   174,   174,   174,   175,   174,   176,   176,   177,
     177,   177,   178,   178,   179,   179,   179,   179,   179,   179,
     180,   180,   180,   181,   181,   182,   182,   182,   182,   182,
     183,   184,   184,   185,   185,   186,   186,   186,   186,   186,
     186,   186,   186,   186,   186,   186,   186,   186,   186,   187,
     187,   188,   188,   188,   189,   189,   191,   190,   192,   192,
     193,   193,   193,   193,   194,   194,   195,   195,   195,   196,
     196,   197,   197,   198,   199,   200,   201,   202,   203,   203,
     204,   205,   205,   206,   206,   206,   206,   206,   206,   206,
     206,   206,   206,   206,   206,   206,   206,   206,   207,   207,
     207,   207,   207,   207,   207,   207,   207,   207,   207,   207,
     207,   208,   208,   209,   210,   210,   211,   211,   211,   212,
     212,   213,   213,   214,   214,   215,   215,   215,   216,   215,
     217,   217,   217,   217,   217,   217,   217,   218,   218,   218,
     218,   218,   218,   218,   218,   218,   218,   219,   219,   219,
     220,   220,   221,   221,   222,   222,   223,   223,   223,   223,
     223,   223,   223,   223,   223,   223,   223,   223,   223,   223,
     223,   223,   223,   224,   224,   224,   225,   225,   225,   225,
     225,   225,   226,   226,   226,   226,   226,   226,   226,   226,
     226,   226,   226,   226,   226,   226,   227,   227,   228,   228,
     229,   229,   230,   230,   231,   231,   231,   232,   232,   233,
     233,   234,   234,   235,   236,   236,   236,   236,   237,   237,
     238,   238,   239,   239,   240,   240,   241,   241,   242,   242,
     242,   242,   242,   242,   242,   242,   242,   243,   243,   243,
     243,   243,   244,   244,   245,   245,   246,   246,   247,   247,
     248,   248,   249,   249,   250,   251,   252,   252,   253,   254,
     254,   255,   255,   256,   257,   257,   258,   258,   258,   259,
     259,   260,   261,   261,   262,   263,   264,   264,   265,   266,
     266,   267,   267,   267,   268,   268,   268,   270,   269,   271,
     271,   271,   272,   272,   272,   272,   273,   273,   274,   274,
     275,   275,   276,   276,   277,   277,   278,   278,   279,   279,
     280,   280,   281,   281,   282,   283,   283,   284,   284,   285,
     285,   286,   286,   287,   288,   288,   289,   289,   289,   289,
     289,   289,   290,   290,   291,   292,   292,   292,   292,   292,
     293,   293,   293,   294,   295,   296,   297,   297,   297,   297,
     298,   298,   298,   299,   299,   300,   300,   301,   302,   303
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
       3,     1,     3,     3,     4,     4,     1,     3,     1,     1,
       3,     1,     1,     1,     3,     0,     3,     0,     1,     1,
       3,     6,     0,     2,     3,     3,     2,     2,     3,     1,
       1,     3,     6,     1,     3,     2,     2,     1,     1,     1,
       5,     0,     1,     1,     3,     1,     2,     3,     4,     4,
       5,     4,     3,     3,     3,     3,     4,     3,     3,     1,
       2,     3,     5,     4,     0,     1,     0,     6,     1,     2,
       1,     1,     1,     3,     1,     3,     1,     1,     3,     1,
       1,     3,     3,     2,     2,     2,     3,     0,     3,     3,
       2,     1,     1,     1,     4,     4,     4,     4,     5,     7,
       6,     4,     5,     7,     6,     1,     4,     3,     1,     1,
       3,     3,     3,     5,     5,     3,     5,     5,     1,     3,
       3,     1,     3,     1,     1,     1,     1,     3,     3,     1,
       3,     4,     7,     1,     2,     1,     1,     3,     0,     3,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     3,
       4,     2,     2,     3,     3,     6,     6,     1,     1,     1,
       1,     2,     1,     1,     1,     1,     1,     1,     2,     2,
       1,     1,     2,     2,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     2,     1,     4,     4,     5,
       4,     3,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       0,     1,     0,     1,     0,     1,     1,     3,     5,     1,
       2,     1,     1,     1,     1,     1,     3,     5,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     3,     1,     1,
       1,     1,     3,     1,     1,     1,     2,     1,     1,     3,
       5,     3,     1,     3,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     2,     2,     2,     2,     2,     3,     1,
       1,     1,     1,     1,     1,     1,     2,     1,     2,     3,
       3,     1,     1,     1,     3,     5,     1,     3,     3,     0,
       1,     1,     1,     1,     1,     1,     1,     0,     5,     2,
       3,     5,     1,     2,     2,     3,     1,     1,     3,     5,
       4,     4,     1,     3,     2,     3,     1,     3,     0,     1,
       1,     2,     1,     3,     1,     1,     3,     4,     4,     1,
       3,     4,     4,     1,     1,     3,     1,     4,     4,     1,
       1,     3,     1,     1,     1,     0,     2,     1,     2,     2,
       0,     2,     2,     3,     2,     4,     0,     1,     1,     1,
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
#line 340 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2114 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 343 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2120 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 341 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2126 "asn1p_y.c"
        break;

    case YYSYMBOL_optJerInstructions: /* optJerInstructions  */
#line 341 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2132 "asn1p_y.c"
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
#line 2404 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 508 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2412 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 514 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2422 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 519 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2431 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 536 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2437 "asn1p_y.c"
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
#line 2460 "asn1p_y.c"
    break;

  case 8: /* optObjectIdentifier: %empty  */
#line 566 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2466 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: ObjectIdentifier  */
#line 567 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2472 "asn1p_y.c"
    break;

  case 10: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 571 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2480 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' '}'  */
#line 574 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2488 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 580 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2499 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 586 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2510 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierElement: Identifier  */
#line 595 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2519 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 599 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2528 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: "number"  */
#line 603 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2537 "asn1p_y.c"
    break;

  case 17: /* optModuleDefinitionFlags: %empty  */
#line 613 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2543 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 614 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2551 "asn1p_y.c"
    break;

  case 19: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 623 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2559 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 626 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2567 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 635 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2575 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 638 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2583 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 641 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2591 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 644 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2599 "asn1p_y.c"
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
#line 2621 "asn1p_y.c"
    break;

  case 26: /* optModuleBody: %empty  */
#line 671 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2627 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: ModuleBody  */
#line 672 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2635 "asn1p_y.c"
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
#line 2650 "asn1p_y.c"
    break;

  case 29: /* AssignmentList: Assignment  */
#line 694 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2658 "asn1p_y.c"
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
#line 2673 "asn1p_y.c"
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
#line 2686 "asn1p_y.c"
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
#line 2699 "asn1p_y.c"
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
#line 2712 "asn1p_y.c"
    break;

  case 34: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 745 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2723 "asn1p_y.c"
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
#line 2736 "asn1p_y.c"
    break;

  case 36: /* Assignment: BasicString  */
#line 763 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2746 "asn1p_y.c"
    break;

  case 37: /* optImports: %empty  */
#line 776 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2752 "asn1p_y.c"
    break;

  case 39: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 780 "asn1p_y.y"
                                            {
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2760 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 786 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2768 "asn1p_y.c"
    break;

  case 41: /* optImportsBundleSet: %empty  */
#line 792 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2774 "asn1p_y.c"
    break;

  case 43: /* ImportsBundleSet: ImportsBundle  */
#line 796 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2784 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 801 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2793 "asn1p_y.c"
    break;

  case 45: /* AssignedIdentifier: %empty  */
#line 808 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2799 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: ObjectIdentifier  */
#line 809 "asn1p_y.y"
                           {
		asn1p_oid_t *oid = (yyvsp[0].a_oid);
		/* the other members too: the value on the stack has only $1 */
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			(yyval.a_aid).oid = oid;
	}
#line 2813 "asn1p_y.c"
    break;

  case 47: /* AssignedIdentifier: TOK_modulevaluereference  */
#line 822 "asn1p_y.y"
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
#line 2831 "asn1p_y.c"
    break;

  case 48: /* SelectionOption: %empty  */
#line 839 "asn1p_y.y"
        { (yyval.a_int) = XPS_NONE; }
#line 2837 "asn1p_y.c"
    break;

  case 49: /* SelectionOption: TOK_WITH TOK_capitalreference  */
#line 840 "asn1p_y.y"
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
#line 2852 "asn1p_y.c"
    break;

  case 50: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption  */
#line 853 "asn1p_y.y"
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
#line 2869 "asn1p_y.c"
    break;

  case 51: /* ImportsList: ImportsElement  */
#line 868 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2879 "asn1p_y.c"
    break;

  case 52: /* ImportsList: ImportsList ',' ImportsElement  */
#line 873 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2888 "asn1p_y.c"
    break;

  case 53: /* ImportsElement: TypeRefName  */
#line 880 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2899 "asn1p_y.c"
    break;

  case 54: /* ImportsElement: TypeRefName '{' '}'  */
#line 886 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2910 "asn1p_y.c"
    break;

  case 55: /* ImportsElement: Identifier  */
#line 892 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2921 "asn1p_y.c"
    break;

  case 56: /* ImportsElement: Identifier '{' '}'  */
#line 898 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 2932 "asn1p_y.c"
    break;

  case 57: /* optExports: %empty  */
#line 908 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2938 "asn1p_y.c"
    break;

  case 58: /* optExports: ExportsDefinition  */
#line 909 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 2952 "asn1p_y.c"
    break;

  case 59: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 921 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 2960 "asn1p_y.c"
    break;

  case 60: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 924 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 2968 "asn1p_y.c"
    break;

  case 61: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 927 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 2978 "asn1p_y.c"
    break;

  case 62: /* ExportsBody: ExportsElement  */
#line 935 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2988 "asn1p_y.c"
    break;

  case 63: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 940 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 2997 "asn1p_y.c"
    break;

  case 64: /* ExportsElement: TypeRefName  */
#line 947 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3008 "asn1p_y.c"
    break;

  case 65: /* ExportsElement: TypeRefName '{' '}'  */
#line 953 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3019 "asn1p_y.c"
    break;

  case 66: /* ExportsElement: Identifier  */
#line 959 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3030 "asn1p_y.c"
    break;

  case 67: /* ExportsElement: Identifier '{' '}'  */
#line 965 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3041 "asn1p_y.c"
    break;

  case 68: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 974 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 3047 "asn1p_y.c"
    break;

  case 69: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 977 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 3060 "asn1p_y.c"
    break;

  case 70: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 985 "asn1p_y.y"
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
#line 3082 "asn1p_y.c"
    break;

  case 71: /* DefinedType: ComplexTypeReference  */
#line 1015 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3094 "asn1p_y.c"
    break;

  case 72: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 1025 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3107 "asn1p_y.c"
    break;

  case 73: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 1033 "asn1p_y.y"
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
#line 3138 "asn1p_y.c"
    break;

  case 74: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1059 "asn1p_y.y"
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
#line 3164 "asn1p_y.c"
    break;

  case 75: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1092 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3176 "asn1p_y.c"
    break;

  case 76: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1099 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3188 "asn1p_y.c"
    break;

  case 77: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1116 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3199 "asn1p_y.c"
    break;

  case 78: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1123 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3210 "asn1p_y.c"
    break;

  case 79: /* ParameterArgumentList: ParameterArgumentName  */
#line 1132 "asn1p_y.y"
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
#line 3226 "asn1p_y.c"
    break;

  case 80: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1143 "asn1p_y.y"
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
#line 3241 "asn1p_y.c"
    break;

  case 81: /* ParameterArgumentName: TypeRefName  */
#line 1156 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3251 "asn1p_y.c"
    break;

  case 82: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1161 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3261 "asn1p_y.c"
    break;

  case 83: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1166 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3271 "asn1p_y.c"
    break;

  case 84: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1171 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3282 "asn1p_y.c"
    break;

  case 85: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1177 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3293 "asn1p_y.c"
    break;

  case 86: /* ActualParameterList: ActualParameter  */
#line 1186 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3303 "asn1p_y.c"
    break;

  case 87: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1191 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3312 "asn1p_y.c"
    break;

  case 90: /* ActualParameter: Tag optJerInstructions UntaggedType  */
#line 1200 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3323 "asn1p_y.c"
    break;

  case 91: /* ActualParameter: TagBeforeTag  */
#line 1206 "asn1p_y.y"
                       {
		YYABORT;
	}
#line 3331 "asn1p_y.c"
    break;

  case 92: /* ActualParameter: SimpleValue  */
#line 1209 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3344 "asn1p_y.c"
    break;

  case 93: /* ActualParameter: DefinedValue  */
#line 1217 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3357 "asn1p_y.c"
    break;

  case 94: /* ActualParameter: Identifier ':' Value  */
#line 1225 "asn1p_y.y"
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
#line 3376 "asn1p_y.c"
    break;

  case 95: /* $@2: %empty  */
#line 1239 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3382 "asn1p_y.c"
    break;

  case 96: /* ActualParameter: '{' $@2 Opaque  */
#line 1239 "asn1p_y.y"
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
#line 3399 "asn1p_y.c"
    break;

  case 97: /* optComponentTypeLists: %empty  */
#line 1268 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3405 "asn1p_y.c"
    break;

  case 98: /* optComponentTypeLists: ComponentTypeLists  */
#line 1269 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3411 "asn1p_y.c"
    break;

  case 99: /* ComponentTypeLists: ComponentType  */
#line 1272 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3421 "asn1p_y.c"
    break;

  case 100: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1277 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3433 "asn1p_y.c"
    break;

  case 101: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1284 "asn1p_y.y"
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
#line 3448 "asn1p_y.c"
    break;

  case 102: /* optVersionNumber: %empty  */
#line 1298 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3454 "asn1p_y.c"
    break;

  case 103: /* optVersionNumber: "number" ':'  */
#line 1299 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3460 "asn1p_y.c"
    break;

  case 104: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1303 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3473 "asn1p_y.c"
    break;

  case 105: /* ComponentType: Identifier SelectionType optMarker  */
#line 1311 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3486 "asn1p_y.c"
    break;

  case 106: /* ComponentType: SelectionType optMarker  */
#line 1319 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_name_selection((yyval.a_expr));
	}
#line 3497 "asn1p_y.c"
    break;

  case 107: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1325 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3508 "asn1p_y.c"
    break;

  case 108: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1331 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3521 "asn1p_y.c"
    break;

  case 109: /* ComponentType: ExtensionAndException  */
#line 1339 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3529 "asn1p_y.c"
    break;

  case 110: /* AlternativeTypeLists: AlternativeType  */
#line 1345 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3539 "asn1p_y.c"
    break;

  case 111: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1350 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3551 "asn1p_y.c"
    break;

  case 112: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1361 "asn1p_y.y"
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
#line 3576 "asn1p_y.c"
    break;

  case 113: /* AlternativeGroupTypes: AlternativeType  */
#line 1384 "asn1p_y.y"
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
#line 3592 "asn1p_y.c"
    break;

  case 114: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1395 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3606 "asn1p_y.c"
    break;

  case 115: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1407 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3617 "asn1p_y.c"
    break;

  case 116: /* AlternativeType: Identifier SelectionType  */
#line 1413 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3628 "asn1p_y.c"
    break;

  case 117: /* AlternativeType: SelectionType  */
#line 1419 "asn1p_y.y"
                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_name_selection((yyval.a_expr));
	}
#line 3637 "asn1p_y.c"
    break;

  case 118: /* AlternativeType: ExtensionAndException  */
#line 1423 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3645 "asn1p_y.c"
    break;

  case 119: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1426 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3654 "asn1p_y.c"
    break;

  case 120: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1433 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3666 "asn1p_y.c"
    break;

  case 121: /* optUNIQUE: %empty  */
#line 1443 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3672 "asn1p_y.c"
    break;

  case 122: /* optUNIQUE: TOK_UNIQUE  */
#line 1444 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3678 "asn1p_y.c"
    break;

  case 123: /* FieldSpec: ClassField  */
#line 1448 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3690 "asn1p_y.c"
    break;

  case 124: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1455 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3699 "asn1p_y.c"
    break;

  case 125: /* ClassField: TOK_typefieldreference  */
#line 1465 "asn1p_y.y"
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
#line 3714 "asn1p_y.c"
    break;

  case 126: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1475 "asn1p_y.y"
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
#line 3729 "asn1p_y.c"
    break;

  case 127: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1486 "asn1p_y.y"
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
#line 3745 "asn1p_y.c"
    break;

  case 128: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1499 "asn1p_y.y"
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
#line 3760 "asn1p_y.c"
    break;

  case 129: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1515 "asn1p_y.y"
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
#line 3786 "asn1p_y.c"
    break;

  case 130: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1541 "asn1p_y.y"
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
#line 3813 "asn1p_y.c"
    break;

  case 131: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1570 "asn1p_y.y"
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
#line 3829 "asn1p_y.c"
    break;

  case 132: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1583 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3843 "asn1p_y.c"
    break;

  case 133: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1594 "asn1p_y.y"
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
#line 3858 "asn1p_y.c"
    break;

  case 134: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1606 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 3872 "asn1p_y.c"
    break;

  case 135: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1617 "asn1p_y.y"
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
#line 3887 "asn1p_y.c"
    break;

  case 136: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1629 "asn1p_y.y"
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
#line 3913 "asn1p_y.c"
    break;

  case 137: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1652 "asn1p_y.y"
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
#line 3928 "asn1p_y.c"
    break;

  case 138: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1664 "asn1p_y.y"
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
#line 3943 "asn1p_y.c"
    break;

  case 140: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1678 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 3952 "asn1p_y.c"
    break;

  case 141: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1685 "asn1p_y.y"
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
#line 3977 "asn1p_y.c"
    break;

  case 142: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1705 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3990 "asn1p_y.c"
    break;

  case 143: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1713 "asn1p_y.y"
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
#line 4009 "asn1p_y.c"
    break;

  case 144: /* optWithSyntax: %empty  */
#line 1730 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 4015 "asn1p_y.c"
    break;

  case 145: /* optWithSyntax: WithSyntax  */
#line 1731 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 4023 "asn1p_y.c"
    break;

  case 146: /* $@3: %empty  */
#line 1738 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 4029 "asn1p_y.c"
    break;

  case 147: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@3 WithSyntaxList '}'  */
#line 1740 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 4037 "asn1p_y.c"
    break;

  case 148: /* WithSyntaxList: WithSyntaxToken  */
#line 1746 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4046 "asn1p_y.c"
    break;

  case 149: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1750 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4055 "asn1p_y.c"
    break;

  case 150: /* WithSyntaxToken: TOK_whitespace  */
#line 1757 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 4064 "asn1p_y.c"
    break;

  case 151: /* WithSyntaxToken: TOK_Literal  */
#line 1761 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 4078 "asn1p_y.c"
    break;

  case 152: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1770 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 4087 "asn1p_y.c"
    break;

  case 153: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1774 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 4095 "asn1p_y.c"
    break;

  case 154: /* ExtensionAndException: "..."  */
#line 1780 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4108 "asn1p_y.c"
    break;

  case 155: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1788 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4122 "asn1p_y.c"
    break;

  case 158: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1807 "asn1p_y.y"
                                 {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4132 "asn1p_y.c"
    break;

  case 161: /* SelectionType: "identifier" '<' Type  */
#line 1821 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4142 "asn1p_y.c"
    break;

  case 162: /* SelectionType: Tag optJerInstructions SelectionType  */
#line 1826 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		if((yyval.a_expr)->tag.tag_class != TC_NOCLASS) {
			fprintf(stderr, "FATAL: %s:%d: a tag written directly "
				"before another tag (X.680 31.2.1) is not "
				"supported\n", ASN_FILENAME, yylineno);
			YYABORT;
		}
		(yyval.a_expr)->tag = (yyvsp[-2].a_tag);
	}
#line 4159 "asn1p_y.c"
    break;

  case 163: /* TaggedType: optTag UntaggedType  */
#line 1840 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4170 "asn1p_y.c"
    break;

  case 164: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1849 "asn1p_y.y"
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
#line 4194 "asn1p_y.c"
    break;

  case 165: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1871 "asn1p_y.y"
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
#line 4218 "asn1p_y.c"
    break;

  case 166: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1893 "asn1p_y.y"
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
#line 4245 "asn1p_y.c"
    break;

  case 167: /* NSTD_IndirectMarker: %empty  */
#line 1918 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4254 "asn1p_y.c"
    break;

  case 168: /* ElementSelection: "identifier" '<' MaybeIndirectTypeDeclaration  */
#line 1929 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4263 "asn1p_y.c"
    break;

  case 169: /* ElementSelection: "identifier" '<' ElementSelection  */
#line 1933 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4272 "asn1p_y.c"
    break;

  case 170: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 1940 "asn1p_y.y"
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
#line 4293 "asn1p_y.c"
    break;

  case 174: /* ConcreteTypeDeclaration: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 1964 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4304 "asn1p_y.c"
    break;

  case 175: /* ConcreteTypeDeclaration: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 1970 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4315 "asn1p_y.c"
    break;

  case 176: /* ConcreteTypeDeclaration: TOK_SET '{' optComponentTypeLists '}'  */
#line 1976 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4326 "asn1p_y.c"
    break;

  case 177: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF ElementSelection  */
#line 1982 "asn1p_y.y"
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
#line 4341 "asn1p_y.c"
    break;

  case 178: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 1992 "asn1p_y.y"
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
#line 4356 "asn1p_y.c"
    break;

  case 179: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier Tag optJerInstructions ElementSelection  */
#line 2002 "asn1p_y.y"
                                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-2].a_tag);
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4374 "asn1p_y.c"
    break;

  case 180: /* ConcreteTypeDeclaration: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2015 "asn1p_y.y"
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
#line 4393 "asn1p_y.c"
    break;

  case 181: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF ElementSelection  */
#line 2029 "asn1p_y.y"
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
#line 4408 "asn1p_y.c"
    break;

  case 182: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2039 "asn1p_y.y"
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
#line 4423 "asn1p_y.c"
    break;

  case 183: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier Tag optJerInstructions ElementSelection  */
#line 2049 "asn1p_y.y"
                                                                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyvsp[0].a_expr)->tag = (yyvsp[-2].a_tag);
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4441 "asn1p_y.c"
    break;

  case 184: /* ConcreteTypeDeclaration: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2062 "asn1p_y.y"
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
#line 4460 "asn1p_y.c"
    break;

  case 185: /* ConcreteTypeDeclaration: TOK_ANY  */
#line 2076 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4471 "asn1p_y.c"
    break;

  case 186: /* ConcreteTypeDeclaration: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 2082 "asn1p_y.y"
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
#line 4488 "asn1p_y.c"
    break;

  case 187: /* ConcreteTypeDeclaration: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 2094 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4500 "asn1p_y.c"
    break;

  case 188: /* ComplexTypeReference: TOK_typereference  */
#line 2109 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4513 "asn1p_y.c"
    break;

  case 189: /* ComplexTypeReference: TOK_capitalreference  */
#line 2117 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4526 "asn1p_y.c"
    break;

  case 190: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 2125 "asn1p_y.y"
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
#line 4542 "asn1p_y.c"
    break;

  case 191: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 2136 "asn1p_y.y"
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
#line 4558 "asn1p_y.c"
    break;

  case 192: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2151 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4567 "asn1p_y.c"
    break;

  case 193: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2155 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4577 "asn1p_y.c"
    break;

  case 194: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2160 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4587 "asn1p_y.c"
    break;

  case 195: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2165 "asn1p_y.y"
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
#line 4611 "asn1p_y.c"
    break;

  case 196: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2190 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4620 "asn1p_y.c"
    break;

  case 197: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2194 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4629 "asn1p_y.c"
    break;

  case 198: /* ComplexTypeReference: TOK_typefromobject  */
#line 2202 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4638 "asn1p_y.c"
    break;

  case 199: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2206 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4647 "asn1p_y.c"
    break;

  case 200: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2210 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4656 "asn1p_y.c"
    break;

  case 201: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2217 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4669 "asn1p_y.c"
    break;

  case 202: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2225 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4681 "asn1p_y.c"
    break;

  case 204: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2238 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4690 "asn1p_y.c"
    break;

  case 205: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2243 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4699 "asn1p_y.c"
    break;

  case 206: /* FieldName: TOK_typefieldreference  */
#line 2252 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4709 "asn1p_y.c"
    break;

  case 207: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2257 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4719 "asn1p_y.c"
    break;

  case 208: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2262 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4729 "asn1p_y.c"
    break;

  case 209: /* DefinedObjectClass: TOK_capitalreference  */
#line 2270 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4739 "asn1p_y.c"
    break;

  case 210: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2276 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4750 "asn1p_y.c"
    break;

  case 211: /* ValueAssignment: Identifier Type TOK_PPEQ Value  */
#line 2291 "asn1p_y.y"
                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4763 "asn1p_y.c"
    break;

  case 212: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ Value  */
#line 2300 "asn1p_y.y"
                                                                       {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 4777 "asn1p_y.c"
    break;

  case 214: /* Value: TOK_CONTAINING Value  */
#line 2313 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 4788 "asn1p_y.c"
    break;

  case 217: /* NonContainingValue: Identifier ':' Value  */
#line 2324 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 4801 "asn1p_y.c"
    break;

  case 218: /* $@4: %empty  */
#line 2332 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 4807 "asn1p_y.c"
    break;

  case 219: /* NonContainingValue: '{' $@4 Opaque  */
#line 2332 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 4818 "asn1p_y.c"
    break;

  case 220: /* SimpleValue: TOK_NULL  */
#line 2341 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 4828 "asn1p_y.c"
    break;

  case 221: /* SimpleValue: TOK_FALSE  */
#line 2346 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 4838 "asn1p_y.c"
    break;

  case 222: /* SimpleValue: TOK_TRUE  */
#line 2351 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 4848 "asn1p_y.c"
    break;

  case 228: /* DefinedValue: TOK_valuefromobject  */
#line 2365 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4860 "asn1p_y.c"
    break;

  case 229: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2372 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 4872 "asn1p_y.c"
    break;

  case 230: /* DefinedValue: IdentifierAsReference '{' ActualParameterList '}'  */
#line 2380 "asn1p_y.y"
                                                            {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-3].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-1].a_expr);
	}
#line 4882 "asn1p_y.c"
    break;

  case 231: /* DefinedValue: IdentifierAsReference TOK_tuple  */
#line 2386 "asn1p_y.y"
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
#line 4905 "asn1p_y.c"
    break;

  case 232: /* DefinedValue: IdentifierAsReference TOK_quadruple  */
#line 2404 "asn1p_y.y"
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
#line 4928 "asn1p_y.c"
    break;

  case 233: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2428 "asn1p_y.y"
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
#line 4947 "asn1p_y.c"
    break;

  case 234: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2442 "asn1p_y.y"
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
#line 4966 "asn1p_y.c"
    break;

  case 235: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2460 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4975 "asn1p_y.c"
    break;

  case 236: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2464 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 4984 "asn1p_y.c"
    break;

  case 237: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2472 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 4994 "asn1p_y.c"
    break;

  case 238: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2477 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 5004 "asn1p_y.c"
    break;

  case 239: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2482 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 5014 "asn1p_y.c"
    break;

  case 240: /* Opaque: OpaqueFirstToken  */
#line 2489 "asn1p_y.y"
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
#line 5030 "asn1p_y.c"
    break;

  case 241: /* Opaque: Opaque TOK_opaque  */
#line 2500 "asn1p_y.y"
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
#line 5047 "asn1p_y.c"
    break;

  case 243: /* OpaqueFirstToken: Identifier  */
#line 2515 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 5056 "asn1p_y.c"
    break;

  case 244: /* BasicTypeId: TOK_NULL  */
#line 2521 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 5062 "asn1p_y.c"
    break;

  case 246: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2527 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 5068 "asn1p_y.c"
    break;

  case 247: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2528 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 5074 "asn1p_y.c"
    break;

  case 248: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2529 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 5080 "asn1p_y.c"
    break;

  case 249: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2530 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 5086 "asn1p_y.c"
    break;

  case 250: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2531 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 5092 "asn1p_y.c"
    break;

  case 251: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2532 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 5098 "asn1p_y.c"
    break;

  case 252: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2533 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 5104 "asn1p_y.c"
    break;

  case 253: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2534 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 5110 "asn1p_y.c"
    break;

  case 254: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2535 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 5116 "asn1p_y.c"
    break;

  case 255: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2536 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 5122 "asn1p_y.c"
    break;

  case 256: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2537 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 5128 "asn1p_y.c"
    break;

  case 257: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2538 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 5134 "asn1p_y.c"
    break;

  case 258: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2539 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 5140 "asn1p_y.c"
    break;

  case 259: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2540 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 5146 "asn1p_y.c"
    break;

  case 260: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2541 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 5152 "asn1p_y.c"
    break;

  case 263: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2550 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 5158 "asn1p_y.c"
    break;

  case 264: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2551 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 5164 "asn1p_y.c"
    break;

  case 265: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2552 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 5170 "asn1p_y.c"
    break;

  case 266: /* BuiltinType: BasicTypeId  */
#line 2556 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 5181 "asn1p_y.c"
    break;

  case 267: /* BuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2562 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5191 "asn1p_y.c"
    break;

  case 268: /* BuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2567 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5201 "asn1p_y.c"
    break;

  case 269: /* BuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2572 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5211 "asn1p_y.c"
    break;

  case 270: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2577 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5221 "asn1p_y.c"
    break;

  case 271: /* BuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2582 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5232 "asn1p_y.c"
    break;

  case 272: /* BasicString: TOK_BMPString  */
#line 2591 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 5238 "asn1p_y.c"
    break;

  case 273: /* BasicString: TOK_GeneralString  */
#line 2592 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 5247 "asn1p_y.c"
    break;

  case 274: /* BasicString: TOK_GraphicString  */
#line 2596 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 5256 "asn1p_y.c"
    break;

  case 275: /* BasicString: TOK_IA5String  */
#line 2600 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 5262 "asn1p_y.c"
    break;

  case 276: /* BasicString: TOK_ISO646String  */
#line 2601 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 5268 "asn1p_y.c"
    break;

  case 277: /* BasicString: TOK_NumericString  */
#line 2602 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5274 "asn1p_y.c"
    break;

  case 278: /* BasicString: TOK_PrintableString  */
#line 2603 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5280 "asn1p_y.c"
    break;

  case 279: /* BasicString: TOK_T61String  */
#line 2604 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5289 "asn1p_y.c"
    break;

  case 280: /* BasicString: TOK_TeletexString  */
#line 2608 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5295 "asn1p_y.c"
    break;

  case 281: /* BasicString: TOK_UniversalString  */
#line 2609 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5301 "asn1p_y.c"
    break;

  case 282: /* BasicString: TOK_UTF8String  */
#line 2610 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5307 "asn1p_y.c"
    break;

  case 283: /* BasicString: TOK_VideotexString  */
#line 2611 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5316 "asn1p_y.c"
    break;

  case 284: /* BasicString: TOK_VisibleString  */
#line 2615 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5322 "asn1p_y.c"
    break;

  case 285: /* BasicString: TOK_ObjectDescriptor  */
#line 2616 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5328 "asn1p_y.c"
    break;

  case 290: /* optConstraint: %empty  */
#line 2628 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5334 "asn1p_y.c"
    break;

  case 292: /* optManyConstraints: %empty  */
#line 2633 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5340 "asn1p_y.c"
    break;

  case 294: /* optSizeOrConstraint: %empty  */
#line 2638 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5346 "asn1p_y.c"
    break;

  case 296: /* optSizeOrConstraint: SizeConstraint  */
#line 2640 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5354 "asn1p_y.c"
    break;

  case 297: /* Constraint: '(' ConstraintSpec ')'  */
#line 2646 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5362 "asn1p_y.c"
    break;

  case 298: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2650 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
		asn1p_value_free((yyvsp[-1].a_value));
    }
#line 5373 "asn1p_y.c"
    break;

  case 300: /* ManyConstraints: ManyConstraints Constraint  */
#line 2660 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5385 "asn1p_y.c"
    break;

  case 304: /* ElementSetSpecs: "..."  */
#line 2674 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5394 "asn1p_y.c"
    break;

  case 306: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2679 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5405 "asn1p_y.c"
    break;

  case 307: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2685 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5418 "asn1p_y.c"
    break;

  case 309: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2697 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5426 "asn1p_y.c"
    break;

  case 311: /* Unions: Unions UnionMark Intersections  */
#line 2704 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5434 "asn1p_y.c"
    break;

  case 313: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2711 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5442 "asn1p_y.c"
    break;

  case 315: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2719 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5450 "asn1p_y.c"
    break;

  case 317: /* Elements: '(' ElementSetSpec ')'  */
#line 2726 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5463 "asn1p_y.c"
    break;

  case 318: /* SubtypeElements: SingleValue  */
#line 2737 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5474 "asn1p_y.c"
    break;

  case 319: /* SubtypeElements: ContainedSubtype  */
#line 2743 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5485 "asn1p_y.c"
    break;

  case 322: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2756 "asn1p_y.y"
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
#line 5504 "asn1p_y.c"
    break;

  case 326: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2774 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5516 "asn1p_y.c"
    break;

  case 327: /* VSElementSetSpecs: "..."  */
#line 2784 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5525 "asn1p_y.c"
    break;

  case 329: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2789 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5536 "asn1p_y.c"
    break;

  case 330: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2795 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5549 "asn1p_y.c"
    break;

  case 331: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2804 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5560 "asn1p_y.c"
    break;

  case 333: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2814 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5568 "asn1p_y.c"
    break;

  case 335: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2821 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5576 "asn1p_y.c"
    break;

  case 337: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2828 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5584 "asn1p_y.c"
    break;

  case 339: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2835 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5592 "asn1p_y.c"
    break;

  case 341: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2842 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5605 "asn1p_y.c"
    break;

  case 343: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2854 "asn1p_y.y"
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
#line 5620 "asn1p_y.c"
    break;

  case 344: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2868 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5628 "asn1p_y.c"
    break;

  case 345: /* SizeConstraint: TOK_SIZE Constraint  */
#line 2873 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5636 "asn1p_y.c"
    break;

  case 346: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 2878 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5646 "asn1p_y.c"
    break;

  case 347: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 2883 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5660 "asn1p_y.c"
    break;

  case 348: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 2895 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5672 "asn1p_y.c"
    break;

  case 350: /* LowerEndValue: TOK_MIN  */
#line 2905 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5681 "asn1p_y.c"
    break;

  case 352: /* UpperEndValue: TOK_MAX  */
#line 2912 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5690 "asn1p_y.c"
    break;

  case 354: /* BitStringValue: TOK_bstring  */
#line 2920 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5700 "asn1p_y.c"
    break;

  case 355: /* BitStringValue: TOK_hstring  */
#line 2925 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 5710 "asn1p_y.c"
    break;

  case 356: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 2933 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5720 "asn1p_y.c"
    break;

  case 357: /* ContainedSubtype: DefinedUntaggedType  */
#line 2939 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 5730 "asn1p_y.c"
    break;

  case 358: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 2945 "asn1p_y.y"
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
#line 5745 "asn1p_y.c"
    break;

  case 359: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 2962 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 5753 "asn1p_y.c"
    break;

  case 360: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 2965 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5763 "asn1p_y.c"
    break;

  case 364: /* FullSpecification: '{' TypeConstraints '}'  */
#line 2973 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 5769 "asn1p_y.c"
    break;

  case 365: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 2975 "asn1p_y.y"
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
#line 5786 "asn1p_y.c"
    break;

  case 366: /* TypeConstraints: NamedConstraint  */
#line 2988 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 5796 "asn1p_y.c"
    break;

  case 367: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 2993 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 5805 "asn1p_y.c"
    break;

  case 368: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 2999 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 5818 "asn1p_y.c"
    break;

  case 369: /* optPresenceConstraint: %empty  */
#line 3013 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 5824 "asn1p_y.c"
    break;

  case 370: /* optPresenceConstraint: PresenceConstraint  */
#line 3014 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 5830 "asn1p_y.c"
    break;

  case 371: /* PresenceConstraint: TOK_PRESENT  */
#line 3018 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 5838 "asn1p_y.c"
    break;

  case 372: /* PresenceConstraint: TOK_ABSENT  */
#line 3021 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 5846 "asn1p_y.c"
    break;

  case 373: /* PresenceConstraint: TOK_OPTIONAL  */
#line 3024 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 5854 "asn1p_y.c"
    break;

  case 377: /* $@5: %empty  */
#line 3039 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 5860 "asn1p_y.c"
    break;

  case 378: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@5 Opaque  */
#line 3039 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 5873 "asn1p_y.c"
    break;

  case 379: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 3050 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 5886 "asn1p_y.c"
    break;

  case 380: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 3058 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5897 "asn1p_y.c"
    break;

  case 381: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 3064 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 5911 "asn1p_y.c"
    break;

  case 382: /* ConstraintRangeSpec: ".."  */
#line 3076 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 5917 "asn1p_y.c"
    break;

  case 383: /* ConstraintRangeSpec: ".." '<'  */
#line 3077 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 5923 "asn1p_y.c"
    break;

  case 384: /* ConstraintRangeSpec: '<' ".."  */
#line 3078 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 5929 "asn1p_y.c"
    break;

  case 385: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 3079 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 5935 "asn1p_y.c"
    break;

  case 386: /* TableConstraint: SimpleTableConstraint  */
#line 3082 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5943 "asn1p_y.c"
    break;

  case 387: /* TableConstraint: ComponentRelationConstraint  */
#line 3085 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 5951 "asn1p_y.c"
    break;

  case 388: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 3094 "asn1p_y.y"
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
#line 5969 "asn1p_y.c"
    break;

  case 389: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 3108 "asn1p_y.y"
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
#line 5990 "asn1p_y.c"
    break;

  case 390: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 3127 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 5998 "asn1p_y.c"
    break;

  case 391: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 3135 "asn1p_y.y"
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
#line 6025 "asn1p_y.c"
    break;

  case 392: /* AtNotationList: AtNotationElement  */
#line 3160 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 6036 "asn1p_y.c"
    break;

  case 393: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 3166 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 6049 "asn1p_y.c"
    break;

  case 394: /* AtNotationElement: '@' ComponentIdList  */
#line 3180 "asn1p_y.y"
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
#line 6065 "asn1p_y.c"
    break;

  case 395: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3191 "asn1p_y.y"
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
#line 6082 "asn1p_y.c"
    break;

  case 396: /* ComponentIdList: Identifier  */
#line 3207 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6090 "asn1p_y.c"
    break;

  case 397: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3210 "asn1p_y.y"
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
#line 6106 "asn1p_y.c"
    break;

  case 398: /* optMarker: %empty  */
#line 3230 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 6115 "asn1p_y.c"
    break;

  case 399: /* optMarker: Marker  */
#line 3234 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 6121 "asn1p_y.c"
    break;

  case 400: /* Marker: TOK_OPTIONAL  */
#line 3238 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 6130 "asn1p_y.c"
    break;

  case 401: /* Marker: TOK_DEFAULT Value  */
#line 3242 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 6139 "asn1p_y.c"
    break;

  case 402: /* IdentifierList: IdentifierElement  */
#line 3249 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6149 "asn1p_y.c"
    break;

  case 403: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3254 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6158 "asn1p_y.c"
    break;

  case 404: /* IdentifierElement: Identifier  */
#line 3260 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 6170 "asn1p_y.c"
    break;

  case 405: /* NamedNumberList: NamedNumber  */
#line 3269 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6180 "asn1p_y.c"
    break;

  case 406: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3274 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6189 "asn1p_y.c"
    break;

  case 407: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3281 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6202 "asn1p_y.c"
    break;

  case 408: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3289 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6215 "asn1p_y.c"
    break;

  case 409: /* NamedBitList: NamedBit  */
#line 3299 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6225 "asn1p_y.c"
    break;

  case 410: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3304 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6234 "asn1p_y.c"
    break;

  case 411: /* NamedBit: Identifier '(' "number" ')'  */
#line 3311 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 6247 "asn1p_y.c"
    break;

  case 412: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3319 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6260 "asn1p_y.c"
    break;

  case 413: /* Enumerations: UniverationList  */
#line 3329 "asn1p_y.y"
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
#line 6278 "asn1p_y.c"
    break;

  case 414: /* UniverationList: UniverationElement  */
#line 3344 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6288 "asn1p_y.c"
    break;

  case 415: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3349 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6297 "asn1p_y.c"
    break;

  case 416: /* UniverationElement: Identifier  */
#line 3356 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6309 "asn1p_y.c"
    break;

  case 417: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3363 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6322 "asn1p_y.c"
    break;

  case 418: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3371 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6335 "asn1p_y.c"
    break;

  case 419: /* UniverationElement: SignedNumber  */
#line 3379 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6347 "asn1p_y.c"
    break;

  case 420: /* UniverationElement: "..."  */
#line 3386 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6360 "asn1p_y.c"
    break;

  case 421: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3395 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		asn1p_value_free((yyvsp[0].a_value));
	}
#line 6374 "asn1p_y.c"
    break;

  case 422: /* SignedNumber: "number"  */
#line 3407 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6383 "asn1p_y.c"
    break;

  case 423: /* SignedNumber: "negative number"  */
#line 3411 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6392 "asn1p_y.c"
    break;

  case 424: /* RealValue: TOK_realnumber  */
#line 3418 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6401 "asn1p_y.c"
    break;

  case 425: /* optTag: %empty  */
#line 3449 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6407 "asn1p_y.c"
    break;

  case 426: /* optTag: Tag optJerInstructions  */
#line 3450 "asn1p_y.y"
                             {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).tag = (yyvsp[-1].a_tag);
    }
#line 6416 "asn1p_y.c"
    break;

  case 427: /* optTag: TagBeforeTag  */
#line 3454 "asn1p_y.y"
                   {
        memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix)));
        YYABORT;
    }
#line 6425 "asn1p_y.c"
    break;

  case 428: /* optTag: TOK_jer_base64 optTag  */
#line 3458 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6435 "asn1p_y.c"
    break;

  case 429: /* optTag: TOK_jer_instruction optTag  */
#line 3463 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6445 "asn1p_y.c"
    break;

  case 430: /* optJerInstructions: %empty  */
#line 3471 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6451 "asn1p_y.c"
    break;

  case 431: /* optJerInstructions: TOK_jer_base64 optJerInstructions  */
#line 3472 "asn1p_y.y"
                                        {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6461 "asn1p_y.c"
    break;

  case 432: /* optJerInstructions: TOK_jer_instruction optJerInstructions  */
#line 3477 "asn1p_y.y"
                                             {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6471 "asn1p_y.c"
    break;

  case 433: /* TagBeforeTag: Tag optJerInstructions Tag  */
#line 3489 "asn1p_y.y"
                                   {
		fprintf(stderr,
			"FATAL: %s:%d: a tag written directly before another "
			"tag (X.680 31.2.1) is not supported: give the inner "
			"tagged type a name of its own, T ::= [1] U with "
			"U ::= [2] INTEGER\n",
			ASN_FILENAME, yylineno);
		asn1p_jer_clear(&(yyvsp[-1].a_prefix).jer);
	}
#line 6485 "asn1p_y.c"
    break;

  case 434: /* Tag: TagTypeValue TagPlicit  */
#line 3501 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6494 "asn1p_y.c"
    break;

  case 435: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3508 "asn1p_y.y"
                                    {
		(yyval.a_tag) = (yyvsp[-2].a_tag);
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6503 "asn1p_y.c"
    break;

  case 436: /* TagClass: %empty  */
#line 3514 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6509 "asn1p_y.c"
    break;

  case 437: /* TagClass: TOK_UNIVERSAL  */
#line 3515 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6515 "asn1p_y.c"
    break;

  case 438: /* TagClass: TOK_APPLICATION  */
#line 3516 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6521 "asn1p_y.c"
    break;

  case 439: /* TagClass: TOK_PRIVATE  */
#line 3517 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6527 "asn1p_y.c"
    break;

  case 440: /* TagPlicit: %empty  */
#line 3521 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6533 "asn1p_y.c"
    break;

  case 441: /* TagPlicit: TOK_IMPLICIT  */
#line 3522 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6539 "asn1p_y.c"
    break;

  case 442: /* TagPlicit: TOK_EXPLICIT  */
#line 3523 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6545 "asn1p_y.c"
    break;

  case 443: /* TypeRefName: TOK_typereference  */
#line 3527 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6554 "asn1p_y.c"
    break;

  case 444: /* TypeRefName: TOK_capitalreference  */
#line 3531 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6563 "asn1p_y.c"
    break;

  case 445: /* optIdentifier: %empty  */
#line 3539 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6569 "asn1p_y.c"
    break;

  case 446: /* optIdentifier: Identifier  */
#line 3540 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6577 "asn1p_y.c"
    break;

  case 447: /* Identifier: "identifier"  */
#line 3546 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6586 "asn1p_y.c"
    break;

  case 448: /* IdentifierAsReference: Identifier  */
#line 3553 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6596 "asn1p_y.c"
    break;

  case 449: /* IdentifierAsValue: IdentifierAsReference  */
#line 3560 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6604 "asn1p_y.c"
    break;


#line 6608 "asn1p_y.c"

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

#line 3564 "asn1p_y.y"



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

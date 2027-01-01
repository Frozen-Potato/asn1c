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
static asn1p_value_t *open_type_value(asn1p_expr_t *type,
	asn1p_value_t *value);
static asn1p_expr_t *open_type_actual(asn1p_expr_t *type,
	asn1p_value_t *value);
static asn1p_constraint_t *open_type_value_element(asn1p_expr_t *type,
	asn1p_value_t *value);
static int check_version_number(const asn1p_expr_t *list,
				asn1c_integer_t number);
int asn1p_buffer_tags; /* see A1P_IMPLICIT_TAGS */
int asn1p_quiet; /* see A1P_QUIET */
static int tag_around(struct asn1p_type_tag_s *tag,
		struct asn1p_type_tag_s *outer);
static void _fixup_anonymous_identifier(asn1p_expr_t *expr);
static void _name_selection(asn1p_expr_t *expr);
static char *_add_selection(asn1p_expr_t *expr, char *name);
static int wsyntx_reserved_word(const char *word);

static asn1p_module_t *currentModule;
static int append_fields(asn1p_ref_t *ref, asn1p_ref_t *fields);
static asn1p_expr_t *field_of_actuals(asn1p_ref_t *base, asn1p_ref_t *fields,
		asn1p_expr_t *actuals);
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


#line 248 "asn1p_y.c"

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
  YYSYMBOL_TOK_parobject = 14,             /* TOK_parobject  */
  YYSYMBOL_TOK_number = 15,                /* "number"  */
  YYSYMBOL_TOK_number_negative = 16,       /* "negative number"  */
  YYSYMBOL_TOK_realnumber = 17,            /* TOK_realnumber  */
  YYSYMBOL_TOK_tuple = 18,                 /* TOK_tuple  */
  YYSYMBOL_TOK_quadruple = 19,             /* TOK_quadruple  */
  YYSYMBOL_TOK_typereference = 20,         /* TOK_typereference  */
  YYSYMBOL_TOK_capitalreference = 21,      /* TOK_capitalreference  */
  YYSYMBOL_TOK_typefieldreference = 22,    /* TOK_typefieldreference  */
  YYSYMBOL_TOK_valuefieldreference = 23,   /* TOK_valuefieldreference  */
  YYSYMBOL_TOK_Literal = 24,               /* TOK_Literal  */
  YYSYMBOL_TOK_ExtValue_BIT_STRING = 25,   /* TOK_ExtValue_BIT_STRING  */
  YYSYMBOL_TOK_ABSENT = 26,                /* TOK_ABSENT  */
  YYSYMBOL_TOK_ABSTRACT_SYNTAX = 27,       /* TOK_ABSTRACT_SYNTAX  */
  YYSYMBOL_TOK_ALL = 28,                   /* TOK_ALL  */
  YYSYMBOL_TOK_ANY = 29,                   /* TOK_ANY  */
  YYSYMBOL_TOK_APPLICATION = 30,           /* TOK_APPLICATION  */
  YYSYMBOL_TOK_AUTOMATIC = 31,             /* TOK_AUTOMATIC  */
  YYSYMBOL_TOK_BEGIN = 32,                 /* TOK_BEGIN  */
  YYSYMBOL_TOK_BIT = 33,                   /* TOK_BIT  */
  YYSYMBOL_TOK_BMPString = 34,             /* TOK_BMPString  */
  YYSYMBOL_TOK_BOOLEAN = 35,               /* TOK_BOOLEAN  */
  YYSYMBOL_TOK_BY = 36,                    /* TOK_BY  */
  YYSYMBOL_TOK_CHARACTER = 37,             /* TOK_CHARACTER  */
  YYSYMBOL_TOK_CHOICE = 38,                /* TOK_CHOICE  */
  YYSYMBOL_TOK_CLASS = 39,                 /* TOK_CLASS  */
  YYSYMBOL_TOK_COMPONENT = 40,             /* TOK_COMPONENT  */
  YYSYMBOL_TOK_COMPONENTS = 41,            /* TOK_COMPONENTS  */
  YYSYMBOL_TOK_CONSTRAINED = 42,           /* TOK_CONSTRAINED  */
  YYSYMBOL_TOK_CONTAINING = 43,            /* TOK_CONTAINING  */
  YYSYMBOL_TOK_DEFAULT = 44,               /* TOK_DEFAULT  */
  YYSYMBOL_TOK_DEFINITIONS = 45,           /* TOK_DEFINITIONS  */
  YYSYMBOL_TOK_DATE = 46,                  /* TOK_DATE  */
  YYSYMBOL_TOK_DATE_TIME = 47,             /* TOK_DATE_TIME  */
  YYSYMBOL_TOK_DURATION = 48,              /* TOK_DURATION  */
  YYSYMBOL_TOK_DEFINED = 49,               /* TOK_DEFINED  */
  YYSYMBOL_TOK_EMBEDDED = 50,              /* TOK_EMBEDDED  */
  YYSYMBOL_TOK_ENCODED = 51,               /* TOK_ENCODED  */
  YYSYMBOL_TOK_ENCODING_CONTROL = 52,      /* TOK_ENCODING_CONTROL  */
  YYSYMBOL_TOK_END = 53,                   /* TOK_END  */
  YYSYMBOL_TOK_ENUMERATED = 54,            /* TOK_ENUMERATED  */
  YYSYMBOL_TOK_EXPLICIT = 55,              /* TOK_EXPLICIT  */
  YYSYMBOL_TOK_EXPORTS = 56,               /* TOK_EXPORTS  */
  YYSYMBOL_TOK_EXTENSIBILITY = 57,         /* TOK_EXTENSIBILITY  */
  YYSYMBOL_TOK_EXTERNAL = 58,              /* TOK_EXTERNAL  */
  YYSYMBOL_TOK_FALSE = 59,                 /* TOK_FALSE  */
  YYSYMBOL_TOK_FROM = 60,                  /* TOK_FROM  */
  YYSYMBOL_TOK_GeneralizedTime = 61,       /* TOK_GeneralizedTime  */
  YYSYMBOL_TOK_GeneralString = 62,         /* TOK_GeneralString  */
  YYSYMBOL_TOK_GraphicString = 63,         /* TOK_GraphicString  */
  YYSYMBOL_TOK_IA5String = 64,             /* TOK_IA5String  */
  YYSYMBOL_TOK_IDENTIFIER = 65,            /* TOK_IDENTIFIER  */
  YYSYMBOL_TOK_IMPLICIT = 66,              /* TOK_IMPLICIT  */
  YYSYMBOL_TOK_IMPLIED = 67,               /* TOK_IMPLIED  */
  YYSYMBOL_TOK_IMPORTS = 68,               /* TOK_IMPORTS  */
  YYSYMBOL_TOK_INCLUDES = 69,              /* TOK_INCLUDES  */
  YYSYMBOL_TOK_INSTANCE = 70,              /* TOK_INSTANCE  */
  YYSYMBOL_TOK_INSTRUCTIONS = 71,          /* TOK_INSTRUCTIONS  */
  YYSYMBOL_TOK_INTEGER = 72,               /* TOK_INTEGER  */
  YYSYMBOL_TOK_ISO646String = 73,          /* TOK_ISO646String  */
  YYSYMBOL_TOK_MAX = 74,                   /* TOK_MAX  */
  YYSYMBOL_TOK_MIN = 75,                   /* TOK_MIN  */
  YYSYMBOL_TOK_MINUS_INFINITY = 76,        /* TOK_MINUS_INFINITY  */
  YYSYMBOL_TOK_NULL = 77,                  /* TOK_NULL  */
  YYSYMBOL_TOK_NumericString = 78,         /* TOK_NumericString  */
  YYSYMBOL_TOK_OBJECT = 79,                /* TOK_OBJECT  */
  YYSYMBOL_TOK_ObjectDescriptor = 80,      /* TOK_ObjectDescriptor  */
  YYSYMBOL_TOK_OCTET = 81,                 /* TOK_OCTET  */
  YYSYMBOL_TOK_OF = 82,                    /* TOK_OF  */
  YYSYMBOL_TOK_OPTIONAL = 83,              /* TOK_OPTIONAL  */
  YYSYMBOL_TOK_PATTERN = 84,               /* TOK_PATTERN  */
  YYSYMBOL_TOK_PDV = 85,                   /* TOK_PDV  */
  YYSYMBOL_TOK_PLUS_INFINITY = 86,         /* TOK_PLUS_INFINITY  */
  YYSYMBOL_TOK_PRESENT = 87,               /* TOK_PRESENT  */
  YYSYMBOL_TOK_PrintableString = 88,       /* TOK_PrintableString  */
  YYSYMBOL_TOK_PRIVATE = 89,               /* TOK_PRIVATE  */
  YYSYMBOL_TOK_REAL = 90,                  /* TOK_REAL  */
  YYSYMBOL_TOK_RELATIVE_OID = 91,          /* TOK_RELATIVE_OID  */
  YYSYMBOL_TOK_SEQUENCE = 92,              /* TOK_SEQUENCE  */
  YYSYMBOL_TOK_SET = 93,                   /* TOK_SET  */
  YYSYMBOL_TOK_SETTINGS = 94,              /* TOK_SETTINGS  */
  YYSYMBOL_TOK_SIZE = 95,                  /* TOK_SIZE  */
  YYSYMBOL_TOK_STRING = 96,                /* TOK_STRING  */
  YYSYMBOL_TOK_SYNTAX = 97,                /* TOK_SYNTAX  */
  YYSYMBOL_TOK_T61String = 98,             /* TOK_T61String  */
  YYSYMBOL_TOK_TAGS = 99,                  /* TOK_TAGS  */
  YYSYMBOL_TOK_TeletexString = 100,        /* TOK_TeletexString  */
  YYSYMBOL_TOK_TIME = 101,                 /* TOK_TIME  */
  YYSYMBOL_TOK_TIME_OF_DAY = 102,          /* TOK_TIME_OF_DAY  */
  YYSYMBOL_TOK_TRUE = 103,                 /* TOK_TRUE  */
  YYSYMBOL_TOK_TYPE_IDENTIFIER = 104,      /* TOK_TYPE_IDENTIFIER  */
  YYSYMBOL_TOK_UNIQUE = 105,               /* TOK_UNIQUE  */
  YYSYMBOL_TOK_UNIVERSAL = 106,            /* TOK_UNIVERSAL  */
  YYSYMBOL_TOK_UniversalString = 107,      /* TOK_UniversalString  */
  YYSYMBOL_TOK_UTCTime = 108,              /* TOK_UTCTime  */
  YYSYMBOL_TOK_UTF8String = 109,           /* TOK_UTF8String  */
  YYSYMBOL_TOK_VideotexString = 110,       /* TOK_VideotexString  */
  YYSYMBOL_TOK_VisibleString = 111,        /* TOK_VisibleString  */
  YYSYMBOL_TOK_WITH = 112,                 /* TOK_WITH  */
  YYSYMBOL_UTF8_BOM = 113,                 /* "UTF-8 byte order mark"  */
  YYSYMBOL_TOK_EXCEPT = 114,               /* TOK_EXCEPT  */
  YYSYMBOL_115_ = 115,                     /* '^'  */
  YYSYMBOL_TOK_INTERSECTION = 116,         /* TOK_INTERSECTION  */
  YYSYMBOL_117_ = 117,                     /* '|'  */
  YYSYMBOL_TOK_UNION = 118,                /* TOK_UNION  */
  YYSYMBOL_TOK_TwoDots = 119,              /* ".."  */
  YYSYMBOL_TOK_ThreeDots = 120,            /* "..."  */
  YYSYMBOL_TOK_modulevaluereference = 121, /* TOK_modulevaluereference  */
  YYSYMBOL_TOK_jer_base64 = 122,           /* TOK_jer_base64  */
  YYSYMBOL_TOK_jer_instruction = 123,      /* TOK_jer_instruction  */
  YYSYMBOL_TOK_jer_control = 124,          /* TOK_jer_control  */
  YYSYMBOL_125_concrete_TypeDeclaration_ = 125, /* "concrete TypeDeclaration"  */
  YYSYMBOL_126_ = 126,                     /* '{'  */
  YYSYMBOL_127_ = 127,                     /* '}'  */
  YYSYMBOL_128_ = 128,                     /* '('  */
  YYSYMBOL_129_ = 129,                     /* ')'  */
  YYSYMBOL_130_ = 130,                     /* ';'  */
  YYSYMBOL_131_ = 131,                     /* ','  */
  YYSYMBOL_132_ = 132,                     /* '.'  */
  YYSYMBOL_133_ = 133,                     /* ':'  */
  YYSYMBOL_134_ = 134,                     /* '['  */
  YYSYMBOL_135_ = 135,                     /* ']'  */
  YYSYMBOL_136_ = 136,                     /* '!'  */
  YYSYMBOL_137_ = 137,                     /* '<'  */
  YYSYMBOL_138_ = 138,                     /* '@'  */
  YYSYMBOL_YYACCEPT = 139,                 /* $accept  */
  YYSYMBOL_ParsedGrammar = 140,            /* ParsedGrammar  */
  YYSYMBOL_ModuleList = 141,               /* ModuleList  */
  YYSYMBOL_ModuleDefinition = 142,         /* ModuleDefinition  */
  YYSYMBOL_143_1 = 143,                    /* $@1  */
  YYSYMBOL_144_2 = 144,                    /* $@2  */
  YYSYMBOL_optObjectIdentifier = 145,      /* optObjectIdentifier  */
  YYSYMBOL_ObjectIdentifier = 146,         /* ObjectIdentifier  */
  YYSYMBOL_ObjectIdentifierBody = 147,     /* ObjectIdentifierBody  */
  YYSYMBOL_ObjectIdentifierElement = 148,  /* ObjectIdentifierElement  */
  YYSYMBOL_optModuleDefinitionFlags = 149, /* optModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlags = 150,    /* ModuleDefinitionFlags  */
  YYSYMBOL_ModuleDefinitionFlag = 151,     /* ModuleDefinitionFlag  */
  YYSYMBOL_optModuleBody = 152,            /* optModuleBody  */
  YYSYMBOL_ModuleBody = 153,               /* ModuleBody  */
  YYSYMBOL_AssignmentList = 154,           /* AssignmentList  */
  YYSYMBOL_Assignment = 155,               /* Assignment  */
  YYSYMBOL_optImports = 156,               /* optImports  */
  YYSYMBOL_ImportsDefinition = 157,        /* ImportsDefinition  */
  YYSYMBOL_optImportsBundleSet = 158,      /* optImportsBundleSet  */
  YYSYMBOL_ImportsBundleSet = 159,         /* ImportsBundleSet  */
  YYSYMBOL_AssignedIdentifier = 160,       /* AssignedIdentifier  */
  YYSYMBOL_ModuleValueReference = 161,     /* ModuleValueReference  */
  YYSYMBOL_SelectionOption = 162,          /* SelectionOption  */
  YYSYMBOL_ImportsBundle = 163,            /* ImportsBundle  */
  YYSYMBOL_ImportsList = 164,              /* ImportsList  */
  YYSYMBOL_ImportsElement = 165,           /* ImportsElement  */
  YYSYMBOL_optExports = 166,               /* optExports  */
  YYSYMBOL_ExportsDefinition = 167,        /* ExportsDefinition  */
  YYSYMBOL_ExportsBody = 168,              /* ExportsBody  */
  YYSYMBOL_ExportsElement = 169,           /* ExportsElement  */
  YYSYMBOL_ValueSet = 170,                 /* ValueSet  */
  YYSYMBOL_ValueSetTypeAssignment = 171,   /* ValueSetTypeAssignment  */
  YYSYMBOL_DefinedType = 172,              /* DefinedType  */
  YYSYMBOL_DataTypeReference = 173,        /* DataTypeReference  */
  YYSYMBOL_ParameterArgumentList = 174,    /* ParameterArgumentList  */
  YYSYMBOL_ParameterArgumentName = 175,    /* ParameterArgumentName  */
  YYSYMBOL_ActualParameterList = 176,      /* ActualParameterList  */
  YYSYMBOL_ActualParameter = 177,          /* ActualParameter  */
  YYSYMBOL_178_3 = 178,                    /* $@3  */
  YYSYMBOL_optComponentTypeLists = 179,    /* optComponentTypeLists  */
  YYSYMBOL_ComponentTypeLists = 180,       /* ComponentTypeLists  */
  YYSYMBOL_optVersionNumber = 181,         /* optVersionNumber  */
  YYSYMBOL_ComponentType = 182,            /* ComponentType  */
  YYSYMBOL_AlternativeTypeLists = 183,     /* AlternativeTypeLists  */
  YYSYMBOL_AlternativeGroupTypes = 184,    /* AlternativeGroupTypes  */
  YYSYMBOL_AlternativeType = 185,          /* AlternativeType  */
  YYSYMBOL_ObjectClass = 186,              /* ObjectClass  */
  YYSYMBOL_optUNIQUE = 187,                /* optUNIQUE  */
  YYSYMBOL_FieldSpec = 188,                /* FieldSpec  */
  YYSYMBOL_ClassField = 189,               /* ClassField  */
  YYSYMBOL_ClassFieldTypeRef = 190,        /* ClassFieldTypeRef  */
  YYSYMBOL_ClassFieldTypeRef0 = 191,       /* ClassFieldTypeRef0  */
  YYSYMBOL_optWithSyntax = 192,            /* optWithSyntax  */
  YYSYMBOL_WithSyntax = 193,               /* WithSyntax  */
  YYSYMBOL_194_4 = 194,                    /* $@4  */
  YYSYMBOL_WithSyntaxList = 195,           /* WithSyntaxList  */
  YYSYMBOL_WithSyntaxToken = 196,          /* WithSyntaxToken  */
  YYSYMBOL_ExtensionAndException = 197,    /* ExtensionAndException  */
  YYSYMBOL_ExceptionIdentification = 198,  /* ExceptionIdentification  */
  YYSYMBOL_Type = 199,                     /* Type  */
  YYSYMBOL_SelectionType = 200,            /* SelectionType  */
  YYSYMBOL_TaggedType = 201,               /* TaggedType  */
  YYSYMBOL_DefinedUntaggedType = 202,      /* DefinedUntaggedType  */
  YYSYMBOL_UntaggedType = 203,             /* UntaggedType  */
  YYSYMBOL_MaybeIndirectTaggedType = 204,  /* MaybeIndirectTaggedType  */
  YYSYMBOL_NSTD_IndirectMarker = 205,      /* NSTD_IndirectMarker  */
  YYSYMBOL_ElementSelection = 206,         /* ElementSelection  */
  YYSYMBOL_MaybeIndirectTypeDeclaration = 207, /* MaybeIndirectTypeDeclaration  */
  YYSYMBOL_TypeDeclaration = 208,          /* TypeDeclaration  */
  YYSYMBOL_ConcreteTypeDeclaration = 209,  /* ConcreteTypeDeclaration  */
  YYSYMBOL_ConstructedType = 210,          /* ConstructedType  */
  YYSYMBOL_ComplexTypeReference = 211,     /* ComplexTypeReference  */
  YYSYMBOL_ComplexTypeReferenceAmpList = 212, /* ComplexTypeReferenceAmpList  */
  YYSYMBOL_ComplexTypeReferenceElement = 213, /* ComplexTypeReferenceElement  */
  YYSYMBOL_PrimitiveFieldReference = 214,  /* PrimitiveFieldReference  */
  YYSYMBOL_FieldName = 215,                /* FieldName  */
  YYSYMBOL_DefinedObjectClass = 216,       /* DefinedObjectClass  */
  YYSYMBOL_ValueAssignment = 217,          /* ValueAssignment  */
  YYSYMBOL_Value = 218,                    /* Value  */
  YYSYMBOL_NonContainingValue = 219,       /* NonContainingValue  */
  YYSYMBOL_220_5 = 220,                    /* $@5  */
  YYSYMBOL_SimpleValue = 221,              /* SimpleValue  */
  YYSYMBOL_ValueActuals = 222,             /* ValueActuals  */
  YYSYMBOL_DefinedValue = 223,             /* DefinedValue  */
  YYSYMBOL_RestrictedCharacterStringValue = 224, /* RestrictedCharacterStringValue  */
  YYSYMBOL_Opaque = 225,                   /* Opaque  */
  YYSYMBOL_OpaqueFirstToken = 226,         /* OpaqueFirstToken  */
  YYSYMBOL_BasicTypeId = 227,              /* BasicTypeId  */
  YYSYMBOL_BasicTypeIdNotNull = 228,       /* BasicTypeIdNotNull  */
  YYSYMBOL_BasicTypeId_UniverationCompatible = 229, /* BasicTypeId_UniverationCompatible  */
  YYSYMBOL_BuiltinType = 230,              /* BuiltinType  */
  YYSYMBOL_NamedBuiltinType = 231,         /* NamedBuiltinType  */
  YYSYMBOL_BasicString = 232,              /* BasicString  */
  YYSYMBOL_UnionMark = 233,                /* UnionMark  */
  YYSYMBOL_IntersectionMark = 234,         /* IntersectionMark  */
  YYSYMBOL_optConstraint = 235,            /* optConstraint  */
  YYSYMBOL_optManyConstraints = 236,       /* optManyConstraints  */
  YYSYMBOL_optSizeOrConstraint = 237,      /* optSizeOrConstraint  */
  YYSYMBOL_Constraint = 238,               /* Constraint  */
  YYSYMBOL_ManyConstraints = 239,          /* ManyConstraints  */
  YYSYMBOL_ConstraintSpec = 240,           /* ConstraintSpec  */
  YYSYMBOL_SubtypeConstraint = 241,        /* SubtypeConstraint  */
  YYSYMBOL_ElementSetSpecs = 242,          /* ElementSetSpecs  */
  YYSYMBOL_ElementSetSpec = 243,           /* ElementSetSpec  */
  YYSYMBOL_Unions = 244,                   /* Unions  */
  YYSYMBOL_Intersections = 245,            /* Intersections  */
  YYSYMBOL_IntersectionElements = 246,     /* IntersectionElements  */
  YYSYMBOL_Elements = 247,                 /* Elements  */
  YYSYMBOL_SubtypeElements = 248,          /* SubtypeElements  */
  YYSYMBOL_VSElementSetSpecs = 249,        /* VSElementSetSpecs  */
  YYSYMBOL_VSElementSetSpec = 250,         /* VSElementSetSpec  */
  YYSYMBOL_VSUnions = 251,                 /* VSUnions  */
  YYSYMBOL_VSIntersections = 252,          /* VSIntersections  */
  YYSYMBOL_VSIntersectionElements = 253,   /* VSIntersectionElements  */
  YYSYMBOL_VSElements = 254,               /* VSElements  */
  YYSYMBOL_VSSubtypeElements = 255,        /* VSSubtypeElements  */
  YYSYMBOL_PermittedAlphabet = 256,        /* PermittedAlphabet  */
  YYSYMBOL_SizeConstraint = 257,           /* SizeConstraint  */
  YYSYMBOL_PatternConstraint = 258,        /* PatternConstraint  */
  YYSYMBOL_ValueRange = 259,               /* ValueRange  */
  YYSYMBOL_LowerEndValue = 260,            /* LowerEndValue  */
  YYSYMBOL_UpperEndValue = 261,            /* UpperEndValue  */
  YYSYMBOL_SingleValue = 262,              /* SingleValue  */
  YYSYMBOL_TypedValue = 263,               /* TypedValue  */
  YYSYMBOL_OpenTypeValueType = 264,        /* OpenTypeValueType  */
  YYSYMBOL_WrittenType = 265,              /* WrittenType  */
  YYSYMBOL_BitStringValue = 266,           /* BitStringValue  */
  YYSYMBOL_ContainedSubtype = 267,         /* ContainedSubtype  */
  YYSYMBOL_InnerTypeConstraints = 268,     /* InnerTypeConstraints  */
  YYSYMBOL_SingleTypeConstraint = 269,     /* SingleTypeConstraint  */
  YYSYMBOL_MultipleTypeConstraints = 270,  /* MultipleTypeConstraints  */
  YYSYMBOL_FullSpecification = 271,        /* FullSpecification  */
  YYSYMBOL_PartialSpecification = 272,     /* PartialSpecification  */
  YYSYMBOL_TypeConstraints = 273,          /* TypeConstraints  */
  YYSYMBOL_NamedConstraint = 274,          /* NamedConstraint  */
  YYSYMBOL_optPresenceConstraint = 275,    /* optPresenceConstraint  */
  YYSYMBOL_PresenceConstraint = 276,       /* PresenceConstraint  */
  YYSYMBOL_GeneralConstraint = 277,        /* GeneralConstraint  */
  YYSYMBOL_UserDefinedConstraint = 278,    /* UserDefinedConstraint  */
  YYSYMBOL_279_6 = 279,                    /* $@6  */
  YYSYMBOL_ContentsConstraint = 280,       /* ContentsConstraint  */
  YYSYMBOL_ConstraintRangeSpec = 281,      /* ConstraintRangeSpec  */
  YYSYMBOL_TableConstraint = 282,          /* TableConstraint  */
  YYSYMBOL_SimpleTableConstraint = 283,    /* SimpleTableConstraint  */
  YYSYMBOL_ComponentRelationConstraint = 284, /* ComponentRelationConstraint  */
  YYSYMBOL_AtNotationList = 285,           /* AtNotationList  */
  YYSYMBOL_AtNotationElement = 286,        /* AtNotationElement  */
  YYSYMBOL_ComponentIdList = 287,          /* ComponentIdList  */
  YYSYMBOL_optMarker = 288,                /* optMarker  */
  YYSYMBOL_Marker = 289,                   /* Marker  */
  YYSYMBOL_IdentifierList = 290,           /* IdentifierList  */
  YYSYMBOL_IdentifierElement = 291,        /* IdentifierElement  */
  YYSYMBOL_NamedNumberList = 292,          /* NamedNumberList  */
  YYSYMBOL_NamedNumber = 293,              /* NamedNumber  */
  YYSYMBOL_NamedBitList = 294,             /* NamedBitList  */
  YYSYMBOL_NamedBit = 295,                 /* NamedBit  */
  YYSYMBOL_Enumerations = 296,             /* Enumerations  */
  YYSYMBOL_UniverationList = 297,          /* UniverationList  */
  YYSYMBOL_UniverationElement = 298,       /* UniverationElement  */
  YYSYMBOL_SignedNumber = 299,             /* SignedNumber  */
  YYSYMBOL_RealValue = 300,                /* RealValue  */
  YYSYMBOL_optTag = 301,                   /* optTag  */
  YYSYMBOL_Tag = 302,                      /* Tag  */
  YYSYMBOL_TagTypeValue = 303,             /* TagTypeValue  */
  YYSYMBOL_TagClass = 304,                 /* TagClass  */
  YYSYMBOL_TagPlicit = 305,                /* TagPlicit  */
  YYSYMBOL_TypeRefName = 306,              /* TypeRefName  */
  YYSYMBOL_optIdentifier = 307,            /* optIdentifier  */
  YYSYMBOL_Identifier = 308,               /* Identifier  */
  YYSYMBOL_IdentifierAsReference = 309,    /* IdentifierAsReference  */
  YYSYMBOL_IdentifierAsValue = 310         /* IdentifierAsValue  */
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
#define YYLAST   2484

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  139
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  172
/* YYNRULES -- Number of rules.  */
#define YYNRULES  476
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  804

/* YYMAXUTOK -- Last valid token kind.  */
#define YYMAXUTOK   378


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
       2,     2,     2,   136,     2,     2,     2,     2,     2,     2,
     128,   129,     2,     2,   131,     2,   132,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,   133,   130,
     137,     2,     2,     2,   138,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,   134,     2,   135,   115,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,     2,     2,     2,     2,     2,     2,     2,
       2,     2,     2,   126,   117,   127,     2,     2,     2,     2,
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
     105,   106,   107,   108,   109,   110,   111,   112,   113,   114,
     116,   118,   119,   120,   121,   122,   123,   124,   125
};

#if YYDEBUG
/* YYRLINE[YYN] -- Source line where rule number YYN was defined.  */
static const yytype_int16 yyrline[] =
{
       0,   526,   526,   529,   535,   540,   557,   562,   557,   589,
     590,   594,   597,   603,   609,   618,   622,   626,   636,   637,
     646,   649,   658,   661,   664,   667,   671,   694,   695,   704,
     717,   720,   737,   745,   760,   768,   774,   786,   799,   800,
     803,   809,   815,   816,   819,   824,   831,   832,   845,   850,
     858,   874,   875,   888,   903,   908,   915,   921,   927,   933,
     943,   944,   956,   959,   962,   970,   975,   982,   988,   994,
    1000,  1009,  1012,  1022,  1052,  1062,  1075,  1087,  1093,  1101,
    1109,  1135,  1168,  1175,  1192,  1199,  1208,  1219,  1232,  1237,
    1242,  1247,  1253,  1262,  1267,  1274,  1275,  1276,  1283,  1291,
    1300,  1304,  1309,  1317,  1331,  1331,  1360,  1361,  1364,  1369,
    1376,  1390,  1391,  1395,  1403,  1411,  1417,  1423,  1431,  1437,
    1442,  1453,  1476,  1487,  1499,  1505,  1511,  1515,  1518,  1525,
    1535,  1536,  1540,  1547,  1557,  1567,  1578,  1591,  1607,  1633,
    1662,  1675,  1686,  1698,  1709,  1721,  1744,  1756,  1769,  1770,
    1777,  1797,  1805,  1822,  1823,  1830,  1829,  1838,  1842,  1849,
    1853,  1862,  1866,  1872,  1880,  1900,  1901,  1902,  1906,  1911,
    1917,  1917,  1924,  1929,  1941,  1950,  1972,  1994,  2019,  2030,
    2034,  2041,  2060,  2061,  2064,  2065,  2069,  2075,  2081,  2087,
    2097,  2107,  2121,  2135,  2145,  2155,  2169,  2183,  2189,  2201,
    2216,  2224,  2232,  2243,  2258,  2262,  2267,  2272,  2297,  2301,
    2309,  2313,  2317,  2324,  2332,  2341,  2345,  2350,  2359,  2364,
    2369,  2377,  2383,  2398,  2407,  2419,  2420,  2429,  2430,  2431,
    2439,  2439,  2448,  2453,  2458,  2463,  2464,  2465,  2466,  2471,
    2473,  2488,  2506,  2508,  2515,  2523,  2532,  2539,  2548,  2563,
    2577,  2595,  2599,  2607,  2612,  2617,  2624,  2635,  2649,  2650,
    2656,  2657,  2662,  2663,  2664,  2665,  2666,  2667,  2668,  2669,
    2670,  2671,  2672,  2673,  2674,  2675,  2676,  2677,  2678,  2685,
    2686,  2687,  2691,  2697,  2701,  2706,  2711,  2716,  2721,  2730,
    2731,  2735,  2739,  2740,  2741,  2742,  2743,  2747,  2748,  2749,
    2750,  2754,  2755,  2762,  2762,  2763,  2763,  2767,  2768,  2772,
    2773,  2777,  2778,  2779,  2785,  2789,  2799,  2800,  2809,  2809,
    2811,  2814,  2818,  2819,  2825,  2836,  2837,  2843,  2844,  2850,
    2851,  2858,  2859,  2865,  2866,  2877,  2883,  2889,  2890,  2896,
    2900,  2908,  2922,  2923,  2924,  2926,  2936,  2940,  2941,  2947,
    2956,  2965,  2966,  2972,  2973,  2979,  2980,  2986,  2987,  2993,
    2994,  3005,  3006,  3020,  3025,  3030,  3035,  3047,  3056,  3057,
    3063,  3064,  3069,  3073,  3074,  3078,  3086,  3093,  3094,  3107,
    3111,  3118,  3128,  3133,  3141,  3147,  3153,  3163,  3175,  3178,
    3184,  3185,  3185,  3186,  3188,  3201,  3206,  3212,  3226,  3227,
    3231,  3234,  3237,  3245,  3246,  3247,  3252,  3251,  3263,  3271,
    3277,  3289,  3290,  3291,  3292,  3295,  3298,  3307,  3321,  3340,
    3348,  3373,  3379,  3393,  3404,  3420,  3423,  3443,  3447,  3451,
    3455,  3463,  3469,  3478,  3483,  3489,  3498,  3503,  3510,  3518,
    3528,  3533,  3540,  3548,  3558,  3573,  3578,  3585,  3592,  3600,
    3608,  3615,  3624,  3636,  3640,  3647,  3678,  3679,  3683,  3688,
    3696,  3703,  3709,  3716,  3717,  3718,  3719,  3723,  3724,  3725,
    3729,  3733,  3741,  3742,  3748,  3755,  3762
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
  "TOK_typefromobject", "TOK_valuefromobject", "TOK_parobject",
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
  "'|'", "TOK_UNION", "\"..\"", "\"...\"", "TOK_modulevaluereference",
  "TOK_jer_base64", "TOK_jer_instruction", "TOK_jer_control",
  "\"concrete TypeDeclaration\"", "'{'", "'}'", "'('", "')'", "';'", "','",
  "'.'", "':'", "'['", "']'", "'!'", "'<'", "'@'", "$accept",
  "ParsedGrammar", "ModuleList", "ModuleDefinition", "$@1", "$@2",
  "optObjectIdentifier", "ObjectIdentifier", "ObjectIdentifierBody",
  "ObjectIdentifierElement", "optModuleDefinitionFlags",
  "ModuleDefinitionFlags", "ModuleDefinitionFlag", "optModuleBody",
  "ModuleBody", "AssignmentList", "Assignment", "optImports",
  "ImportsDefinition", "optImportsBundleSet", "ImportsBundleSet",
  "AssignedIdentifier", "ModuleValueReference", "SelectionOption",
  "ImportsBundle", "ImportsList", "ImportsElement", "optExports",
  "ExportsDefinition", "ExportsBody", "ExportsElement", "ValueSet",
  "ValueSetTypeAssignment", "DefinedType", "DataTypeReference",
  "ParameterArgumentList", "ParameterArgumentName", "ActualParameterList",
  "ActualParameter", "$@3", "optComponentTypeLists", "ComponentTypeLists",
  "optVersionNumber", "ComponentType", "AlternativeTypeLists",
  "AlternativeGroupTypes", "AlternativeType", "ObjectClass", "optUNIQUE",
  "FieldSpec", "ClassField", "ClassFieldTypeRef", "ClassFieldTypeRef0",
  "optWithSyntax", "WithSyntax", "$@4", "WithSyntaxList",
  "WithSyntaxToken", "ExtensionAndException", "ExceptionIdentification",
  "Type", "SelectionType", "TaggedType", "DefinedUntaggedType",
  "UntaggedType", "MaybeIndirectTaggedType", "NSTD_IndirectMarker",
  "ElementSelection", "MaybeIndirectTypeDeclaration", "TypeDeclaration",
  "ConcreteTypeDeclaration", "ConstructedType", "ComplexTypeReference",
  "ComplexTypeReferenceAmpList", "ComplexTypeReferenceElement",
  "PrimitiveFieldReference", "FieldName", "DefinedObjectClass",
  "ValueAssignment", "Value", "NonContainingValue", "$@5", "SimpleValue",
  "ValueActuals", "DefinedValue", "RestrictedCharacterStringValue",
  "Opaque", "OpaqueFirstToken", "BasicTypeId", "BasicTypeIdNotNull",
  "BasicTypeId_UniverationCompatible", "BuiltinType", "NamedBuiltinType",
  "BasicString", "UnionMark", "IntersectionMark", "optConstraint",
  "optManyConstraints", "optSizeOrConstraint", "Constraint",
  "ManyConstraints", "ConstraintSpec", "SubtypeConstraint",
  "ElementSetSpecs", "ElementSetSpec", "Unions", "Intersections",
  "IntersectionElements", "Elements", "SubtypeElements",
  "VSElementSetSpecs", "VSElementSetSpec", "VSUnions", "VSIntersections",
  "VSIntersectionElements", "VSElements", "VSSubtypeElements",
  "PermittedAlphabet", "SizeConstraint", "PatternConstraint", "ValueRange",
  "LowerEndValue", "UpperEndValue", "SingleValue", "TypedValue",
  "OpenTypeValueType", "WrittenType", "BitStringValue", "ContainedSubtype",
  "InnerTypeConstraints", "SingleTypeConstraint",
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

#define YYPACT_NINF (-625)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-472)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      14,  -625,  -625,   364,    27,   364,  -625,  -625,   364,  -625,
    -625,   -53,    47,    90,  -625,  -625,  -625,  -625,    66,  -625,
      73,   349,  -625,  -625,   221,   183,   190,   214,   215,   219,
     327,   349,  -625,   209,  -625,  -625,  -625,  -625,  -625,   311,
    -625,  -625,  -625,   315,    65,   313,  -625,   306,  -625,   247,
    -625,   129,  -625,   279,   287,  -625,   540,  2290,  -625,  -625,
    -625,   236,   300,   312,  -625,   303,   236,  -625,   -10,  -625,
     331,   333,  -625,   466,  -625,  -625,  -625,  -625,  -625,  -625,
    -625,  -625,  -625,  -625,  -625,  -625,  -625,  2290,  -625,  -625,
    -625,  -625,  -625,    60,   286,  -625,  -625,  -625,  -625,  -625,
     364,   236,   365,   374,   383,  -625,   178,   386,   186,   186,
    2101,   169,   528,  -625,  -625,  2373,   186,   124,  2101,   531,
     -97,  -625,  -625,  -625,  -625,   411,  -625,  -625,   145,  -625,
     186,  -625,  -625,    81,   298,   342,   420,   499,   457,  -625,
     460,   447,  -625,  -625,  -625,   485,   476,  -625,  -625,   510,
     487,  -625,   546,   522,  -625,  -625,   -54,   239,  -625,  -625,
    -625,  -625,   -21,  -625,   483,   493,  -625,  -625,   207,  -625,
    -625,  -625,  -625,  -625,  -625,  2373,  -625,  -625,  -625,  -625,
     808,   503,   491,   506,  -625,   624,  -625,  -625,  -625,   168,
    1803,  -625,  -625,   533,    81,   541,  -625,  -625,  -625,  -625,
    1907,   515,   575,   684,    84,   613,   530,  -625,   253,  -625,
      92,   290,   647,  -625,  -625,   493,   224,  1041,   592,  -625,
    -625,   224,   598,    80,  2101,   236,  -625,  -625,   493,   552,
     555,  1907,   557,   558,  -625,   566,   576,   577,   582,  -625,
      81,  -625,  1168,  -625,   553,   145,  -625,  -625,  -625,  -625,
    -625,  -625,  -625,  -625,   578,   579,  2205,  -625,   585,  -625,
    -625,   493,   589,   493,  -625,  -625,  -625,  -625,  -625,   493,
     493,  -625,   593,  -625,  -625,  -625,  -625,   186,   597,   711,
    -625,  -625,   764,   718,   269,  -625,   386,   155,  -625,   367,
    -625,   604,   609,  -625,  -625,   186,   611,   562,  -625,    81,
     619,   622,  -625,  -625,   623,  -625,  -625,  -625,  -625,    81,
     626,   627,   623,  -625,  -625,   379,  -625,  -625,   647,   647,
     628,   381,  -625,  -625,  -625,  -625,  -625,   145,   632,   618,
     631,  -625,  -625,   635,   639,   640,  -625,   398,  -625,   651,
    -625,   699,   655,   656,  -625,  -625,    11,    11,   145,   658,
     677,   756,   145,   758,   493,   145,  -625,   407,   786,   601,
    -625,   364,  1422,   664,  -625,   493,    18,  -625,  -625,   670,
     526,   536,  -625,   692,  -625,  -625,  -625,  -625,  -625,   108,
     111,   674,   676,  -625,  -625,  -625,   688,  -625,  -625,   689,
    -625,   813,   703,   813,   178,   828,  -625,  -625,  -625,  -625,
     435,   562,   236,  -625,   423,   647,  -625,   694,   722,  2205,
     706,  1295,  -625,   715,   717,   526,   536,  -625,   736,  -625,
     145,   852,   856,   922,  -625,  -625,   180,  -625,  1803,  -625,
    -625,  -625,  1803,  2373,  2205,  -625,   271,  -625,   145,  -625,
      11,   493,    11,    -1,    11,   377,   751,   751,    -1,    11,
     745,   541,   180,  -625,  1907,  1803,  1803,  2225,  2205,   623,
     727,   562,   562,   562,   728,   562,   562,  -625,   647,  -625,
     438,  -625,   733,  2009,  -625,   121,  2373,   493,  -625,  -625,
    2009,  -625,    92,   662,   823,   862,  -625,   647,   662,   186,
    -625,   100,  1803,  -625,  -625,  -625,  -625,    11,    11,   562,
    1676,   737,   814,  2205,  -625,  -625,  -625,  -625,  -625,   493,
     740,   204,   742,  1803,   747,  -625,  2009,   753,  -625,  -625,
    1676,  -625,  -625,  1676,  1676,   752,   769,   892,  1803,   754,
     754,   757,  -625,   186,   879,  -625,  -625,   186,   879,  -625,
    -625,   503,   761,   623,  -625,  -625,  -625,   231,   233,   562,
    1549,  -625,  1295,   767,  -625,   777,  1549,  1549,  1549,  -625,
    1803,  -625,   897,  -625,  -625,  -625,  -625,  -625,  -625,  1907,
     426,     9,  -625,  -625,   493,  -625,   642,  -625,  -625,    11,
     -59,  -625,    11,    11,  -625,  -625,   802,  -625,  -625,  -625,
     897,  -625,  -625,  -625,   773,  -625,   562,   623,   623,  -625,
     562,   623,   623,  -625,  -625,   647,   904,  -625,   783,   785,
    -625,  -625,   186,   905,  -625,  -625,  -625,  -625,  -625,   792,
     793,  -625,   794,   797,  -625,   905,  -625,   795,  -625,   799,
    -625,  -625,   623,  -625,  -625,   894,  -625,  -625,  -625,     2,
    -625,  -625,  -625,  -625,   364,  -625,  -625,   812,   806,   536,
    -625,  -625,  -625,   809,  -625,  -625,  -625,  -625,    26,   444,
    -625,   449,   879,  -625,   186,   757,  -625,  -625,   186,  -625,
    -625,  1907,   815,  1907,   816,   623,  -625,  -625,  -625,   818,
     536,  -625,  -625,  -625,  -625,   472,   820,   623,  -625,  -625,
    -625,  -625,    11,  -625,  -625,   824,  1803,   623,   623,  -625,
     825,   826,  2205,  2205,  2225,   827,   253,  -625,  -625,  -625,
    -625,   410,  1803,  1803,   180,  2205,   822,   478,  -625,  -625,
     493,   830,  -625,  1422,  -625,   647,   831,  -625,  -625,   754,
    -625,  -625,  -625,  -625,   879,  -625,   879,   481,   562,   497,
     562,  1295,  -625,   562,  -625,  -625,  -625,  -625,  -625,  -625,
    -625,   829,  -625,    33,  -625,    35,  -625,  -625,   897,  -625,
     647,  -625,   647,   189,  -625,  -625,  -625,   831,   647,  -625,
    -625,  -625,   761,   623,   761,   623,  -625,   623,   127,  2205,
    -625,   253,  -625,   509,  -625,  -625,  -625,  -625,  -625,  -625,
    -625,  -625,  -625,   127,   106,  -625,  -625,  -625,  -625,  -625,
     318,  -625,  -625,  -625
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   470,   471,     0,     0,     3,     4,     6,     2,     1,
       5,     9,     0,     0,    10,   474,    17,    12,     0,    13,
      15,    18,    11,    14,     0,     0,     0,     0,     0,     0,
       0,    19,    20,     0,    26,    24,    22,    25,    23,     0,
      21,    16,     7,    60,     0,     0,    28,    38,    61,     0,
      64,     0,    65,    67,    69,     8,    42,     0,    39,    63,
      62,     0,     0,     0,    41,     0,    43,    44,     0,    54,
      56,    58,   289,     0,   290,   291,   292,   293,   294,   302,
     295,   296,   297,   298,   299,   300,   301,    29,    30,    34,
      32,    33,    37,   456,   456,    66,    68,    70,    40,    45,
       0,     0,     0,     0,    36,    31,   456,     0,   456,   456,
       0,   463,     0,   171,   170,     0,   456,   467,     0,     0,
      46,    55,    57,    59,    35,     0,    83,    82,   456,   458,
     456,   459,   210,     0,   200,   201,     0,   197,     0,   262,
       0,     0,   273,   275,   276,     0,   280,   267,   271,     0,
     279,   260,     0,     0,   263,   266,   311,   311,   272,   274,
     270,   183,     0,    86,     0,   309,   182,   185,    74,   282,
     261,   278,   184,   283,   277,     0,    88,   465,   466,   464,
       0,     0,   200,   201,   174,   457,   469,   468,   460,     0,
       0,    50,    47,    51,    48,     0,   172,   457,   240,   241,
       0,     0,     0,     0,     0,     0,   281,   269,   456,   268,
       0,     0,     0,   265,   264,     0,   456,     0,     0,   312,
     313,   456,     0,   456,     0,     0,   176,   316,   310,    80,
      81,     0,     0,     0,   243,     0,     0,     0,     0,   475,
     476,   242,     0,    72,     0,   456,   382,   253,   383,   453,
     454,   455,   254,   255,   200,   201,     0,   233,   232,   234,
     230,   309,     0,   309,   373,   225,   227,   228,   237,   309,
     309,   223,     0,   377,   238,   235,   236,   456,   475,     0,
      53,    49,   456,   456,     0,   132,   474,   232,   104,     0,
      93,    96,    95,    98,    99,   456,   475,     0,   211,     0,
     470,   471,   216,   217,   204,   213,   215,   202,   212,     0,
     470,   471,   207,   203,   288,     0,   433,   435,     0,     0,
     163,     0,   119,   127,   126,   128,   178,   456,   451,     0,
     444,   445,   450,   447,   200,   201,   199,     0,   436,     0,
     364,     0,     0,   107,   108,   118,   427,   427,   456,   474,
       0,     0,   456,     0,     0,   456,   369,     0,     0,     0,
     321,   230,     0,   385,   372,   309,     0,   318,   320,   322,
     325,   327,   329,   331,   333,   337,   338,   343,   344,     0,
     335,     0,   387,   336,   342,   319,   403,   405,   404,   415,
     416,   472,     0,   472,   456,     0,    87,    90,    89,   317,
       0,     0,     0,   461,     0,     0,   462,   245,     0,     0,
     346,     0,   361,     0,   347,   351,   353,   355,   357,   359,
     456,     0,     0,     0,   232,   226,     0,   175,     0,   380,
     376,   379,     0,     0,     0,    52,   221,   218,   456,   135,
     427,   148,   427,   427,   427,   221,   130,   130,   427,   427,
     153,     0,     0,   239,     0,     0,     0,     0,     0,    77,
       0,     0,     0,     0,     0,     0,     0,   287,     0,   198,
       0,   440,     0,     0,   186,   456,     0,   309,   125,   124,
       0,   285,     0,     0,     0,     0,   284,     0,     0,   456,
     187,   456,     0,   429,   115,   428,   116,   427,   427,     0,
       0,     0,   408,     0,   363,   384,   365,   366,   345,     0,
       0,     0,     0,     0,   386,   314,     0,     0,   303,   304,
       0,   305,   306,     0,     0,   411,     0,     0,     0,     0,
       0,   474,   189,   456,   473,   188,   193,   456,   473,    85,
      84,     0,    75,    76,    92,    91,   244,   249,   250,     0,
       0,   362,     0,     0,    71,     0,     0,     0,     0,   173,
       0,   258,   231,   256,   259,   374,   375,   381,   229,     0,
       0,   427,   136,   146,   149,   144,     0,   143,   147,   427,
     130,   131,   427,   427,   141,   142,     0,   129,   154,   133,
     105,    94,   101,   100,    97,   103,     0,   206,   208,   214,
       0,   205,   209,   434,   286,     0,     0,   164,     0,     0,
     165,   166,   456,   111,   120,   181,   177,   452,   446,     0,
       0,   437,     0,     0,   117,   111,   109,     0,   430,     0,
     114,   113,   341,   326,   406,     0,   409,   390,   388,     0,
     389,   391,   392,   417,     0,   334,   339,     0,   323,   328,
     330,   332,   412,   413,   371,   367,   370,   340,     0,     0,
     421,     0,   178,   178,   456,     0,   190,   178,   456,   194,
      73,     0,     0,     0,     0,   246,   352,   350,   360,   348,
     354,   356,   358,   224,   257,     0,   222,   150,   145,   219,
     220,   138,   427,   140,   137,     0,     0,    78,    79,   441,
       0,     0,     0,     0,     0,     0,   456,   449,   448,   439,
     438,   456,     0,     0,     0,     0,     0,     0,   395,   476,
     307,     0,   315,     0,   414,     0,   423,   425,   420,     0,
     419,   180,   179,   192,   457,   196,   457,     0,     0,     0,
       0,     0,   152,     0,   139,   155,   102,   442,   443,   168,
     167,     0,   112,     0,   122,     0,   431,   432,   407,   410,
       0,   393,     0,   398,   308,   418,   324,   424,     0,   422,
     191,   195,   251,   247,   252,   248,   349,   151,     0,     0,
     121,   456,   110,     0,   396,   401,   402,   400,   397,   399,
     426,   159,   160,     0,     0,   157,   161,   169,   123,   394,
       0,   156,   158,   162
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -625,  -625,   956,   115,  -625,  -625,  -625,   844,  -625,   947,
    -625,  -625,   936,  -625,  -625,  -625,   881,  -625,  -625,  -625,
    -625,  -625,  -625,  -625,   908,  -625,   869,  -625,  -625,  -625,
     910,   434,  -625,   -85,  -625,   858,   755,  -230,   527,  -625,
     759,   273,   357,   494,  -625,  -625,  -464,   594,  -432,  -625,
     535,   704,  -625,  -625,  -625,  -625,   196,  -624,  -211,  -428,
     520,   -56,  -625,  -106,   -79,  -193,  -625,  -381,  -177,   514,
    -625,    62,   780,   262,   529,  -226,   710,   713,  -625,  -188,
     110,  -625,  -180,   -81,   258,  -625,  -445,  -625,  -625,   260,
    -625,  -625,    63,    22,   583,  -402,  -625,  -204,   837,  -148,
    -122,  -625,  -625,  -625,  -359,  -625,   477,   480,  -482,  -195,
    -625,  -409,  -625,   443,   450,  -494,  -625,  -625,   513,  -625,
    -625,  -625,  -625,   479,   126,   265,   321,  -625,  -625,  -625,
    -625,  -625,  -625,  -625,   244,   246,  -625,  -625,  -625,  -625,
    -625,  -625,  -625,  -625,  -625,  -625,   482,   280,   285,   356,
    -625,  -625,   543,  -625,   532,  -625,   408,  -625,  -625,   534,
      67,  -625,   -11,     8,  -625,  -625,  -625,   -40,   621,   -12,
    -620,  -591
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    43,    13,    14,    18,    19,
      30,    31,    32,    45,    46,    87,    88,    57,    58,    65,
      66,   193,   194,   280,    67,    68,    69,    47,    48,    51,
      52,   243,    89,   261,    90,   162,   163,   289,   290,   452,
     342,   343,   706,   344,   321,   753,   322,   126,   582,   284,
     285,   440,   441,   587,   588,   778,   794,   795,   323,   607,
     112,   113,   114,   363,   292,   325,   476,   532,   477,   165,
     166,   263,   168,   304,   305,   306,   443,   444,    91,   264,
     265,   426,   266,   201,   267,   268,   562,   563,   169,   170,
     171,   172,   270,   174,   520,   523,   763,   226,   218,   227,
     228,   366,   367,   368,   369,   370,   371,   372,   373,   412,
     413,   414,   415,   416,   417,   418,   419,   375,   376,   377,
     378,   379,   655,   380,   271,   381,   382,   274,   383,   384,
     638,   640,   641,   642,   717,   718,   788,   789,   385,   386,
     714,   387,   527,   388,   389,   390,   659,   660,   726,   494,
     495,   315,   316,   337,   338,   470,   471,   329,   330,   331,
     275,   276,   115,   277,   117,   180,   188,     7,   533,   278,
     240,   241
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   400,   553,   512,    53,   345,    20,   590,   219,   219,
     345,   614,   536,    15,   557,   583,    70,    93,   633,   719,
     293,    53,   374,   347,   191,   161,    70,     9,   347,    12,
     161,   164,    54,   161,     1,     2,   184,    15,   780,   164,
     782,   215,   651,   492,    71,    94,   581,    93,   720,    54,
     100,   293,   617,   492,    71,   492,   676,   427,    15,   429,
     120,    70,    16,   106,   682,   430,   431,   340,   425,   217,
     176,   107,   216,    12,   217,    94,    15,    15,   176,    92,
     399,    16,   493,   394,   262,     1,     2,   232,   647,    71,
     161,   107,   493,    49,   493,    15,   233,   129,   131,   198,
     199,   116,   116,    15,   625,   185,   223,   249,   250,    92,
     224,   286,   791,   281,   116,   161,   130,   130,   175,   197,
      10,   101,   716,    10,   130,   613,   175,     3,   302,   303,
     792,   576,   286,   791,   479,    21,   116,   217,   130,   161,
     719,   341,   719,   677,   291,   164,   161,   515,   692,   302,
     303,   792,   324,   666,   516,   498,   107,   669,   725,   407,
     346,   514,   307,   313,   781,   346,   491,   374,   239,   720,
     802,   720,   167,   173,    17,   291,   802,   167,   173,   186,
     167,   173,   108,   109,   176,   397,   110,   561,   296,   107,
     187,    15,   317,    22,   111,    50,   327,   326,   333,   177,
     339,    24,   108,   109,   348,   326,   504,   200,   295,   348,
     326,   314,   328,   398,   111,   785,   116,   125,   460,   296,
     320,   551,   108,   109,   116,   229,   230,   525,   464,   116,
    -368,   116,   175,   801,   111,   286,    33,   167,   173,   295,
     793,   320,   754,   108,   109,   526,   568,    15,  -368,   198,
     199,   198,   199,   116,    34,   111,     1,     2,   178,    60,
      61,   793,   167,   173,   286,   341,   433,   108,   109,   758,
     595,   478,   786,   616,   293,   179,   787,   332,   557,   111,
     345,   731,    37,  -260,   457,   130,   167,   173,  -260,    35,
     116,   116,   497,   167,   173,   245,   624,   107,   347,   224,
     108,   109,   132,   130,   628,   374,   469,   472,   108,   109,
     334,   335,   111,    36,   571,   636,   326,   798,    38,   574,
     111,   511,   262,   580,   791,   374,   262,   364,   374,   374,
      39,   643,   776,   231,   215,   116,   644,   326,    41,   685,
     302,   303,   792,    42,   320,   507,   108,   109,   161,   262,
     262,  -106,   364,   770,   567,   771,   116,   671,   111,   673,
     116,   637,   544,   116,   766,   221,    55,   217,   -27,   161,
      25,    44,   161,   320,    56,   108,   109,    59,   594,   534,
      26,   538,   307,   313,     1,     2,   627,   111,   161,   293,
     545,   161,   547,   548,   609,   161,   450,   569,   291,   217,
     451,   609,   116,   570,    27,    62,    28,   262,   108,   109,
     547,   548,   118,    63,   564,    29,   506,   608,    15,   324,
     111,   286,   262,   399,   608,  -470,   399,    96,   116,  -470,
     202,   161,   399,    98,    15,   346,   546,   609,   238,    97,
     564,   737,   296,   739,   307,   313,   116,   686,   302,   303,
     269,   341,   793,   803,   262,   272,   317,   102,   294,   103,
     608,   239,   295,   327,   326,   312,   672,   674,   239,  -471,
     333,   239,   364,  -471,   203,   339,   239,   365,   326,   348,
     326,   612,   579,   116,   161,   732,   733,   104,   612,   294,
     735,   293,   122,   293,   453,   167,   173,   130,   454,   116,
     345,   123,   365,   569,   239,   217,   467,   124,   474,   570,
     468,   273,   475,   291,   749,   750,   167,   173,   347,   167,
     173,   364,   663,   128,   612,   486,   667,   759,   374,   487,
     320,   181,   108,   109,   190,   167,   173,   195,   167,   173,
     611,   664,   167,   173,   111,   668,   204,   611,   205,   332,
     620,    15,   796,   206,   565,   623,   207,   296,   566,   459,
       1,     2,   542,   282,   283,   604,   454,   796,   796,   605,
     209,   728,   764,   208,   796,   729,   730,   295,   167,   173,
     729,   592,   593,   611,   302,   303,   161,   298,   161,   299,
     262,   797,   211,   472,   239,   300,   301,   302,   303,   742,
      64,   704,   210,   454,   721,   761,   262,   262,   772,   762,
     364,   213,   454,   212,   119,   291,   225,   291,   214,   161,
     130,   217,   365,   202,   774,   751,   127,   239,   454,   242,
     364,   167,   173,   364,   364,   244,   799,   364,   203,   646,
     762,   509,   510,   518,   519,   279,   727,   297,   196,   318,
     324,   521,   522,   734,   657,   346,   319,   736,    15,   296,
     364,   296,   364,   543,   689,   690,   364,   364,   364,   220,
     220,   365,   130,    15,   391,   234,   130,   249,   250,   295,
     393,   295,   236,   237,  -240,   312,   683,  -241,   269,   401,
     420,   402,   269,   272,   327,   326,   308,   272,   309,   348,
     326,   403,   564,   496,   310,   311,   302,   303,   404,   405,
     422,   423,   294,   727,   116,   269,   269,   406,  -378,   116,
     272,   272,   428,   597,   598,   324,   432,   601,   602,   107,
     434,   610,   435,   167,   173,   167,   173,   455,   610,   445,
     437,   619,   456,   395,   458,   481,   622,   312,   239,   273,
     239,   461,   269,   273,   462,   463,   790,   629,   465,   466,
     365,   632,   482,   483,   473,   421,   167,   173,   480,   327,
     326,   484,   485,   269,   610,   107,   273,   273,   272,   488,
     365,   489,   490,   365,   365,   436,   437,   491,   269,   116,
     499,   500,   501,   272,   503,   508,   573,   513,   575,   577,
     578,   517,   442,   447,   584,   585,   524,   528,   438,  -377,
     365,   675,   365,   273,   529,   530,   365,   365,   365,    15,
     269,   234,   746,   235,   531,   272,   549,   294,   236,   237,
     535,   541,   687,   364,   273,   298,   550,   552,   756,   757,
     108,   109,   554,   300,   301,   302,   303,   439,   555,   273,
     558,   364,   111,   630,   631,   560,   581,   586,   697,   596,
     600,   606,   698,   634,   701,   635,   639,    15,   298,   546,
     299,   645,   502,   648,   308,   505,   300,   301,   302,   303,
    -376,   273,   310,   311,   302,   303,   108,   109,   653,   652,
     665,  -134,   658,  -239,   662,  -134,   678,   679,   111,   695,
     246,   247,   248,    15,   684,   234,   696,   249,   250,   251,
     252,   253,   236,   237,   540,    15,   702,   234,   703,   700,
     705,   707,   708,   709,   236,   237,   710,   688,   712,   294,
     715,   294,   713,    15,   308,   691,   309,   723,   693,   694,
     559,   722,   310,   311,   302,   303,   724,   738,   740,   741,
     745,   257,   743,   760,   747,   748,   269,   765,   572,     8,
     752,   272,   779,   768,   192,    23,   654,    40,   105,   424,
     121,    95,   269,   269,    99,   670,   189,   272,   272,   396,
     392,   591,   711,   365,   755,   626,   589,   446,   539,   800,
     615,   336,   599,   448,   222,   259,   449,   649,   556,   680,
     773,   365,   775,   650,   783,   777,   656,   681,   784,   769,
     767,   603,   661,   699,   537,     0,   618,   273,   260,   621,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,   273,   273,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   744,   246,
     247,   248,   349,   132,   234,   133,   249,   250,   251,   252,
     253,   254,   255,     0,     0,     0,   136,     0,     0,   350,
     137,     0,     0,     0,   138,    72,   139,     0,   140,   141,
       0,     0,     0,   351,   352,     0,     0,   142,   143,   144,
       0,   145,   353,     0,     0,   146,     0,     0,     0,   147,
     257,   354,   148,    74,    75,    76,     0,     0,     0,     0,
     355,   149,     0,   150,    77,     0,   356,     0,   258,    78,
     152,    79,   153,     0,     0,   357,     0,     0,     0,    80,
       0,   154,   155,   156,   157,   358,   215,     0,     0,    81,
       0,    82,   158,   159,   259,     0,     0,     0,    83,   160,
      84,    85,    86,   359,     0,     0,     0,     0,     0,     0,
       0,   360,     0,     0,     0,     0,     0,   361,     0,   362,
       0,     0,     0,     0,     0,   111,   246,   247,   248,   349,
     132,   234,   133,   249,   250,   251,   252,   253,   254,   255,
       0,     0,     0,   136,     0,     0,   408,   137,     0,     0,
       0,   138,    72,   139,     0,   140,   141,     0,     0,     0,
       0,   409,     0,     0,   142,   143,   144,     0,   145,     0,
       0,     0,   146,     0,     0,     0,   147,   257,   354,   148,
      74,    75,    76,     0,     0,     0,     0,   355,   149,     0,
     150,    77,     0,   356,     0,   258,    78,   152,    79,   153,
       0,     0,   357,     0,     0,     0,    80,     0,   154,   155,
     156,   157,   358,   215,     0,     0,    81,     0,    82,   158,
     159,   259,     0,     0,     0,    83,   160,    84,    85,    86,
     359,     0,     0,     0,     0,     0,     0,     0,   410,     0,
       0,     0,     0,     0,   260,     0,   411,     0,     0,     0,
       0,     0,   111,   246,   247,   248,   349,   132,   234,   133,
     249,   250,   251,   252,   253,   254,   255,     0,     0,     0,
     136,     0,     0,   408,   137,     0,     0,     0,   138,    72,
     139,     0,   140,   141,     0,     0,     0,     0,   409,     0,
       0,   142,   143,   144,     0,   145,     0,     0,     0,   146,
       0,     0,     0,   147,   257,   354,   148,    74,    75,    76,
       0,     0,     0,     0,   355,   149,     0,   150,    77,     0,
     356,     0,   258,    78,   152,    79,   153,     0,     0,   357,
       0,     0,     0,    80,     0,   154,   155,   156,   157,   358,
     215,     0,     0,    81,     0,    82,   158,   159,   259,     0,
       0,     0,    83,   160,    84,    85,    86,   359,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,   260,     0,   411,     0,     0,     0,     0,     0,   111,
     246,   247,   248,   349,   132,   234,   133,   249,   250,   251,
     252,   253,   254,   255,     0,     0,     0,   136,     0,     0,
     350,   137,     0,     0,     0,   138,    72,   139,     0,   140,
     141,     0,     0,     0,     0,     0,     0,     0,   142,   143,
     144,     0,   145,     0,     0,     0,   146,     0,     0,     0,
     147,   257,   354,   148,    74,    75,    76,     0,     0,     0,
       0,   355,   149,     0,   150,    77,     0,   356,     0,   258,
      78,   152,    79,   153,     0,     0,   357,     0,     0,     0,
      80,     0,   154,   155,   156,   157,   358,   215,     0,     0,
      81,     0,    82,   158,   159,   259,     0,     0,     0,    83,
     160,    84,    85,    86,   359,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,     0,   260,     0,
     362,     0,     0,     0,     0,     0,   111,   246,   247,   248,
     349,   132,   234,   133,   249,   250,   251,   252,   253,   254,
     255,     0,     0,     0,   136,     0,     0,     0,   137,     0,
       0,     0,   138,    72,   139,     0,   140,   141,     0,     0,
       0,     0,   409,     0,     0,   142,   143,   144,     0,   145,
       0,     0,     0,   146,     0,     0,     0,   147,   257,   354,
     148,    74,    75,    76,     0,     0,     0,     0,   355,   149,
       0,   150,    77,     0,   356,     0,   258,    78,   152,    79,
     153,     0,     0,   357,     0,     0,     0,    80,     0,   154,
     155,   156,   157,   358,   215,     0,     0,    81,     0,    82,
     158,   159,   259,     0,     0,     0,    83,   160,    84,    85,
      86,   359,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,   260,     0,   411,     0,     0,
       0,     0,     0,   111,   246,   247,   248,   349,   132,   234,
     133,   249,   250,   251,   252,   253,   254,   255,     0,     0,
       0,   136,     0,     0,     0,   137,     0,     0,     0,   138,
      72,   139,     0,   140,   141,     0,     0,     0,     0,     0,
       0,     0,   142,   143,   144,     0,   145,     0,     0,     0,
     146,     0,     0,     0,   147,   257,   354,   148,    74,    75,
      76,     0,     0,     0,     0,   355,   149,     0,   150,    77,
       0,   356,     0,   258,    78,   152,    79,   153,     0,     0,
     357,     0,     0,     0,    80,     0,   154,   155,   156,   157,
     358,   215,     0,     0,    81,     0,    82,   158,   159,   259,
       0,     0,     0,    83,   160,    84,    85,    86,   359,     0,
       0,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,   260,     0,   362,     0,     0,     0,     0,     0,
     111,   246,   247,   248,    15,   132,   234,   133,   249,   250,
     251,   252,   253,   254,   255,     0,     0,     0,   136,     0,
       0,     0,   137,     0,     0,     0,   138,    72,   139,     0,
     140,   141,     0,     0,     0,     0,   256,     0,     0,   142,
     143,   144,     0,   145,     0,     0,     0,   146,     0,     0,
       0,   147,   257,     0,   148,    74,    75,    76,     0,     0,
       0,     0,     0,   149,     0,   150,    77,     0,     0,     0,
     258,    78,   152,    79,   153,     0,     0,     0,     0,     0,
       0,    80,     0,   154,   155,   156,   157,     0,     0,     0,
       0,    81,     0,    82,   158,   159,   259,     0,     0,     0,
      83,   160,    84,    85,    86,   246,   247,   248,   286,   132,
     234,   133,   249,   250,   251,   252,   253,   254,   255,   260,
       0,     0,   136,     0,     0,     0,   137,   111,     0,     0,
     138,    72,   139,     0,   140,   141,     0,     0,     0,     0,
       0,     0,     0,   142,   143,   144,     0,   145,     0,     0,
       0,   146,     0,     0,     0,   147,   257,     0,   148,    74,
      75,    76,     0,     0,     0,     0,     0,   149,     0,   150,
      77,     0,     0,     0,   287,    78,   152,    79,   153,     0,
       0,     0,     0,     0,     0,    80,     0,   154,   155,   156,
     157,     0,     0,     0,     0,    81,     0,    82,   158,   159,
     259,     0,     0,     0,    83,   160,    84,    85,    86,     0,
     286,   132,   234,   133,   249,   250,     0,     0,     0,   254,
     255,     0,     0,   288,   136,     0,     0,     0,   137,     0,
       0,   111,   138,    72,   139,     0,   140,   141,     0,     0,
       0,     0,     0,     0,     0,   142,   143,   144,     0,   145,
       0,     0,     0,   146,     0,     0,     0,   147,     0,     0,
     148,    74,    75,    76,     0,     0,     0,     0,     0,   149,
       0,   150,    77,     0,     0,     0,   151,    78,   152,    79,
     153,     0,     0,     0,     0,     0,     0,    80,     0,   154,
     155,   156,   157,     0,     0,     0,     0,    81,     0,    82,
     158,   159,     0,   132,     0,   133,    83,   160,    84,    85,
      86,   134,   135,     0,     0,     0,   136,     0,     0,     0,
     137,     0,     0,     0,   138,    72,   139,     0,   140,   141,
       0,     0,     0,   111,     0,     0,     0,   142,   143,   144,
       0,   145,     0,     0,     0,   146,     0,     0,     0,   147,
       0,     0,   148,    74,    75,    76,     0,     0,     0,     0,
       0,   149,     0,   150,    77,     0,     0,     0,   151,    78,
     152,    79,   153,     0,     0,     0,     0,     0,     0,    80,
       0,   154,   155,   156,   157,     0,     0,     0,     0,    81,
       0,    82,   158,   159,     0,     0,     0,     0,    83,   160,
      84,    85,    86,   246,   247,   248,    15,     0,   234,     0,
     249,   250,   251,   252,   253,   236,   237,     0,     0,     0,
       0,     0,     0,     0,     0,   111,   244,   132,     0,   133,
       0,     0,     0,     0,     0,   182,   183,     0,   256,     0,
     136,     0,     0,     0,   137,     0,     0,     0,   138,    72,
     139,     0,   140,   141,   257,     0,     0,     0,     0,     0,
       0,   142,   143,   144,     0,   145,     0,     0,     0,   146,
       0,     0,   424,   147,     0,     0,   148,    74,    75,    76,
       0,     0,     0,     0,     0,   149,     0,   150,    77,     0,
       0,    15,   151,    78,   152,    79,   153,     0,   259,     0,
       1,     2,     0,    80,     0,   154,   155,   156,   157,     0,
       0,     0,     0,    81,    72,    82,   158,   159,     0,     0,
       0,   260,    83,   160,    84,    85,    86,     0,     0,     0,
       0,     0,    73,     0,     0,     0,     0,     0,     0,     0,
       0,     0,    74,    75,    76,     0,     0,     0,     0,     0,
       0,     0,     0,    77,     0,     0,     0,     0,    78,     0,
      79,     0,     0,     0,     0,     0,     0,     0,    80,     0,
       0,     0,     0,     0,     0,   132,     0,   133,    81,     0,
      82,     0,     0,   182,   183,     0,     0,    83,   136,    84,
      85,    86,   137,     0,     0,     0,   138,    72,   139,     0,
     140,   141,     0,     0,     0,     0,     0,     0,     0,   142,
     143,   144,     0,   145,     0,     0,     0,   146,     0,     0,
       0,   147,     0,     0,   148,    74,    75,    76,     0,     0,
       0,     0,     0,   149,     0,   150,    77,     0,     0,     0,
     151,    78,   152,    79,   153,     0,     0,     0,     0,     0,
       0,    80,     0,   154,   155,   156,   157,     0,     0,     0,
       0,    81,     0,    82,   158,   159,     0,     0,     0,     0,
      83,   160,    84,    85,    86
};

static const yytype_int16 yycheck[] =
{
      12,   231,   411,   362,    44,   216,    18,   452,   156,   157,
     221,   475,   393,    11,   416,   447,    56,    57,   500,   639,
     200,    61,   217,   216,   121,   110,    66,     0,   221,   126,
     115,   110,    44,   118,    20,    21,   115,    11,     5,   118,
       5,    95,   524,    44,    56,    57,   105,    87,   639,    61,
      60,   231,   480,    44,    66,    44,   550,   261,    11,   263,
     100,   101,    15,     3,   558,   269,   270,   215,   256,   128,
     110,    11,   126,   126,   128,    87,    11,    11,   118,    57,
     228,    15,    83,     3,   190,    20,    21,   168,   516,   101,
     175,    11,    83,    28,    83,    11,   175,   108,   109,    18,
      19,    93,    94,    11,     4,   116,   127,    15,    16,    87,
     131,    11,     6,   194,   106,   200,   108,   109,   110,   130,
       5,   131,   120,     8,   116,     4,   118,   113,    22,    23,
      24,   132,    11,     6,   327,    45,   128,   128,   130,   224,
     760,    41,   762,   552,   200,   224,   231,   129,   580,    22,
      23,    24,   208,   534,   136,   348,    11,   538,   132,   240,
     216,   365,   202,   203,   131,   221,   131,   362,   180,   760,
     794,   762,   110,   110,   127,   231,   800,   115,   115,    55,
     118,   118,   122,   123,   224,   225,   126,     7,   200,    11,
      66,    11,   204,   127,   134,   130,   208,   208,   210,    30,
     212,   128,   122,   123,   216,   216,   354,   126,   200,   221,
     221,   127,   120,   225,   134,    26,   208,    39,   299,   231,
     120,   409,   122,   123,   216,    18,    19,   119,   309,   221,
     119,   223,   224,   127,   134,    11,    15,   175,   175,   231,
     134,   120,   706,   122,   123,   137,   434,    11,   137,    18,
      19,    18,    19,   245,    71,   134,    20,    21,    89,   130,
     131,   134,   200,   200,    11,    41,   277,   122,   123,   714,
     458,   327,    83,   477,   454,   106,    87,   210,   680,   134,
     491,   662,    67,   128,   295,   277,   224,   224,   133,    99,
     282,   283,   348,   231,   231,   127,   489,    11,   491,   131,
     122,   123,    12,   295,   492,   500,   318,   319,   122,   123,
      20,    21,   134,    99,   436,   503,   327,   781,    99,   441,
     134,   361,   428,   445,     6,   520,   432,   217,   523,   524,
       3,   127,   741,   126,    95,   327,   132,   348,   129,   569,
      22,    23,    24,    32,   120,   357,   122,   123,   433,   455,
     456,   127,   242,   734,   433,   736,   348,   126,   134,   126,
     352,   509,   402,   355,   723,   126,    53,   128,    53,   454,
      21,    56,   457,   120,    68,   122,   123,   130,   457,   391,
      31,   393,   422,   423,    20,    21,   492,   134,   473,   569,
     402,   476,   404,   405,   473,   480,   127,   126,   454,   128,
     131,   480,   394,   132,    55,   126,    57,   513,   122,   123,
     422,   423,   126,   126,   426,    66,     9,   473,    11,   475,
     134,    11,   528,   571,   480,   127,   574,   127,   420,   131,
     132,   516,   580,   130,    11,   491,    13,   516,   180,   127,
     452,   671,   454,   673,   484,   485,   438,    21,    22,    23,
     190,    41,   134,   135,   560,   190,   468,   126,   200,   126,
     516,   473,   454,   475,   475,   203,   547,   548,   480,   127,
     482,   483,   362,   131,   132,   487,   488,   217,   489,   491,
     491,   473,   105,   475,   569,   662,   663,    21,   480,   231,
     667,   671,   127,   673,   127,   433,   433,   489,   131,   491,
     711,   127,   242,   126,   516,   128,   127,   124,   127,   132,
     131,   190,   131,   569,   702,   703,   454,   454,   711,   457,
     457,   411,   533,   137,   516,   127,   537,   715,   723,   131,
     120,     3,   122,   123,     3,   473,   473,   126,   476,   476,
     473,   533,   480,   480,   134,   537,   126,   480,    49,   482,
     483,    11,   778,    96,   428,   488,    96,   569,   432,   297,
      20,    21,   127,    22,    23,   127,   131,   793,   794,   131,
      85,   127,   720,   126,   800,   131,   127,   569,   516,   516,
     131,   455,   456,   516,    22,    23,   671,    12,   673,    14,
     696,   779,    82,   605,   606,    20,    21,    22,    23,   127,
      60,   612,   126,   131,   644,   127,   712,   713,   127,   131,
     500,    65,   131,   126,    94,   671,   133,   673,    96,   704,
     612,   128,   362,   132,   127,   704,   106,   639,   131,   126,
     520,   569,   569,   523,   524,    11,   127,   527,   132,   513,
     131,    40,    41,   117,   118,   112,   658,   132,   128,    36,
     706,   115,   116,   664,   528,   711,   126,   668,    11,   671,
     550,   673,   552,   401,    22,    23,   556,   557,   558,   156,
     157,   411,   664,    11,    82,    13,   668,    15,    16,   671,
      82,   673,    20,    21,   132,   423,   560,   132,   428,   132,
     137,   133,   432,   428,   706,   706,    12,   432,    14,   711,
     711,   135,   714,   347,    20,    21,    22,    23,   132,   132,
     132,   132,   454,   725,   706,   455,   456,   135,   133,   711,
     455,   456,   133,   461,   462,   781,   133,   465,   466,    11,
     133,   473,    21,   671,   671,   673,   673,   133,   480,    21,
      22,   483,   133,   223,   133,   127,   488,   485,   760,   428,
     762,   132,   492,   432,   132,   132,   768,   492,   132,   132,
     500,   499,   131,   128,   136,   245,   704,   704,   136,   781,
     781,   132,   132,   513,   516,    11,   455,   456,   513,   128,
     520,    82,   127,   523,   524,    21,    22,   131,   528,   781,
     132,   114,    36,   528,    36,     9,   440,   133,   442,   443,
     444,   131,   282,   283,   448,   449,   114,   133,    44,   133,
     550,   549,   552,   492,   126,   126,   556,   557,   558,    11,
     560,    13,   696,    15,    11,   560,   132,   569,    20,    21,
     127,     3,   570,   723,   513,    12,   114,   131,   712,   713,
     122,   123,   127,    20,    21,    22,    23,    83,   131,   528,
     114,   741,   134,   497,   498,     3,   105,   112,   596,   132,
     132,   128,   600,   126,   606,    51,   126,    11,    12,    13,
      14,   129,   352,   120,    12,   355,    20,    21,    22,    23,
     133,   560,    20,    21,    22,    23,   122,   123,   119,   137,
      11,   127,   138,   132,   137,   131,   129,   120,   134,    97,
       8,     9,    10,    11,     7,    13,   133,    15,    16,    17,
      18,    19,    20,    21,   394,    11,   133,    13,   133,    15,
      15,   129,   129,   129,    20,    21,   129,   571,   133,   671,
      36,   673,   133,    11,    12,   579,    14,   131,   582,   583,
     420,   129,    20,    21,    22,    23,   137,   132,   132,   131,
     126,    59,   132,   131,   129,   129,   696,   127,   438,     3,
     133,   696,   133,   132,   120,    18,    74,    31,    87,    77,
     101,    61,   712,   713,    66,   541,   118,   712,   713,   224,
     221,   454,   625,   723,   711,   491,   451,   283,   394,   793,
     476,   211,   463,   283,   157,   103,   283,   520,   415,   556,
     738,   741,   740,   523,   760,   743,   527,   557,   762,   729,
     725,   468,   530,   605,   393,    -1,   482,   696,   126,   487,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,   712,   713,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   692,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    -1,    -1,    -1,    25,    -1,    -1,    28,
      29,    -1,    -1,    -1,    33,    34,    35,    -1,    37,    38,
      -1,    -1,    -1,    42,    43,    -1,    -1,    46,    47,    48,
      -1,    50,    51,    -1,    -1,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    -1,    -1,    -1,    -1,
      69,    70,    -1,    72,    73,    -1,    75,    -1,    77,    78,
      79,    80,    81,    -1,    -1,    84,    -1,    -1,    -1,    88,
      -1,    90,    91,    92,    93,    94,    95,    -1,    -1,    98,
      -1,   100,   101,   102,   103,    -1,    -1,    -1,   107,   108,
     109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   120,    -1,    -1,    -1,    -1,    -1,   126,    -1,   128,
      -1,    -1,    -1,    -1,    -1,   134,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      -1,    -1,    -1,    25,    -1,    -1,    28,    29,    -1,    -1,
      -1,    33,    34,    35,    -1,    37,    38,    -1,    -1,    -1,
      -1,    43,    -1,    -1,    46,    47,    48,    -1,    50,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    -1,    -1,    -1,    -1,    69,    70,    -1,
      72,    73,    -1,    75,    -1,    77,    78,    79,    80,    81,
      -1,    -1,    84,    -1,    -1,    -1,    88,    -1,    90,    91,
      92,    93,    94,    95,    -1,    -1,    98,    -1,   100,   101,
     102,   103,    -1,    -1,    -1,   107,   108,   109,   110,   111,
     112,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   120,    -1,
      -1,    -1,    -1,    -1,   126,    -1,   128,    -1,    -1,    -1,
      -1,    -1,   134,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    -1,    -1,    -1,
      25,    -1,    -1,    28,    29,    -1,    -1,    -1,    33,    34,
      35,    -1,    37,    38,    -1,    -1,    -1,    -1,    43,    -1,
      -1,    46,    47,    48,    -1,    50,    -1,    -1,    -1,    54,
      -1,    -1,    -1,    58,    59,    60,    61,    62,    63,    64,
      -1,    -1,    -1,    -1,    69,    70,    -1,    72,    73,    -1,
      75,    -1,    77,    78,    79,    80,    81,    -1,    -1,    84,
      -1,    -1,    -1,    88,    -1,    90,    91,    92,    93,    94,
      95,    -1,    -1,    98,    -1,   100,   101,   102,   103,    -1,
      -1,    -1,   107,   108,   109,   110,   111,   112,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   126,    -1,   128,    -1,    -1,    -1,    -1,    -1,   134,
       8,     9,    10,    11,    12,    13,    14,    15,    16,    17,
      18,    19,    20,    21,    -1,    -1,    -1,    25,    -1,    -1,
      28,    29,    -1,    -1,    -1,    33,    34,    35,    -1,    37,
      38,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    46,    47,
      48,    -1,    50,    -1,    -1,    -1,    54,    -1,    -1,    -1,
      58,    59,    60,    61,    62,    63,    64,    -1,    -1,    -1,
      -1,    69,    70,    -1,    72,    73,    -1,    75,    -1,    77,
      78,    79,    80,    81,    -1,    -1,    84,    -1,    -1,    -1,
      88,    -1,    90,    91,    92,    93,    94,    95,    -1,    -1,
      98,    -1,   100,   101,   102,   103,    -1,    -1,    -1,   107,
     108,   109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,   126,    -1,
     128,    -1,    -1,    -1,    -1,    -1,   134,     8,     9,    10,
      11,    12,    13,    14,    15,    16,    17,    18,    19,    20,
      21,    -1,    -1,    -1,    25,    -1,    -1,    -1,    29,    -1,
      -1,    -1,    33,    34,    35,    -1,    37,    38,    -1,    -1,
      -1,    -1,    43,    -1,    -1,    46,    47,    48,    -1,    50,
      -1,    -1,    -1,    54,    -1,    -1,    -1,    58,    59,    60,
      61,    62,    63,    64,    -1,    -1,    -1,    -1,    69,    70,
      -1,    72,    73,    -1,    75,    -1,    77,    78,    79,    80,
      81,    -1,    -1,    84,    -1,    -1,    -1,    88,    -1,    90,
      91,    92,    93,    94,    95,    -1,    -1,    98,    -1,   100,
     101,   102,   103,    -1,    -1,    -1,   107,   108,   109,   110,
     111,   112,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   126,    -1,   128,    -1,    -1,
      -1,    -1,    -1,   134,     8,     9,    10,    11,    12,    13,
      14,    15,    16,    17,    18,    19,    20,    21,    -1,    -1,
      -1,    25,    -1,    -1,    -1,    29,    -1,    -1,    -1,    33,
      34,    35,    -1,    37,    38,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    46,    47,    48,    -1,    50,    -1,    -1,    -1,
      54,    -1,    -1,    -1,    58,    59,    60,    61,    62,    63,
      64,    -1,    -1,    -1,    -1,    69,    70,    -1,    72,    73,
      -1,    75,    -1,    77,    78,    79,    80,    81,    -1,    -1,
      84,    -1,    -1,    -1,    88,    -1,    90,    91,    92,    93,
      94,    95,    -1,    -1,    98,    -1,   100,   101,   102,   103,
      -1,    -1,    -1,   107,   108,   109,   110,   111,   112,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,   126,    -1,   128,    -1,    -1,    -1,    -1,    -1,
     134,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,    -1,    -1,    -1,    25,    -1,
      -1,    -1,    29,    -1,    -1,    -1,    33,    34,    35,    -1,
      37,    38,    -1,    -1,    -1,    -1,    43,    -1,    -1,    46,
      47,    48,    -1,    50,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    58,    59,    -1,    61,    62,    63,    64,    -1,    -1,
      -1,    -1,    -1,    70,    -1,    72,    73,    -1,    -1,    -1,
      77,    78,    79,    80,    81,    -1,    -1,    -1,    -1,    -1,
      -1,    88,    -1,    90,    91,    92,    93,    -1,    -1,    -1,
      -1,    98,    -1,   100,   101,   102,   103,    -1,    -1,    -1,
     107,   108,   109,   110,   111,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,   126,
      -1,    -1,    25,    -1,    -1,    -1,    29,   134,    -1,    -1,
      33,    34,    35,    -1,    37,    38,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    46,    47,    48,    -1,    50,    -1,    -1,
      -1,    54,    -1,    -1,    -1,    58,    59,    -1,    61,    62,
      63,    64,    -1,    -1,    -1,    -1,    -1,    70,    -1,    72,
      73,    -1,    -1,    -1,    77,    78,    79,    80,    81,    -1,
      -1,    -1,    -1,    -1,    -1,    88,    -1,    90,    91,    92,
      93,    -1,    -1,    -1,    -1,    98,    -1,   100,   101,   102,
     103,    -1,    -1,    -1,   107,   108,   109,   110,   111,    -1,
      11,    12,    13,    14,    15,    16,    -1,    -1,    -1,    20,
      21,    -1,    -1,   126,    25,    -1,    -1,    -1,    29,    -1,
      -1,   134,    33,    34,    35,    -1,    37,    38,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    46,    47,    48,    -1,    50,
      -1,    -1,    -1,    54,    -1,    -1,    -1,    58,    -1,    -1,
      61,    62,    63,    64,    -1,    -1,    -1,    -1,    -1,    70,
      -1,    72,    73,    -1,    -1,    -1,    77,    78,    79,    80,
      81,    -1,    -1,    -1,    -1,    -1,    -1,    88,    -1,    90,
      91,    92,    93,    -1,    -1,    -1,    -1,    98,    -1,   100,
     101,   102,    -1,    12,    -1,    14,   107,   108,   109,   110,
     111,    20,    21,    -1,    -1,    -1,    25,    -1,    -1,    -1,
      29,    -1,    -1,    -1,    33,    34,    35,    -1,    37,    38,
      -1,    -1,    -1,   134,    -1,    -1,    -1,    46,    47,    48,
      -1,    50,    -1,    -1,    -1,    54,    -1,    -1,    -1,    58,
      -1,    -1,    61,    62,    63,    64,    -1,    -1,    -1,    -1,
      -1,    70,    -1,    72,    73,    -1,    -1,    -1,    77,    78,
      79,    80,    81,    -1,    -1,    -1,    -1,    -1,    -1,    88,
      -1,    90,    91,    92,    93,    -1,    -1,    -1,    -1,    98,
      -1,   100,   101,   102,    -1,    -1,    -1,    -1,   107,   108,
     109,   110,   111,     8,     9,    10,    11,    -1,    13,    -1,
      15,    16,    17,    18,    19,    20,    21,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,   134,    11,    12,    -1,    14,
      -1,    -1,    -1,    -1,    -1,    20,    21,    -1,    43,    -1,
      25,    -1,    -1,    -1,    29,    -1,    -1,    -1,    33,    34,
      35,    -1,    37,    38,    59,    -1,    -1,    -1,    -1,    -1,
      -1,    46,    47,    48,    -1,    50,    -1,    -1,    -1,    54,
      -1,    -1,    77,    58,    -1,    -1,    61,    62,    63,    64,
      -1,    -1,    -1,    -1,    -1,    70,    -1,    72,    73,    -1,
      -1,    11,    77,    78,    79,    80,    81,    -1,   103,    -1,
      20,    21,    -1,    88,    -1,    90,    91,    92,    93,    -1,
      -1,    -1,    -1,    98,    34,   100,   101,   102,    -1,    -1,
      -1,   126,   107,   108,   109,   110,   111,    -1,    -1,    -1,
      -1,    -1,    52,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    62,    63,    64,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    73,    -1,    -1,    -1,    -1,    78,    -1,
      80,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    88,    -1,
      -1,    -1,    -1,    -1,    -1,    12,    -1,    14,    98,    -1,
     100,    -1,    -1,    20,    21,    -1,    -1,   107,    25,   109,
     110,   111,    29,    -1,    -1,    -1,    33,    34,    35,    -1,
      37,    38,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    46,
      47,    48,    -1,    50,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    58,    -1,    -1,    61,    62,    63,    64,    -1,    -1,
      -1,    -1,    -1,    70,    -1,    72,    73,    -1,    -1,    -1,
      77,    78,    79,    80,    81,    -1,    -1,    -1,    -1,    -1,
      -1,    88,    -1,    90,    91,    92,    93,    -1,    -1,    -1,
      -1,    98,    -1,   100,   101,   102,    -1,    -1,    -1,    -1,
     107,   108,   109,   110,   111
};

/* YYSTOS[STATE-NUM] -- The symbol kind of the accessing symbol of
   state STATE-NUM.  */
static const yytype_int16 yystos[] =
{
       0,    20,    21,   113,   140,   141,   142,   306,   141,     0,
     142,   143,   126,   145,   146,    11,    15,   127,   147,   148,
     308,    45,   127,   148,   128,    21,    31,    55,    57,    66,
     149,   150,   151,    15,    71,    99,    99,    67,    99,     3,
     151,   129,    32,   144,    56,   152,   153,   166,   167,    28,
     130,   168,   169,   306,   308,    53,    68,   156,   157,   130,
     130,   131,   126,   126,    60,   158,   159,   163,   164,   165,
     306,   308,    34,    52,    62,    63,    64,    73,    78,    80,
      88,    98,   100,   107,   109,   110,   111,   154,   155,   171,
     173,   217,   232,   306,   308,   169,   127,   127,   130,   163,
      60,   131,   126,   126,    21,   155,     3,    11,   122,   123,
     126,   134,   199,   200,   201,   301,   302,   303,   126,   199,
     306,   165,   127,   127,   124,    39,   186,   199,   137,   301,
     302,   301,    12,    14,    20,    21,    25,    29,    33,    35,
      37,    38,    46,    47,    48,    50,    54,    58,    61,    70,
      72,    77,    79,    81,    90,    91,    92,    93,   101,   102,
     108,   172,   174,   175,   203,   208,   209,   210,   211,   227,
     228,   229,   230,   231,   232,   302,   306,    30,    89,   106,
     304,     3,    20,    21,   203,   301,    55,    66,   305,   174,
       3,   121,   146,   160,   161,   126,   199,   301,    18,    19,
     126,   222,   132,   132,   126,    49,    96,    96,   126,    85,
     126,    82,   126,    65,    96,    95,   126,   128,   237,   238,
     257,   126,   237,   127,   131,   133,   236,   238,   239,    18,
      19,   126,   222,   203,    13,    15,    20,    21,   223,   308,
     309,   310,   126,   170,    11,   127,     8,     9,    10,    15,
      16,    17,    18,    19,    20,    21,    43,    59,    77,   103,
     126,   172,   202,   210,   218,   219,   221,   223,   224,   228,
     231,   263,   264,   265,   266,   299,   300,   302,   308,   112,
     162,   222,    22,    23,   188,   189,    11,    77,   126,   176,
     177,   200,   203,   221,   223,   302,   308,   132,    12,    14,
      20,    21,    22,    23,   212,   213,   214,   306,    12,    14,
      20,    21,   212,   306,   127,   290,   291,   308,    36,   126,
     120,   183,   185,   197,   200,   204,   301,   308,   120,   296,
     297,   298,   299,   308,    20,    21,   211,   292,   293,   308,
     238,    41,   179,   180,   182,   197,   200,   204,   308,    11,
      28,    42,    43,    51,    60,    69,    75,    84,    94,   112,
     120,   126,   128,   202,   219,   228,   240,   241,   242,   243,
     244,   245,   246,   247,   248,   256,   257,   258,   259,   260,
     262,   264,   265,   267,   268,   277,   278,   280,   282,   283,
     284,    82,   179,    82,     3,   199,   175,   306,   308,   238,
     176,   132,   133,   135,   132,   132,   135,   222,    28,    43,
     120,   128,   248,   249,   250,   251,   252,   253,   254,   255,
     137,   199,   132,   132,    77,   218,   220,   236,   133,   236,
     236,   236,   133,   301,   133,    21,    21,    22,    44,    83,
     190,   191,   199,   215,   216,    21,   190,   199,   215,   216,
     127,   131,   178,   127,   131,   133,   133,   301,   133,   212,
     222,   132,   132,   132,   222,   132,   132,   127,   131,   308,
     294,   295,   308,   136,   127,   131,   205,   207,   200,   204,
     136,   127,   131,   128,   132,   132,   127,   131,   128,    82,
     127,   131,    44,    83,   288,   289,   288,   200,   204,   132,
     114,    36,   199,    36,   238,   199,     9,   308,     9,    40,
      41,   306,   243,   133,   236,   129,   136,   131,   117,   118,
     233,   115,   116,   234,   114,   119,   137,   281,   133,   126,
     126,    11,   206,   307,   308,   127,   206,   307,   308,   186,
     199,     3,   127,   212,   306,   308,    13,   308,   308,   132,
     114,   218,   131,   250,   127,   131,   233,   234,   114,   199,
       3,     7,   225,   226,   308,   263,   263,   203,   218,   126,
     132,   239,   199,   288,   239,   288,   132,   288,   288,   105,
     239,   105,   187,   187,   288,   288,   112,   192,   193,   189,
     225,   177,   263,   263,   203,   218,   132,   212,   212,   213,
     132,   212,   212,   291,   127,   131,   128,   198,   200,   203,
     223,   299,   302,     4,   185,   208,   236,   198,   298,   223,
     299,   293,   223,   299,   204,     4,   182,   202,   218,   264,
     288,   288,   212,   247,   126,    51,   218,   238,   269,   126,
     270,   271,   272,   127,   132,   129,   263,   198,   120,   245,
     246,   247,   137,   119,    74,   261,   262,   263,   138,   285,
     286,   285,   137,   301,   302,    11,   206,   301,   302,   206,
     170,   126,   222,   126,   222,   212,   254,   250,   129,   120,
     252,   253,   254,   263,     7,   176,    21,   212,   288,    22,
      23,   288,   187,   288,   288,    97,   133,   212,   212,   295,
      15,   223,   133,   133,   301,    15,   181,   129,   129,   129,
     129,   181,   133,   133,   279,    36,   120,   273,   274,   309,
     310,   306,   129,   131,   137,   132,   287,   308,   127,   131,
     127,   206,   207,   207,   301,   207,   301,   176,   132,   176,
     132,   131,   127,   132,   288,   126,   263,   129,   129,   218,
     218,   203,   133,   184,   185,   180,   263,   263,   225,   218,
     131,   127,   131,   235,   238,   127,   243,   287,   132,   286,
     206,   206,   127,   212,   127,   212,   250,   212,   194,   133,
       5,   131,     5,   273,   274,    26,    83,    87,   275,   276,
     308,     6,    24,   134,   195,   196,   214,   218,   185,   127,
     195,   127,   196,   135
};

/* YYR1[RULE-NUM] -- Symbol kind of the left-hand side of rule RULE-NUM.  */
static const yytype_int16 yyr1[] =
{
       0,   139,   140,   140,   141,   141,   143,   144,   142,   145,
     145,   146,   146,   147,   147,   148,   148,   148,   149,   149,
     150,   150,   151,   151,   151,   151,   151,   152,   152,   153,
     154,   154,   155,   155,   155,   155,   155,   155,   156,   156,
     157,   157,   158,   158,   159,   159,   160,   160,   160,   160,
     161,   162,   162,   163,   164,   164,   165,   165,   165,   165,
     166,   166,   167,   167,   167,   168,   168,   169,   169,   169,
     169,   170,   171,   171,   172,   172,   172,   172,   172,   172,
     172,   172,   173,   173,   173,   173,   174,   174,   175,   175,
     175,   175,   175,   176,   176,   177,   177,   177,   177,   177,
     177,   177,   177,   177,   178,   177,   179,   179,   180,   180,
     180,   181,   181,   182,   182,   182,   182,   182,   182,   183,
     183,   183,   184,   184,   185,   185,   185,   185,   185,   186,
     187,   187,   188,   188,   189,   189,   189,   189,   189,   189,
     189,   189,   189,   189,   189,   189,   189,   189,   190,   190,
     191,   191,   191,   192,   192,   194,   193,   195,   195,   196,
     196,   196,   196,   197,   197,   198,   198,   198,   198,   198,
     199,   199,   200,   200,   201,   202,   203,   204,   205,   206,
     206,   207,   208,   208,   209,   209,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   210,   210,   210,
     211,   211,   211,   211,   211,   211,   211,   211,   211,   211,
     211,   211,   211,   212,   212,   213,   214,   214,   215,   215,
     215,   216,   216,   217,   217,   218,   218,   219,   219,   219,
     220,   219,   221,   221,   221,   221,   221,   221,   221,   222,
     222,   222,   223,   223,   223,   223,   223,   223,   223,   223,
     223,   223,   223,   224,   224,   224,   225,   225,   226,   226,
     227,   227,   228,   228,   228,   228,   228,   228,   228,   228,
     228,   228,   228,   228,   228,   228,   228,   228,   228,   229,
     229,   229,   230,   230,   231,   231,   231,   231,   231,   232,
     232,   232,   232,   232,   232,   232,   232,   232,   232,   232,
     232,   232,   232,   233,   233,   234,   234,   235,   235,   236,
     236,   237,   237,   237,   238,   238,   239,   239,   240,   240,
     241,   242,   242,   242,   242,   243,   243,   244,   244,   245,
     245,   246,   246,   247,   247,   248,   248,   248,   248,   248,
     248,   248,   248,   248,   248,   248,   249,   249,   249,   249,
     249,   250,   250,   251,   251,   252,   252,   253,   253,   254,
     254,   255,   255,   256,   257,   258,   258,   259,   260,   260,
     261,   261,   262,   263,   263,   263,   264,   264,   264,   265,
     265,   265,   266,   266,   267,   267,   267,   267,   268,   268,
     269,   270,   270,   271,   272,   273,   273,   274,   275,   275,
     276,   276,   276,   277,   277,   277,   279,   278,   280,   280,
     280,   281,   281,   281,   281,   282,   282,   283,   283,   284,
     284,   285,   285,   286,   286,   287,   287,   288,   288,   289,
     289,   289,   289,   290,   290,   291,   292,   292,   293,   293,
     294,   294,   295,   295,   296,   297,   297,   298,   298,   298,
     298,   298,   298,   299,   299,   300,   301,   301,   301,   301,
     302,   303,   303,   304,   304,   304,   304,   305,   305,   305,
     306,   306,   307,   307,   308,   309,   310
};

/* YYR2[RULE-NUM] -- Number of symbols on the right-hand side of rule RULE-NUM.  */
static const yytype_int8 yyr2[] =
{
       0,     2,     2,     1,     1,     2,     0,     0,    10,     0,
       1,     3,     2,     1,     2,     1,     4,     1,     0,     1,
       1,     2,     2,     2,     2,     2,     2,     0,     1,     3,
       1,     2,     1,     1,     1,     3,     2,     1,     0,     1,
       3,     2,     0,     1,     1,     2,     0,     1,     1,     2,
       1,     0,     2,     5,     1,     3,     1,     3,     1,     3,
       0,     1,     3,     3,     2,     1,     3,     1,     3,     1,
       3,     3,     4,     7,     1,     4,     4,     4,     6,     6,
       2,     2,     3,     3,     6,     6,     1,     3,     1,     3,
       3,     4,     4,     1,     3,     1,     1,     3,     1,     1,
       3,     3,     5,     3,     0,     3,     0,     1,     1,     3,
       6,     0,     2,     3,     3,     2,     2,     3,     1,     1,
       3,     6,     1,     3,     2,     2,     1,     1,     1,     5,
       0,     1,     1,     3,     1,     2,     3,     4,     4,     5,
       4,     3,     3,     3,     3,     4,     3,     3,     1,     2,
       3,     5,     4,     0,     1,     0,     6,     1,     2,     1,
       1,     1,     3,     1,     3,     1,     1,     3,     3,     5,
       1,     1,     3,     5,     2,     2,     2,     3,     0,     3,
       3,     2,     1,     1,     1,     1,     4,     4,     4,     4,
       5,     7,     6,     4,     5,     7,     6,     1,     4,     3,
       1,     1,     3,     3,     3,     5,     5,     3,     5,     5,
       1,     3,     3,     1,     3,     1,     1,     1,     1,     3,
       3,     1,     3,     4,     7,     1,     2,     1,     1,     3,
       0,     3,     1,     1,     1,     1,     1,     1,     1,     3,
       1,     1,     1,     1,     3,     2,     4,     6,     6,     3,
       3,     6,     6,     1,     1,     1,     1,     2,     1,     1,
       1,     1,     1,     1,     2,     2,     1,     1,     2,     2,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     2,     1,     1,     4,     4,     5,     4,     3,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     0,     1,     0,
       1,     0,     1,     1,     3,     5,     1,     2,     1,     1,
       1,     1,     1,     3,     5,     1,     3,     1,     3,     1,
       3,     1,     3,     1,     3,     1,     1,     1,     1,     3,
       3,     3,     1,     1,     1,     2,     1,     1,     3,     5,
       3,     1,     3,     1,     3,     1,     3,     1,     3,     1,
       3,     1,     2,     2,     2,     2,     2,     3,     1,     1,
       1,     1,     1,     1,     3,     3,     2,     1,     1,     2,
       2,     3,     1,     1,     2,     1,     2,     1,     3,     3,
       1,     1,     1,     3,     5,     1,     3,     3,     0,     1,
       1,     1,     1,     1,     1,     1,     0,     5,     2,     3,
       5,     1,     2,     2,     3,     1,     1,     3,     5,     4,
       4,     1,     3,     2,     3,     1,     3,     0,     1,     1,
       2,     4,     4,     1,     3,     1,     1,     3,     4,     4,
       1,     3,     4,     4,     1,     1,     3,     1,     4,     4,
       1,     1,     3,     1,     1,     1,     0,     2,     2,     2,
       2,     4,     4,     0,     1,     1,     1,     0,     1,     1,
       1,     1,     0,     1,     1,     1,     1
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
#line 355 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2277 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 358 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2283 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 356 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2289 "asn1p_y.c"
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
#line 526 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2561 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 529 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2569 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 535 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2579 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 540 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2588 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 557 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2594 "asn1p_y.c"
    break;

  case 7: /* $@2: %empty  */
#line 562 "asn1p_y.y"
                        { currentModule->module_flags = (yyvsp[-2].a_module_flags) | asn1p_buffer_tags; }
#line 2600 "asn1p_y.c"
    break;

  case 8: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN $@2 optModuleBody TOK_END  */
#line 564 "asn1p_y.y"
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

		(yyval.a_module)->ModuleName = (yyvsp[-9].tv_str);
		(yyval.a_module)->module_oid = (yyvsp[-7].a_oid);
		(yyval.a_module)->module_flags = (yyvsp[-5].a_module_flags);
	}
#line 2623 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: %empty  */
#line 589 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2629 "asn1p_y.c"
    break;

  case 10: /* optObjectIdentifier: ObjectIdentifier  */
#line 590 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2635 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 594 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2643 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifier: '{' '}'  */
#line 597 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2651 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 603 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2662 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 609 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2673 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier  */
#line 618 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2682 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 622 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2691 "asn1p_y.c"
    break;

  case 17: /* ObjectIdentifierElement: "number"  */
#line 626 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2700 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: %empty  */
#line 636 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2706 "asn1p_y.c"
    break;

  case 19: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 637 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2714 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 646 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2722 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 649 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2730 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 658 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2738 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 661 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2746 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 664 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2754 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 667 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2762 "asn1p_y.c"
    break;

  case 26: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 671 "asn1p_y.y"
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
#line 2784 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: %empty  */
#line 694 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2790 "asn1p_y.c"
    break;

  case 28: /* optModuleBody: ModuleBody  */
#line 695 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2798 "asn1p_y.c"
    break;

  case 29: /* ModuleBody: optExports optImports AssignmentList  */
#line 704 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2813 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: Assignment  */
#line 717 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2821 "asn1p_y.c"
    break;

  case 31: /* AssignmentList: AssignmentList Assignment  */
#line 720 "asn1p_y.y"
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
#line 2836 "asn1p_y.c"
    break;

  case 32: /* Assignment: DataTypeReference  */
#line 737 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2849 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueAssignment  */
#line 745 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2862 "asn1p_y.c"
    break;

  case 34: /* Assignment: ValueSetTypeAssignment  */
#line 760 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2875 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 768 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2886 "asn1p_y.c"
    break;

  case 36: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 774 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2899 "asn1p_y.c"
    break;

  case 37: /* Assignment: BasicString  */
#line 786 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2909 "asn1p_y.c"
    break;

  case 38: /* optImports: %empty  */
#line 799 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2915 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 803 "asn1p_y.y"
                                            {
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2923 "asn1p_y.c"
    break;

  case 41: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 809 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2931 "asn1p_y.c"
    break;

  case 42: /* optImportsBundleSet: %empty  */
#line 815 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2937 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundle  */
#line 819 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2947 "asn1p_y.c"
    break;

  case 45: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 824 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2956 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: %empty  */
#line 831 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2962 "asn1p_y.c"
    break;

  case 47: /* AssignedIdentifier: ObjectIdentifier  */
#line 832 "asn1p_y.y"
                           {
		asn1p_oid_t *oid = (yyvsp[0].a_oid);
		/* the other members too: the value on the stack has only $1 */
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			(yyval.a_aid).oid = oid;
	}
#line 2976 "asn1p_y.c"
    break;

  case 48: /* AssignedIdentifier: ModuleValueReference  */
#line 845 "asn1p_y.y"
                               {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[0].a_value);
	}
#line 2985 "asn1p_y.c"
    break;

  case 49: /* AssignedIdentifier: ModuleValueReference ValueActuals  */
#line 850 "asn1p_y.y"
                                            {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[-1].a_value);
		(yyval.a_aid).value->pspecs = (yyvsp[0].a_expr);
	}
#line 2995 "asn1p_y.c"
    break;

  case 50: /* ModuleValueReference: TOK_modulevaluereference  */
#line 858 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref = asn1p_ref_new(yylineno, currentModule);
		char *name = strchr((yyvsp[0].tv_str), '.');
		checkmem(ref);
		if(name) *name++ = '\0';
		if(name) checkmem(!asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_UNKNOWN));
		checkmem(!asn1p_ref_add_component(ref, name ? name : (yyvsp[0].tv_str),
			RLT_lowercase));
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 3012 "asn1p_y.c"
    break;

  case 51: /* SelectionOption: %empty  */
#line 874 "asn1p_y.y"
        { (yyval.a_int) = XPS_NONE; }
#line 3018 "asn1p_y.c"
    break;

  case 52: /* SelectionOption: TOK_WITH TOK_capitalreference  */
#line 875 "asn1p_y.y"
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
#line 3033 "asn1p_y.c"
    break;

  case 53: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption  */
#line 888 "asn1p_y.y"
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
#line 3050 "asn1p_y.c"
    break;

  case 54: /* ImportsList: ImportsElement  */
#line 903 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3060 "asn1p_y.c"
    break;

  case 55: /* ImportsList: ImportsList ',' ImportsElement  */
#line 908 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3069 "asn1p_y.c"
    break;

  case 56: /* ImportsElement: TypeRefName  */
#line 915 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3080 "asn1p_y.c"
    break;

  case 57: /* ImportsElement: TypeRefName '{' '}'  */
#line 921 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3091 "asn1p_y.c"
    break;

  case 58: /* ImportsElement: Identifier  */
#line 927 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3102 "asn1p_y.c"
    break;

  case 59: /* ImportsElement: Identifier '{' '}'  */
#line 933 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3113 "asn1p_y.c"
    break;

  case 60: /* optExports: %empty  */
#line 943 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 3119 "asn1p_y.c"
    break;

  case 61: /* optExports: ExportsDefinition  */
#line 944 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 3133 "asn1p_y.c"
    break;

  case 62: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 956 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 3141 "asn1p_y.c"
    break;

  case 63: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 959 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 3149 "asn1p_y.c"
    break;

  case 64: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 962 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 3159 "asn1p_y.c"
    break;

  case 65: /* ExportsBody: ExportsElement  */
#line 970 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3169 "asn1p_y.c"
    break;

  case 66: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 975 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3178 "asn1p_y.c"
    break;

  case 67: /* ExportsElement: TypeRefName  */
#line 982 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3189 "asn1p_y.c"
    break;

  case 68: /* ExportsElement: TypeRefName '{' '}'  */
#line 988 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3200 "asn1p_y.c"
    break;

  case 69: /* ExportsElement: Identifier  */
#line 994 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3211 "asn1p_y.c"
    break;

  case 70: /* ExportsElement: Identifier '{' '}'  */
#line 1000 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3222 "asn1p_y.c"
    break;

  case 71: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 1009 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 3228 "asn1p_y.c"
    break;

  case 72: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 1012 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUESET;
		/* X.680 16.8: kept for a value set used as a type */
		(yyval.a_expr)->type_constraints = (yyval.a_expr)->constraints;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 3243 "asn1p_y.c"
    break;

  case 73: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 1022 "asn1p_y.y"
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
#line 3265 "asn1p_y.c"
    break;

  case 74: /* DefinedType: ComplexTypeReference  */
#line 1052 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3277 "asn1p_y.c"
    break;

  case 75: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 1062 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3290 "asn1p_y.c"
    break;

  case 76: /* DefinedType: ComplexTypeReference ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1075 "asn1p_y.y"
                                                                            {
		if((yyvsp[-3].a_ref)->comp_count > 2 || (yyvsp[-3].a_ref)->components[(yyvsp[-3].a_ref)->comp_count-1].name[0] == '&') {
			asn1p_ref_free((yyvsp[-3].a_ref));
			asn1p_ref_free((yyvsp[0].a_ref));
			asn1p_expr_free((yyvsp[-2].a_expr));
			return asn1p_report("Actual parameters follow the name "
				"of what is parameterized (X.683 9.2)");
		}
		(yyval.a_expr) = field_of_actuals((yyvsp[-3].a_ref), (yyvsp[0].a_ref), (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3306 "asn1p_y.c"
    break;

  case 77: /* DefinedType: TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1087 "asn1p_y.y"
                                                                     {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3317 "asn1p_y.c"
    break;

  case 78: /* DefinedType: TOK_typereference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1093 "asn1p_y.y"
                                                                                           {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3330 "asn1p_y.c"
    break;

  case 79: /* DefinedType: TOK_capitalreference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1101 "asn1p_y.y"
                                                                                              {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3343 "asn1p_y.c"
    break;

  case 80: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 1109 "asn1p_y.y"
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
#line 3374 "asn1p_y.c"
    break;

  case 81: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1135 "asn1p_y.y"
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
#line 3400 "asn1p_y.c"
    break;

  case 82: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1168 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3412 "asn1p_y.c"
    break;

  case 83: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1175 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3424 "asn1p_y.c"
    break;

  case 84: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1192 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3435 "asn1p_y.c"
    break;

  case 85: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1199 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3446 "asn1p_y.c"
    break;

  case 86: /* ParameterArgumentList: ParameterArgumentName  */
#line 1208 "asn1p_y.y"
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
#line 3462 "asn1p_y.c"
    break;

  case 87: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1219 "asn1p_y.y"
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
#line 3477 "asn1p_y.c"
    break;

  case 88: /* ParameterArgumentName: TypeRefName  */
#line 1232 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3487 "asn1p_y.c"
    break;

  case 89: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1237 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3497 "asn1p_y.c"
    break;

  case 90: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1242 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3507 "asn1p_y.c"
    break;

  case 91: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1247 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3518 "asn1p_y.c"
    break;

  case 92: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1253 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3529 "asn1p_y.c"
    break;

  case 93: /* ActualParameterList: ActualParameter  */
#line 1262 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3539 "asn1p_y.c"
    break;

  case 94: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1267 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3548 "asn1p_y.c"
    break;

  case 97: /* ActualParameter: Tag optTag UntaggedType  */
#line 1276 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3560 "asn1p_y.c"
    break;

  case 98: /* ActualParameter: SimpleValue  */
#line 1283 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3573 "asn1p_y.c"
    break;

  case 99: /* ActualParameter: DefinedValue  */
#line 1291 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3586 "asn1p_y.c"
    break;

  case 100: /* ActualParameter: UntaggedType ':' TypedValue  */
#line 1300 "asn1p_y.y"
                                      {
		(yyval.a_expr) = open_type_actual((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_expr));
	}
#line 3595 "asn1p_y.c"
    break;

  case 101: /* ActualParameter: SelectionType ':' TypedValue  */
#line 1304 "asn1p_y.y"
                                       {
		(yyval.a_expr) = open_type_actual((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_expr));
	}
#line 3604 "asn1p_y.c"
    break;

  case 102: /* ActualParameter: Tag optTag UntaggedType ':' TypedValue  */
#line 1309 "asn1p_y.y"
                                                 {
		if(tag_around(&(yyvsp[-3].a_prefix).tag, &(yyvsp[-4].a_tag))) YYABORT;
		(yyvsp[-2].a_expr)->tag = (yyvsp[-3].a_prefix).tag;
		(yyvsp[-2].a_expr)->jer_base64 = (yyvsp[-3].a_prefix).base64;
		(yyvsp[-2].a_expr)->jer_prefix = (yyvsp[-3].a_prefix).jer;
		(yyval.a_expr) = open_type_actual((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_expr));
	}
#line 3617 "asn1p_y.c"
    break;

  case 103: /* ActualParameter: Identifier ':' Value  */
#line 1317 "asn1p_y.y"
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
#line 3636 "asn1p_y.c"
    break;

  case 104: /* $@3: %empty  */
#line 1331 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3642 "asn1p_y.c"
    break;

  case 105: /* ActualParameter: '{' $@3 Opaque  */
#line 1331 "asn1p_y.y"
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
#line 3659 "asn1p_y.c"
    break;

  case 106: /* optComponentTypeLists: %empty  */
#line 1360 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3665 "asn1p_y.c"
    break;

  case 107: /* optComponentTypeLists: ComponentTypeLists  */
#line 1361 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3671 "asn1p_y.c"
    break;

  case 108: /* ComponentTypeLists: ComponentType  */
#line 1364 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3681 "asn1p_y.c"
    break;

  case 109: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1369 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3693 "asn1p_y.c"
    break;

  case 110: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1376 "asn1p_y.y"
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
#line 3708 "asn1p_y.c"
    break;

  case 111: /* optVersionNumber: %empty  */
#line 1390 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3714 "asn1p_y.c"
    break;

  case 112: /* optVersionNumber: "number" ':'  */
#line 1391 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3720 "asn1p_y.c"
    break;

  case 113: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1395 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3733 "asn1p_y.c"
    break;

  case 114: /* ComponentType: Identifier SelectionType optMarker  */
#line 1403 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3746 "asn1p_y.c"
    break;

  case 115: /* ComponentType: SelectionType optMarker  */
#line 1411 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_name_selection((yyval.a_expr));
	}
#line 3757 "asn1p_y.c"
    break;

  case 116: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1417 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3768 "asn1p_y.c"
    break;

  case 117: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1423 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3781 "asn1p_y.c"
    break;

  case 118: /* ComponentType: ExtensionAndException  */
#line 1431 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3789 "asn1p_y.c"
    break;

  case 119: /* AlternativeTypeLists: AlternativeType  */
#line 1437 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3799 "asn1p_y.c"
    break;

  case 120: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1442 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3811 "asn1p_y.c"
    break;

  case 121: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1453 "asn1p_y.y"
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
#line 3836 "asn1p_y.c"
    break;

  case 122: /* AlternativeGroupTypes: AlternativeType  */
#line 1476 "asn1p_y.y"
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
#line 3852 "asn1p_y.c"
    break;

  case 123: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1487 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3866 "asn1p_y.c"
    break;

  case 124: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1499 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3877 "asn1p_y.c"
    break;

  case 125: /* AlternativeType: Identifier SelectionType  */
#line 1505 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3888 "asn1p_y.c"
    break;

  case 126: /* AlternativeType: SelectionType  */
#line 1511 "asn1p_y.y"
                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_name_selection((yyval.a_expr));
	}
#line 3897 "asn1p_y.c"
    break;

  case 127: /* AlternativeType: ExtensionAndException  */
#line 1515 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3905 "asn1p_y.c"
    break;

  case 128: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1518 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3914 "asn1p_y.c"
    break;

  case 129: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1525 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3926 "asn1p_y.c"
    break;

  case 130: /* optUNIQUE: %empty  */
#line 1535 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3932 "asn1p_y.c"
    break;

  case 131: /* optUNIQUE: TOK_UNIQUE  */
#line 1536 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3938 "asn1p_y.c"
    break;

  case 132: /* FieldSpec: ClassField  */
#line 1540 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3950 "asn1p_y.c"
    break;

  case 133: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1547 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3959 "asn1p_y.c"
    break;

  case 134: /* ClassField: TOK_typefieldreference  */
#line 1557 "asn1p_y.y"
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
#line 3974 "asn1p_y.c"
    break;

  case 135: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1567 "asn1p_y.y"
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
#line 3989 "asn1p_y.c"
    break;

  case 136: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1578 "asn1p_y.y"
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
#line 4005 "asn1p_y.c"
    break;

  case 137: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1591 "asn1p_y.y"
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
#line 4020 "asn1p_y.c"
    break;

  case 138: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1607 "asn1p_y.y"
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
#line 4046 "asn1p_y.c"
    break;

  case 139: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1633 "asn1p_y.y"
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
#line 4073 "asn1p_y.c"
    break;

  case 140: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1662 "asn1p_y.y"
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
#line 4089 "asn1p_y.c"
    break;

  case 141: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1675 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4103 "asn1p_y.c"
    break;

  case 142: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1686 "asn1p_y.y"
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
#line 4118 "asn1p_y.c"
    break;

  case 143: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1698 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4132 "asn1p_y.c"
    break;

  case 144: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1709 "asn1p_y.y"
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
#line 4147 "asn1p_y.c"
    break;

  case 145: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1721 "asn1p_y.y"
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
#line 4173 "asn1p_y.c"
    break;

  case 146: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1744 "asn1p_y.y"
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
#line 4188 "asn1p_y.c"
    break;

  case 147: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1756 "asn1p_y.y"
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
#line 4203 "asn1p_y.c"
    break;

  case 149: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1770 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 4212 "asn1p_y.c"
    break;

  case 150: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1777 "asn1p_y.y"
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
#line 4237 "asn1p_y.c"
    break;

  case 151: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1797 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 4250 "asn1p_y.c"
    break;

  case 152: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1805 "asn1p_y.y"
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
#line 4269 "asn1p_y.c"
    break;

  case 153: /* optWithSyntax: %empty  */
#line 1822 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 4275 "asn1p_y.c"
    break;

  case 154: /* optWithSyntax: WithSyntax  */
#line 1823 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 4283 "asn1p_y.c"
    break;

  case 155: /* $@4: %empty  */
#line 1830 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 4289 "asn1p_y.c"
    break;

  case 156: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@4 WithSyntaxList '}'  */
#line 1832 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 4297 "asn1p_y.c"
    break;

  case 157: /* WithSyntaxList: WithSyntaxToken  */
#line 1838 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4306 "asn1p_y.c"
    break;

  case 158: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1842 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4315 "asn1p_y.c"
    break;

  case 159: /* WithSyntaxToken: TOK_whitespace  */
#line 1849 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 4324 "asn1p_y.c"
    break;

  case 160: /* WithSyntaxToken: TOK_Literal  */
#line 1853 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 4338 "asn1p_y.c"
    break;

  case 161: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1862 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 4347 "asn1p_y.c"
    break;

  case 162: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1866 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 4355 "asn1p_y.c"
    break;

  case 163: /* ExtensionAndException: "..."  */
#line 1872 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4368 "asn1p_y.c"
    break;

  case 164: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1880 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		if((yyvsp[0].a_value) && (yyvsp[0].a_value)->type == ATV_OPEN_TYPE)
			(yyval.a_expr)->exception = (yyvsp[0].a_value);
		else
			(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4385 "asn1p_y.c"
    break;

  case 167: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1902 "asn1p_y.y"
                                 {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 4394 "asn1p_y.c"
    break;

  case 168: /* ExceptionIdentification: SelectionType ':' Value  */
#line 1906 "asn1p_y.y"
                                  {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 4403 "asn1p_y.c"
    break;

  case 169: /* ExceptionIdentification: Tag optTag UntaggedType ':' Value  */
#line 1911 "asn1p_y.y"
                                            {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 4412 "asn1p_y.c"
    break;

  case 172: /* SelectionType: "identifier" '<' Type  */
#line 1924 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4422 "asn1p_y.c"
    break;

  case 173: /* SelectionType: Tag optTag "identifier" '<' Type  */
#line 1929 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
		(yyval.a_expr)->jer_base64 = (yyvsp[-3].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-3].a_prefix).jer;
		/* (tags written after "<" are those of the CHOICE type) */
		if(tag_around(&(yyvsp[-3].a_prefix).tag, &(yyvsp[-4].a_tag))) YYABORT;
		if(tag_around(&(yyval.a_expr)->tag, &(yyvsp[-3].a_prefix).tag)) YYABORT;
	}
#line 4437 "asn1p_y.c"
    break;

  case 174: /* TaggedType: optTag UntaggedType  */
#line 1941 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4448 "asn1p_y.c"
    break;

  case 175: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1950 "asn1p_y.y"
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
#line 4472 "asn1p_y.c"
    break;

  case 176: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1972 "asn1p_y.y"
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
#line 4496 "asn1p_y.c"
    break;

  case 177: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1994 "asn1p_y.y"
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
#line 4523 "asn1p_y.c"
    break;

  case 178: /* NSTD_IndirectMarker: %empty  */
#line 2019 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4532 "asn1p_y.c"
    break;

  case 179: /* ElementSelection: "identifier" '<' MaybeIndirectTypeDeclaration  */
#line 2030 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4541 "asn1p_y.c"
    break;

  case 180: /* ElementSelection: "identifier" '<' ElementSelection  */
#line 2034 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4550 "asn1p_y.c"
    break;

  case 181: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 2041 "asn1p_y.y"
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
#line 4571 "asn1p_y.c"
    break;

  case 186: /* ConstructedType: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 2069 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4582 "asn1p_y.c"
    break;

  case 187: /* ConstructedType: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 2075 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4593 "asn1p_y.c"
    break;

  case 188: /* ConstructedType: TOK_SET '{' optComponentTypeLists '}'  */
#line 2081 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4604 "asn1p_y.c"
    break;

  case 189: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF ElementSelection  */
#line 2087 "asn1p_y.y"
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
#line 4619 "asn1p_y.c"
    break;

  case 190: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2097 "asn1p_y.y"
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
#line 4634 "asn1p_y.c"
    break;

  case 191: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2107 "asn1p_y.y"
                                                                                            {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4653 "asn1p_y.c"
    break;

  case 192: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2121 "asn1p_y.y"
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
#line 4672 "asn1p_y.c"
    break;

  case 193: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF ElementSelection  */
#line 2135 "asn1p_y.y"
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
#line 4687 "asn1p_y.c"
    break;

  case 194: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2145 "asn1p_y.y"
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
#line 4702 "asn1p_y.c"
    break;

  case 195: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2155 "asn1p_y.y"
                                                                                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->constraints = (yyvsp[-5].a_constr);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET_OF;
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyvsp[0].a_expr)->_lineno = (yyvsp[-4].a_int);
		(yyvsp[0].a_expr)->Identifier = (yyvsp[-3].tv_str);
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyvsp[0].a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyvsp[0].a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyvsp[0].a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 4721 "asn1p_y.c"
    break;

  case 196: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2169 "asn1p_y.y"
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
#line 4740 "asn1p_y.c"
    break;

  case 197: /* ConstructedType: TOK_ANY  */
#line 2183 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4751 "asn1p_y.c"
    break;

  case 198: /* ConstructedType: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 2189 "asn1p_y.y"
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
#line 4768 "asn1p_y.c"
    break;

  case 199: /* ConstructedType: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 2201 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4780 "asn1p_y.c"
    break;

  case 200: /* ComplexTypeReference: TOK_typereference  */
#line 2216 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4793 "asn1p_y.c"
    break;

  case 201: /* ComplexTypeReference: TOK_capitalreference  */
#line 2224 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4806 "asn1p_y.c"
    break;

  case 202: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 2232 "asn1p_y.y"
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
#line 4822 "asn1p_y.c"
    break;

  case 203: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 2243 "asn1p_y.y"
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
#line 4838 "asn1p_y.c"
    break;

  case 204: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2258 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4847 "asn1p_y.c"
    break;

  case 205: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2262 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4857 "asn1p_y.c"
    break;

  case 206: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2267 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4867 "asn1p_y.c"
    break;

  case 207: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2272 "asn1p_y.y"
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
#line 4891 "asn1p_y.c"
    break;

  case 208: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2297 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4900 "asn1p_y.c"
    break;

  case 209: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2301 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4909 "asn1p_y.c"
    break;

  case 210: /* ComplexTypeReference: TOK_typefromobject  */
#line 2309 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4918 "asn1p_y.c"
    break;

  case 211: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2313 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4927 "asn1p_y.c"
    break;

  case 212: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2317 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4936 "asn1p_y.c"
    break;

  case 213: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2324 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4949 "asn1p_y.c"
    break;

  case 214: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2332 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4961 "asn1p_y.c"
    break;

  case 216: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2345 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4970 "asn1p_y.c"
    break;

  case 217: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2350 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4979 "asn1p_y.c"
    break;

  case 218: /* FieldName: TOK_typefieldreference  */
#line 2359 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4989 "asn1p_y.c"
    break;

  case 219: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2364 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4999 "asn1p_y.c"
    break;

  case 220: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2369 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 5009 "asn1p_y.c"
    break;

  case 221: /* DefinedObjectClass: TOK_capitalreference  */
#line 2377 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 5019 "asn1p_y.c"
    break;

  case 222: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2383 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 5030 "asn1p_y.c"
    break;

  case 223: /* ValueAssignment: Identifier Type TOK_PPEQ TypedValue  */
#line 2398 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 5043 "asn1p_y.c"
    break;

  case 224: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ TypedValue  */
#line 2407 "asn1p_y.y"
                                                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 5057 "asn1p_y.c"
    break;

  case 226: /* Value: TOK_CONTAINING Value  */
#line 2420 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 5068 "asn1p_y.c"
    break;

  case 229: /* NonContainingValue: Identifier ':' Value  */
#line 2431 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 5081 "asn1p_y.c"
    break;

  case 230: /* $@5: %empty  */
#line 2439 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 5087 "asn1p_y.c"
    break;

  case 231: /* NonContainingValue: '{' $@5 Opaque  */
#line 2439 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 5098 "asn1p_y.c"
    break;

  case 232: /* SimpleValue: TOK_NULL  */
#line 2448 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 5108 "asn1p_y.c"
    break;

  case 233: /* SimpleValue: TOK_FALSE  */
#line 2453 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 5118 "asn1p_y.c"
    break;

  case 234: /* SimpleValue: TOK_TRUE  */
#line 2458 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 5128 "asn1p_y.c"
    break;

  case 239: /* ValueActuals: '{' ActualParameterList '}'  */
#line 2471 "asn1p_y.y"
                                    { (yyval.a_expr) = (yyvsp[-1].a_expr); }
#line 5134 "asn1p_y.c"
    break;

  case 240: /* ValueActuals: TOK_tuple  */
#line 2473 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		int i;
		checkmem((yyval.a_expr));
		for(i = 1; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(i ? (((yyvsp[0].a_int) >> 4) & 0x7) : ((yyvsp[0].a_int) & 0xf));
			checkmem(p->value);
			asn1p_expr_add((yyval.a_expr), p);
		}
	}
#line 5154 "asn1p_y.c"
    break;

  case 241: /* ValueActuals: TOK_quadruple  */
#line 2488 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		int i;
		checkmem((yyval.a_expr));
		for(i = 3; i >= 0; i--) {
			asn1p_expr_t *p = NEW_EXPR();
			checkmem(p);
			p->Identifier = strdup("?");
			p->expr_type = A1TC_REFERENCE;
			p->meta_type = AMT_VALUE;
			p->value = asn1p_value_fromint(((yyvsp[0].a_int) >> (i * 8)) & 0xff);
			checkmem(p->value);
			asn1p_expr_add((yyval.a_expr), p);
		}
	}
#line 5174 "asn1p_y.c"
    break;

  case 243: /* DefinedValue: TOK_valuefromobject  */
#line 2508 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5186 "asn1p_y.c"
    break;

  case 244: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2515 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5198 "asn1p_y.c"
    break;

  case 245: /* DefinedValue: IdentifierAsReference ValueActuals  */
#line 2523 "asn1p_y.y"
                                             {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[0].a_expr);
	}
#line 5208 "asn1p_y.c"
    break;

  case 246: /* DefinedValue: IdentifierAsReference ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2532 "asn1p_y.y"
                                                                             {
		asn1p_ref_t *ref = (yyvsp[-3].a_ref);
		checkmem(append_fields(ref, (yyvsp[0].a_ref)) == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5220 "asn1p_y.c"
    break;

  case 247: /* DefinedValue: TOK_typereference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2539 "asn1p_y.y"
                                                                                        {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5234 "asn1p_y.c"
    break;

  case 248: /* DefinedValue: TOK_capitalreference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2548 "asn1p_y.y"
                                                                                           {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5248 "asn1p_y.c"
    break;

  case 249: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2563 "asn1p_y.y"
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
#line 5267 "asn1p_y.c"
    break;

  case 250: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2577 "asn1p_y.y"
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
#line 5286 "asn1p_y.c"
    break;

  case 251: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2595 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5295 "asn1p_y.c"
    break;

  case 252: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2599 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5304 "asn1p_y.c"
    break;

  case 253: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2607 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 5314 "asn1p_y.c"
    break;

  case 254: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2612 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 5324 "asn1p_y.c"
    break;

  case 255: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2617 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 5334 "asn1p_y.c"
    break;

  case 256: /* Opaque: OpaqueFirstToken  */
#line 2624 "asn1p_y.y"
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
#line 5350 "asn1p_y.c"
    break;

  case 257: /* Opaque: Opaque TOK_opaque  */
#line 2635 "asn1p_y.y"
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
#line 5367 "asn1p_y.c"
    break;

  case 259: /* OpaqueFirstToken: Identifier  */
#line 2650 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 5376 "asn1p_y.c"
    break;

  case 260: /* BasicTypeId: TOK_NULL  */
#line 2656 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 5382 "asn1p_y.c"
    break;

  case 262: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2662 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 5388 "asn1p_y.c"
    break;

  case 263: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2663 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 5394 "asn1p_y.c"
    break;

  case 264: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2664 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 5400 "asn1p_y.c"
    break;

  case 265: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2665 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 5406 "asn1p_y.c"
    break;

  case 266: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2666 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 5412 "asn1p_y.c"
    break;

  case 267: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2667 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 5418 "asn1p_y.c"
    break;

  case 268: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2668 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 5424 "asn1p_y.c"
    break;

  case 269: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2669 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 5430 "asn1p_y.c"
    break;

  case 270: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2670 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 5436 "asn1p_y.c"
    break;

  case 271: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2671 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 5442 "asn1p_y.c"
    break;

  case 272: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2672 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 5448 "asn1p_y.c"
    break;

  case 273: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2673 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 5454 "asn1p_y.c"
    break;

  case 274: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2674 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 5460 "asn1p_y.c"
    break;

  case 275: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2675 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 5466 "asn1p_y.c"
    break;

  case 276: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2676 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 5472 "asn1p_y.c"
    break;

  case 279: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2685 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 5478 "asn1p_y.c"
    break;

  case 280: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2686 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 5484 "asn1p_y.c"
    break;

  case 281: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2687 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 5490 "asn1p_y.c"
    break;

  case 282: /* BuiltinType: BasicTypeId  */
#line 2691 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 5501 "asn1p_y.c"
    break;

  case 284: /* NamedBuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2701 "asn1p_y.y"
                                        {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5511 "asn1p_y.c"
    break;

  case 285: /* NamedBuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2706 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5521 "asn1p_y.c"
    break;

  case 286: /* NamedBuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2711 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5531 "asn1p_y.c"
    break;

  case 287: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2716 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5541 "asn1p_y.c"
    break;

  case 288: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2721 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5552 "asn1p_y.c"
    break;

  case 289: /* BasicString: TOK_BMPString  */
#line 2730 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 5558 "asn1p_y.c"
    break;

  case 290: /* BasicString: TOK_GeneralString  */
#line 2731 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 5567 "asn1p_y.c"
    break;

  case 291: /* BasicString: TOK_GraphicString  */
#line 2735 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 5576 "asn1p_y.c"
    break;

  case 292: /* BasicString: TOK_IA5String  */
#line 2739 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 5582 "asn1p_y.c"
    break;

  case 293: /* BasicString: TOK_ISO646String  */
#line 2740 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 5588 "asn1p_y.c"
    break;

  case 294: /* BasicString: TOK_NumericString  */
#line 2741 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5594 "asn1p_y.c"
    break;

  case 295: /* BasicString: TOK_PrintableString  */
#line 2742 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5600 "asn1p_y.c"
    break;

  case 296: /* BasicString: TOK_T61String  */
#line 2743 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5609 "asn1p_y.c"
    break;

  case 297: /* BasicString: TOK_TeletexString  */
#line 2747 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5615 "asn1p_y.c"
    break;

  case 298: /* BasicString: TOK_UniversalString  */
#line 2748 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5621 "asn1p_y.c"
    break;

  case 299: /* BasicString: TOK_UTF8String  */
#line 2749 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5627 "asn1p_y.c"
    break;

  case 300: /* BasicString: TOK_VideotexString  */
#line 2750 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5636 "asn1p_y.c"
    break;

  case 301: /* BasicString: TOK_VisibleString  */
#line 2754 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5642 "asn1p_y.c"
    break;

  case 302: /* BasicString: TOK_ObjectDescriptor  */
#line 2755 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5648 "asn1p_y.c"
    break;

  case 307: /* optConstraint: %empty  */
#line 2767 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5654 "asn1p_y.c"
    break;

  case 309: /* optManyConstraints: %empty  */
#line 2772 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5660 "asn1p_y.c"
    break;

  case 311: /* optSizeOrConstraint: %empty  */
#line 2777 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5666 "asn1p_y.c"
    break;

  case 313: /* optSizeOrConstraint: SizeConstraint  */
#line 2779 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5674 "asn1p_y.c"
    break;

  case 314: /* Constraint: '(' ConstraintSpec ')'  */
#line 2785 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5682 "asn1p_y.c"
    break;

  case 315: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2789 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		asn1p_value_free((yyvsp[-3].a_constr)->exception);
		(yyvsp[-3].a_constr)->exception = (yyvsp[-1].a_value);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
    }
#line 5694 "asn1p_y.c"
    break;

  case 317: /* ManyConstraints: ManyConstraints Constraint  */
#line 2800 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5706 "asn1p_y.c"
    break;

  case 321: /* ElementSetSpecs: "..."  */
#line 2814 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5715 "asn1p_y.c"
    break;

  case 323: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2819 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5726 "asn1p_y.c"
    break;

  case 324: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2825 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5739 "asn1p_y.c"
    break;

  case 326: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2837 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5747 "asn1p_y.c"
    break;

  case 328: /* Unions: Unions UnionMark Intersections  */
#line 2844 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5755 "asn1p_y.c"
    break;

  case 330: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2851 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5763 "asn1p_y.c"
    break;

  case 332: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2859 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5771 "asn1p_y.c"
    break;

  case 334: /* Elements: '(' ElementSetSpec ')'  */
#line 2866 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5784 "asn1p_y.c"
    break;

  case 335: /* SubtypeElements: SingleValue  */
#line 2877 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5795 "asn1p_y.c"
    break;

  case 336: /* SubtypeElements: ContainedSubtype  */
#line 2883 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5806 "asn1p_y.c"
    break;

  case 339: /* SubtypeElements: DefinedUntaggedType ':' TypedValue  */
#line 2896 "asn1p_y.y"
                                             {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5815 "asn1p_y.c"
    break;

  case 340: /* SubtypeElements: OpenTypeValueType ':' TypedValue  */
#line 2900 "asn1p_y.y"
                                           {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5824 "asn1p_y.c"
    break;

  case 341: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2908 "asn1p_y.y"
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
#line 5843 "asn1p_y.c"
    break;

  case 345: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2926 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5855 "asn1p_y.c"
    break;

  case 346: /* VSElementSetSpecs: "..."  */
#line 2936 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5864 "asn1p_y.c"
    break;

  case 348: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2941 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5875 "asn1p_y.c"
    break;

  case 349: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2947 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5888 "asn1p_y.c"
    break;

  case 350: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2956 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5899 "asn1p_y.c"
    break;

  case 352: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2966 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5907 "asn1p_y.c"
    break;

  case 354: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2973 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5915 "asn1p_y.c"
    break;

  case 356: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2980 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5923 "asn1p_y.c"
    break;

  case 358: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2987 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5931 "asn1p_y.c"
    break;

  case 360: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2994 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5944 "asn1p_y.c"
    break;

  case 362: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 3006 "asn1p_y.y"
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
#line 5959 "asn1p_y.c"
    break;

  case 363: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 3020 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5967 "asn1p_y.c"
    break;

  case 364: /* SizeConstraint: TOK_SIZE Constraint  */
#line 3025 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5975 "asn1p_y.c"
    break;

  case 365: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 3030 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5985 "asn1p_y.c"
    break;

  case 366: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 3035 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5999 "asn1p_y.c"
    break;

  case 367: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 3047 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 6011 "asn1p_y.c"
    break;

  case 369: /* LowerEndValue: TOK_MIN  */
#line 3057 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 6020 "asn1p_y.c"
    break;

  case 371: /* UpperEndValue: TOK_MAX  */
#line 3064 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 6029 "asn1p_y.c"
    break;

  case 374: /* TypedValue: DefinedUntaggedType ':' TypedValue  */
#line 3074 "asn1p_y.y"
                                             {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 6038 "asn1p_y.c"
    break;

  case 375: /* TypedValue: OpenTypeValueType ':' TypedValue  */
#line 3078 "asn1p_y.y"
                                           {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 6047 "asn1p_y.c"
    break;

  case 376: /* OpenTypeValueType: BasicTypeIdNotNull optManyConstraints  */
#line 3086 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[-1].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6059 "asn1p_y.c"
    break;

  case 378: /* OpenTypeValueType: TOK_NULL  */
#line 3094 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_BASIC_NULL;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 6070 "asn1p_y.c"
    break;

  case 379: /* WrittenType: NamedBuiltinType optManyConstraints  */
#line 3107 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6079 "asn1p_y.c"
    break;

  case 380: /* WrittenType: ConstructedType optManyConstraints  */
#line 3111 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		if((yyval.a_expr)->constraints)
			asn1p_constraint_free((yyvsp[0].a_constr));
		else
			(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6091 "asn1p_y.c"
    break;

  case 381: /* WrittenType: Tag optTag UntaggedType  */
#line 3118 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 6103 "asn1p_y.c"
    break;

  case 382: /* BitStringValue: TOK_bstring  */
#line 3128 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 6113 "asn1p_y.c"
    break;

  case 383: /* BitStringValue: TOK_hstring  */
#line 3133 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 6123 "asn1p_y.c"
    break;

  case 384: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 3141 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6133 "asn1p_y.c"
    break;

  case 385: /* ContainedSubtype: DefinedUntaggedType  */
#line 3147 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6143 "asn1p_y.c"
    break;

  case 386: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 3153 "asn1p_y.y"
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
#line 6158 "asn1p_y.c"
    break;

  case 387: /* ContainedSubtype: WrittenType  */
#line 3163 "asn1p_y.y"
                  {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6168 "asn1p_y.c"
    break;

  case 388: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 3175 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 6176 "asn1p_y.c"
    break;

  case 389: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 3178 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6186 "asn1p_y.c"
    break;

  case 393: /* FullSpecification: '{' TypeConstraints '}'  */
#line 3186 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 6192 "asn1p_y.c"
    break;

  case 394: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 3188 "asn1p_y.y"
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
#line 6209 "asn1p_y.c"
    break;

  case 395: /* TypeConstraints: NamedConstraint  */
#line 3201 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 6219 "asn1p_y.c"
    break;

  case 396: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 3206 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 6228 "asn1p_y.c"
    break;

  case 397: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 3212 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 6241 "asn1p_y.c"
    break;

  case 398: /* optPresenceConstraint: %empty  */
#line 3226 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 6247 "asn1p_y.c"
    break;

  case 399: /* optPresenceConstraint: PresenceConstraint  */
#line 3227 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 6253 "asn1p_y.c"
    break;

  case 400: /* PresenceConstraint: TOK_PRESENT  */
#line 3231 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 6261 "asn1p_y.c"
    break;

  case 401: /* PresenceConstraint: TOK_ABSENT  */
#line 3234 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 6269 "asn1p_y.c"
    break;

  case 402: /* PresenceConstraint: TOK_OPTIONAL  */
#line 3237 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 6277 "asn1p_y.c"
    break;

  case 406: /* $@6: %empty  */
#line 3252 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 6283 "asn1p_y.c"
    break;

  case 407: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@6 Opaque  */
#line 3252 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 6296 "asn1p_y.c"
    break;

  case 408: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 3263 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 6309 "asn1p_y.c"
    break;

  case 409: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 3271 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6320 "asn1p_y.c"
    break;

  case 410: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 3277 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6334 "asn1p_y.c"
    break;

  case 411: /* ConstraintRangeSpec: ".."  */
#line 3289 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 6340 "asn1p_y.c"
    break;

  case 412: /* ConstraintRangeSpec: ".." '<'  */
#line 3290 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 6346 "asn1p_y.c"
    break;

  case 413: /* ConstraintRangeSpec: '<' ".."  */
#line 3291 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 6352 "asn1p_y.c"
    break;

  case 414: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 3292 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 6358 "asn1p_y.c"
    break;

  case 415: /* TableConstraint: SimpleTableConstraint  */
#line 3295 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6366 "asn1p_y.c"
    break;

  case 416: /* TableConstraint: ComponentRelationConstraint  */
#line 3298 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6374 "asn1p_y.c"
    break;

  case 417: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 3307 "asn1p_y.y"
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
#line 6392 "asn1p_y.c"
    break;

  case 418: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 3321 "asn1p_y.y"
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
#line 6413 "asn1p_y.c"
    break;

  case 419: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 3340 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 6421 "asn1p_y.c"
    break;

  case 420: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 3348 "asn1p_y.y"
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
#line 6448 "asn1p_y.c"
    break;

  case 421: /* AtNotationList: AtNotationElement  */
#line 3373 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 6459 "asn1p_y.c"
    break;

  case 422: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 3379 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 6472 "asn1p_y.c"
    break;

  case 423: /* AtNotationElement: '@' ComponentIdList  */
#line 3393 "asn1p_y.y"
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
#line 6488 "asn1p_y.c"
    break;

  case 424: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3404 "asn1p_y.y"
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
#line 6505 "asn1p_y.c"
    break;

  case 425: /* ComponentIdList: Identifier  */
#line 3420 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6513 "asn1p_y.c"
    break;

  case 426: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3423 "asn1p_y.y"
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
#line 6529 "asn1p_y.c"
    break;

  case 427: /* optMarker: %empty  */
#line 3443 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 6538 "asn1p_y.c"
    break;

  case 428: /* optMarker: Marker  */
#line 3447 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 6544 "asn1p_y.c"
    break;

  case 429: /* Marker: TOK_OPTIONAL  */
#line 3451 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 6553 "asn1p_y.c"
    break;

  case 430: /* Marker: TOK_DEFAULT Value  */
#line 3455 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 6562 "asn1p_y.c"
    break;

  case 431: /* Marker: TOK_DEFAULT DefinedUntaggedType ':' TypedValue  */
#line 3463 "asn1p_y.y"
                                                         {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6573 "asn1p_y.c"
    break;

  case 432: /* Marker: TOK_DEFAULT OpenTypeValueType ':' TypedValue  */
#line 3469 "asn1p_y.y"
                                                       {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6584 "asn1p_y.c"
    break;

  case 433: /* IdentifierList: IdentifierElement  */
#line 3478 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6594 "asn1p_y.c"
    break;

  case 434: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3483 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6603 "asn1p_y.c"
    break;

  case 435: /* IdentifierElement: Identifier  */
#line 3489 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 6615 "asn1p_y.c"
    break;

  case 436: /* NamedNumberList: NamedNumber  */
#line 3498 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6625 "asn1p_y.c"
    break;

  case 437: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3503 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6634 "asn1p_y.c"
    break;

  case 438: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3510 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6647 "asn1p_y.c"
    break;

  case 439: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3518 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6660 "asn1p_y.c"
    break;

  case 440: /* NamedBitList: NamedBit  */
#line 3528 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6670 "asn1p_y.c"
    break;

  case 441: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3533 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6679 "asn1p_y.c"
    break;

  case 442: /* NamedBit: Identifier '(' "number" ')'  */
#line 3540 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 6692 "asn1p_y.c"
    break;

  case 443: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3548 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6705 "asn1p_y.c"
    break;

  case 444: /* Enumerations: UniverationList  */
#line 3558 "asn1p_y.y"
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
#line 6723 "asn1p_y.c"
    break;

  case 445: /* UniverationList: UniverationElement  */
#line 3573 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6733 "asn1p_y.c"
    break;

  case 446: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3578 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6742 "asn1p_y.c"
    break;

  case 447: /* UniverationElement: Identifier  */
#line 3585 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6754 "asn1p_y.c"
    break;

  case 448: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3592 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6767 "asn1p_y.c"
    break;

  case 449: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3600 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6780 "asn1p_y.c"
    break;

  case 450: /* UniverationElement: SignedNumber  */
#line 3608 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6792 "asn1p_y.c"
    break;

  case 451: /* UniverationElement: "..."  */
#line 3615 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6805 "asn1p_y.c"
    break;

  case 452: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3624 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->exception = (yyvsp[0].a_value);
	}
#line 6819 "asn1p_y.c"
    break;

  case 453: /* SignedNumber: "number"  */
#line 3636 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6828 "asn1p_y.c"
    break;

  case 454: /* SignedNumber: "negative number"  */
#line 3640 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6837 "asn1p_y.c"
    break;

  case 455: /* RealValue: TOK_realnumber  */
#line 3647 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6846 "asn1p_y.c"
    break;

  case 456: /* optTag: %empty  */
#line 3678 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6852 "asn1p_y.c"
    break;

  case 457: /* optTag: Tag optTag  */
#line 3679 "asn1p_y.y"
                 {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        if(tag_around(&(yyval.a_prefix).tag, &(yyvsp[-1].a_tag))) YYABORT;
    }
#line 6861 "asn1p_y.c"
    break;

  case 458: /* optTag: TOK_jer_base64 optTag  */
#line 3683 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6871 "asn1p_y.c"
    break;

  case 459: /* optTag: TOK_jer_instruction optTag  */
#line 3688 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6881 "asn1p_y.c"
    break;

  case 460: /* Tag: TagTypeValue TagPlicit  */
#line 3696 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6890 "asn1p_y.c"
    break;

  case 461: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3703 "asn1p_y.y"
                                    {
		memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag)));
		(yyval.a_tag).tag_class = (yyvsp[-2].a_tag).tag_class;
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6900 "asn1p_y.c"
    break;

  case 462: /* TagTypeValue: '[' TagClass DefinedValue ']'  */
#line 3709 "asn1p_y.y"
                                        {
		memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag)));
		(yyval.a_tag).tag_class = (yyvsp[-2].a_tag).tag_class;
		(yyval.a_tag).number_ref = (yyvsp[-1].a_value);
	}
#line 6910 "asn1p_y.c"
    break;

  case 463: /* TagClass: %empty  */
#line 3716 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6916 "asn1p_y.c"
    break;

  case 464: /* TagClass: TOK_UNIVERSAL  */
#line 3717 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6922 "asn1p_y.c"
    break;

  case 465: /* TagClass: TOK_APPLICATION  */
#line 3718 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6928 "asn1p_y.c"
    break;

  case 466: /* TagClass: TOK_PRIVATE  */
#line 3719 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6934 "asn1p_y.c"
    break;

  case 467: /* TagPlicit: %empty  */
#line 3723 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6940 "asn1p_y.c"
    break;

  case 468: /* TagPlicit: TOK_IMPLICIT  */
#line 3724 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6946 "asn1p_y.c"
    break;

  case 469: /* TagPlicit: TOK_EXPLICIT  */
#line 3725 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6952 "asn1p_y.c"
    break;

  case 470: /* TypeRefName: TOK_typereference  */
#line 3729 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6961 "asn1p_y.c"
    break;

  case 471: /* TypeRefName: TOK_capitalreference  */
#line 3733 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6970 "asn1p_y.c"
    break;

  case 472: /* optIdentifier: %empty  */
#line 3741 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6976 "asn1p_y.c"
    break;

  case 473: /* optIdentifier: Identifier  */
#line 3742 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6984 "asn1p_y.c"
    break;

  case 474: /* Identifier: "identifier"  */
#line 3748 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6993 "asn1p_y.c"
    break;

  case 475: /* IdentifierAsReference: Identifier  */
#line 3755 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 7003 "asn1p_y.c"
    break;

  case 476: /* IdentifierAsValue: IdentifierAsReference  */
#line 3762 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 7011 "asn1p_y.c"
    break;


#line 7015 "asn1p_y.c"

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

#line 3766 "asn1p_y.y"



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

/* Appends the field names to ref and frees them. */
static int
append_fields(asn1p_ref_t *ref, asn1p_ref_t *fields) {
	size_t i;
	for(i = 0; i < fields->comp_count; i++)
		if(asn1p_ref_add_component(ref, fields->components[i].name,
				fields->components[i].lex_type))
			return -1;
	asn1p_ref_free(fields);
	return 0;
}

/*
 * The type "name{actuals}.&field": base is the reference of the name ("PS",
 * "PC", "M.PS"), or NULL when fields has the name already.  A class of
 * another module goes to via_module, as in "M.CL.&f".
 */
static asn1p_expr_t *
field_of_actuals(asn1p_ref_t *base, asn1p_ref_t *fields,
		asn1p_expr_t *actuals) {
	asn1p_expr_t *expr = NEW_EXPR();
	if(!expr) return NULL;
	if(base) {
		if(base->comp_count == 2
		   && !strpbrk(base->components[1].name,
				"abcdefghijklmnopqrstuvwxyz")) {
			base->via_module = strdup(base->components[0].name);
			if(!base->via_module) return NULL;
			free(base->components[0].name);
			base->components[0] = base->components[1];
			base->components[0].lex_type = RLT_CAPITALS;
			base->comp_count = 1;
		}
		if(append_fields(base, fields)) return NULL;
		fields = base;
	}
	expr->reference = fields;
	expr->rhs_pspecs = actuals;
	expr->expr_type = A1TC_REFERENCE;
	expr->meta_type = AMT_TYPEREF;
	return expr;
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
/* Type ":" Value (X.681 14.6) */
static asn1p_value_t *
open_type_value(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_value_t *v = asn1p_value_fromint(0);

	if(!v) return NULL;
	v->type = ATV_OPEN_TYPE;
	memset(&v->value, 0, sizeof(v->value));
	v->value.open_type.type = asn1p_value_fromtype(type);
	v->value.open_type.value = value;
	asn1p_expr_free(type);
	return v->value.open_type.type ? v : NULL;
}

/* The same as an actual parameter */
static asn1p_expr_t *
open_type_actual(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_expr_t *e = NEW_EXPR();

	if(!e) return NULL;
	e->Identifier = strdup("?");
	e->expr_type = A1TC_REFERENCE;
	e->meta_type = AMT_VALUE;
	e->value = open_type_value(type, value);
	return e->value ? e : NULL;
}

/* The same as a single value of a constraint */
static asn1p_constraint_t *
open_type_value_element(asn1p_expr_t *type, asn1p_value_t *value) {
	asn1p_constraint_t *ct = asn1p_constraint_new(yylineno, currentModule);

	if(!ct) return NULL;
	ct->type = ACT_EL_VALUE;
	ct->value = open_type_value(type, value);
	return ct->value ? ct : NULL;
}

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
	if(asn1p_quiet) return -1;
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
	if(asn1p_quiet) return -1;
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

/*
 * Puts the tag "outer", written before "tag", around it. A tag before a tag
 * (X.680 31.2.1): the Type of the outer one is a tagged type, so it takes the
 * default of the module (31.2.7).
 */
static int
tag_around(struct asn1p_type_tag_s *tag, struct asn1p_type_tag_s *outer) {
	if(tag->tag_class != TC_NOCLASS && outer->tag_mode == TM_DEFAULT) {
		outer->tag_mode = (currentModule->module_flags
				& (MSF_IMPLICIT_TAGS | MSF_AUTOMATIC_TAGS))
			? TM_IMPLICIT : TM_EXPLICIT;
	}
	if(asn1p_tag_wrap(tag, outer)) {
		fprintf(stderr, "FATAL: %s:%d: more than %d tags on one type "
			"are not supported\n", ASN_FILENAME, yylineno,
			ASN1P_INNER_TAGS_MAX + 1);
		return -1;
	}
	return 0;
}

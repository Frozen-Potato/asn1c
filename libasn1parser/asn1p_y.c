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


#line 246 "asn1p_y.c"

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
#define YYLAST   2420

/* YYNTOKENS -- Number of terminals.  */
#define YYNTOKENS  139
/* YYNNTS -- Number of nonterminals.  */
#define YYNNTS  172
/* YYNRULES -- Number of rules.  */
#define YYNRULES  473
/* YYNSTATES -- Number of states.  */
#define YYNSTATES  798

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
       0,   524,   524,   527,   533,   538,   555,   560,   555,   587,
     588,   592,   595,   601,   607,   616,   620,   624,   634,   635,
     644,   647,   656,   659,   662,   665,   669,   692,   693,   702,
     715,   718,   735,   743,   758,   766,   772,   784,   797,   798,
     801,   807,   813,   814,   817,   822,   829,   830,   843,   848,
     856,   872,   873,   886,   901,   906,   913,   919,   925,   931,
     941,   942,   954,   957,   960,   968,   973,   980,   986,   992,
     998,  1007,  1010,  1020,  1050,  1060,  1073,  1085,  1091,  1099,
    1107,  1133,  1166,  1173,  1190,  1197,  1206,  1217,  1230,  1235,
    1240,  1245,  1251,  1260,  1265,  1272,  1273,  1274,  1281,  1289,
    1297,  1311,  1311,  1340,  1341,  1344,  1349,  1356,  1370,  1371,
    1375,  1383,  1391,  1397,  1403,  1411,  1417,  1422,  1433,  1456,
    1467,  1479,  1485,  1491,  1495,  1498,  1505,  1515,  1516,  1520,
    1527,  1537,  1547,  1558,  1571,  1587,  1613,  1642,  1655,  1666,
    1678,  1689,  1701,  1724,  1736,  1749,  1750,  1757,  1777,  1785,
    1802,  1803,  1810,  1809,  1818,  1822,  1829,  1833,  1842,  1846,
    1852,  1860,  1876,  1877,  1879,  1884,  1890,  1897,  1897,  1904,
    1909,  1921,  1930,  1952,  1974,  1999,  2010,  2014,  2021,  2040,
    2041,  2044,  2045,  2049,  2055,  2061,  2067,  2077,  2087,  2101,
    2115,  2125,  2135,  2149,  2163,  2169,  2181,  2196,  2204,  2212,
    2223,  2238,  2242,  2247,  2252,  2277,  2281,  2289,  2293,  2297,
    2304,  2312,  2321,  2325,  2330,  2339,  2344,  2349,  2357,  2363,
    2378,  2387,  2399,  2400,  2409,  2410,  2411,  2419,  2419,  2428,
    2433,  2438,  2443,  2444,  2445,  2446,  2451,  2453,  2468,  2486,
    2488,  2495,  2503,  2512,  2519,  2528,  2543,  2557,  2575,  2579,
    2587,  2592,  2597,  2604,  2615,  2629,  2630,  2636,  2637,  2642,
    2643,  2644,  2645,  2646,  2647,  2648,  2649,  2650,  2651,  2652,
    2653,  2654,  2655,  2656,  2657,  2658,  2665,  2666,  2667,  2671,
    2677,  2681,  2686,  2691,  2696,  2701,  2710,  2711,  2715,  2719,
    2720,  2721,  2722,  2723,  2727,  2728,  2729,  2730,  2734,  2735,
    2742,  2742,  2743,  2743,  2747,  2748,  2752,  2753,  2757,  2758,
    2759,  2765,  2769,  2778,  2779,  2788,  2788,  2790,  2793,  2797,
    2798,  2804,  2815,  2816,  2822,  2823,  2829,  2830,  2837,  2838,
    2844,  2845,  2856,  2862,  2868,  2869,  2875,  2879,  2887,  2901,
    2902,  2903,  2905,  2915,  2919,  2920,  2926,  2935,  2944,  2945,
    2951,  2952,  2958,  2959,  2965,  2966,  2972,  2973,  2984,  2985,
    2999,  3004,  3009,  3014,  3026,  3035,  3036,  3042,  3043,  3048,
    3052,  3053,  3057,  3065,  3072,  3073,  3086,  3090,  3097,  3107,
    3112,  3120,  3126,  3132,  3142,  3154,  3157,  3163,  3164,  3164,
    3165,  3167,  3180,  3185,  3191,  3205,  3206,  3210,  3213,  3216,
    3224,  3225,  3226,  3231,  3230,  3242,  3250,  3256,  3268,  3269,
    3270,  3271,  3274,  3277,  3286,  3300,  3319,  3327,  3352,  3358,
    3372,  3383,  3399,  3402,  3422,  3426,  3430,  3434,  3442,  3448,
    3457,  3462,  3468,  3477,  3482,  3489,  3497,  3507,  3512,  3519,
    3527,  3537,  3552,  3557,  3564,  3571,  3579,  3587,  3594,  3603,
    3615,  3619,  3626,  3657,  3658,  3662,  3667,  3675,  3682,  3688,
    3695,  3696,  3697,  3698,  3702,  3703,  3704,  3708,  3712,  3720,
    3721,  3727,  3734,  3741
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

#define YYPACT_NINF (-655)

#define yypact_value_is_default(Yyn) \
  ((Yyn) == YYPACT_NINF)

#define YYTABLE_NINF (-469)

#define yytable_value_is_error(Yyn) \
  0

/* YYPACT[STATE-NUM] -- Index in YYTABLE of the portion describing
   STATE-NUM.  */
static const yytype_int16 yypact[] =
{
      64,  -655,  -655,   483,    40,   483,  -655,  -655,   483,  -655,
    -655,   -73,   114,    53,  -655,  -655,  -655,  -655,   130,  -655,
     -23,   570,  -655,  -655,    97,    75,    88,    94,    55,   108,
     242,   570,  -655,   144,  -655,  -655,  -655,  -655,  -655,   244,
    -655,  -655,  -655,   199,   200,   229,  -655,   231,  -655,   174,
    -655,   448,  -655,   192,   198,  -655,   341,  2226,  -655,  -655,
    -655,   238,   226,   228,  -655,   241,   238,  -655,   -34,  -655,
     251,   274,  -655,   387,  -655,  -655,  -655,  -655,  -655,  -655,
    -655,  -655,  -655,  -655,  -655,  -655,  -655,  2226,  -655,  -655,
    -655,  -655,  -655,   120,   418,  -655,  -655,  -655,  -655,  -655,
     483,   238,   294,   297,   302,  -655,   488,   314,   474,   474,
    2027,   -13,   454,  -655,  -655,  2309,   474,   131,  2027,   495,
      46,  -655,  -655,  -655,  -655,   375,  -655,  -655,   447,  -655,
     474,  -655,  -655,   160,   135,   216,   390,   460,   422,  -655,
     428,   403,  -655,  -655,  -655,   452,   416,  -655,  -655,   468,
     427,  -655,   491,   466,  -655,  -655,   -62,   161,  -655,  -655,
    -655,  -655,    87,  -655,   431,   439,  -655,  -655,   380,  -655,
    -655,  -655,  -655,  -655,  -655,  2309,  -655,  -655,  -655,  -655,
     672,   459,   467,   481,  -655,   607,  -655,  -655,  -655,   209,
    1729,  -655,  -655,   508,   160,   584,  -655,  -655,  -655,  -655,
    1833,   494,   795,   859,    39,   601,   513,  -655,   438,  -655,
      79,   385,   633,  -655,  -655,   439,   333,   967,   564,  -655,
    -655,   333,   578,   100,  2027,   238,  -655,  -655,   439,   533,
     537,  1833,   563,   548,  -655,   555,   566,   575,   583,  -655,
     160,  -655,  1094,  -655,   590,   447,  -655,  -655,  -655,  -655,
    -655,  -655,  -655,  -655,   589,   598,   844,  -655,   602,  -655,
    -655,   439,   610,   439,  -655,  -655,  -655,  -655,  -655,   439,
     439,  -655,   612,  -655,  -655,  -655,  -655,   474,   616,   741,
    -655,  -655,   711,   273,   288,  -655,   314,   640,  -655,   304,
    -655,  -655,  -655,  -655,  -655,   474,   637,   656,  -655,   160,
     645,   647,  -655,  -655,   655,  -655,  -655,  -655,  -655,   160,
     658,   659,   655,  -655,  -655,   351,  -655,  -655,   633,   633,
     664,   383,  -655,  -655,  -655,  -655,  -655,   447,   665,   675,
     677,  -655,  -655,   685,   682,   688,  -655,   407,  -655,   694,
    -655,   742,   696,   697,  -655,  -655,   -14,   -14,   447,   698,
     718,   799,   447,   800,   439,   447,  -655,   154,   822,   684,
    -655,   483,  1348,   704,  -655,   439,   -77,  -655,  -655,   708,
     629,   642,  -655,   726,  -655,  -655,  -655,  -655,  -655,   -10,
       2,   710,   713,  -655,  -655,  -655,   722,  -655,  -655,   723,
    -655,   845,   731,   845,   488,   867,  -655,  -655,  -655,  -655,
     501,   656,   238,  -655,   316,   633,  -655,   740,   760,   844,
     754,  1221,  -655,   763,   761,   629,   642,  -655,   777,  -655,
     447,   892,   855,   753,  -655,  -655,   608,  -655,  1729,  -655,
    -655,  -655,  1729,  2309,   844,  -655,   357,  -655,   447,  -655,
     -14,   439,   -14,   194,   -14,   538,   791,   791,   194,   -14,
     785,   584,   608,  -655,  1833,  2163,   844,   655,   766,   656,
     656,   656,   767,   656,   656,  -655,   633,  -655,   504,  -655,
     772,  1935,  -655,   191,  2309,   439,  -655,  -655,  1935,  -655,
      79,   873,   628,   717,  -655,   633,   873,   474,  -655,    51,
    1729,  -655,  -655,  -655,  -655,   -14,   -14,   656,  1602,   775,
     851,   844,  -655,  -655,  -655,  -655,  -655,   439,   778,   169,
     776,  1729,   773,  -655,  1935,   787,  -655,  -655,  1602,  -655,
    -655,  1602,  1602,   771,   792,  2131,  1729,   779,   779,   781,
    -655,   474,   899,  -655,  -655,   474,   899,  -655,  -655,   459,
     783,   655,  -655,  -655,  -655,   547,   558,   656,  1475,  -655,
    1221,   784,  -655,   796,  1475,  1475,  1475,  -655,  1729,  -655,
     912,  -655,  -655,  -655,  -655,  -655,  -655,  1833,   631,   107,
    -655,  -655,   439,  -655,   738,  -655,  -655,   -14,   -71,  -655,
     -14,   -14,  -655,  -655,   823,  -655,  -655,  -655,   912,  -655,
    -655,  -655,   656,   655,   655,  -655,   656,   655,   655,  -655,
    -655,   633,   690,  -655,   789,   790,  -655,  -655,   474,   910,
    -655,  -655,  -655,  -655,  -655,   797,   801,  -655,   802,   804,
    -655,   910,  -655,   806,  -655,   807,  -655,  -655,   655,  -655,
    -655,   893,  -655,  -655,  -655,    50,  -655,  -655,  -655,  -655,
     483,  -655,  -655,   805,   810,   642,  -655,  -655,  -655,   808,
    -655,  -655,  -655,  -655,     1,   507,  -655,   532,   899,  -655,
     474,   781,  -655,  -655,   474,  -655,  -655,  1833,   811,  1833,
     812,   655,  -655,  -655,  -655,   815,   642,  -655,  -655,  -655,
    -655,   540,   817,   655,  -655,  -655,  -655,  -655,   -14,  -655,
    -655,   816,   655,   655,  -655,   821,   824,   844,   844,  2163,
     818,   438,  -655,  -655,  -655,  -655,   464,  1729,  1729,   608,
     844,   825,   549,  -655,  -655,   439,   827,  -655,  1348,  -655,
     633,   820,  -655,  -655,   779,  -655,  -655,  -655,  -655,   899,
    -655,   899,   569,   656,   586,   656,  1221,  -655,   656,  -655,
    -655,  -655,  -655,  -655,  -655,   826,  -655,    19,  -655,    31,
    -655,  -655,   912,  -655,   633,  -655,   633,   177,  -655,  -655,
    -655,   820,   633,  -655,  -655,  -655,   783,   655,   783,   655,
    -655,   655,   158,   844,  -655,   438,  -655,   588,  -655,  -655,
    -655,  -655,  -655,  -655,  -655,  -655,  -655,   158,   136,  -655,
    -655,  -655,  -655,  -655,   309,  -655,  -655,  -655
};

/* YYDEFACT[STATE-NUM] -- Default reduction number in state STATE-NUM.
   Performed when YYTABLE does not specify something else to do.  Zero
   means the default is an error.  */
static const yytype_int16 yydefact[] =
{
       0,   467,   468,     0,     0,     3,     4,     6,     2,     1,
       5,     9,     0,     0,    10,   471,    17,    12,     0,    13,
      15,    18,    11,    14,     0,     0,     0,     0,     0,     0,
       0,    19,    20,     0,    26,    24,    22,    25,    23,     0,
      21,    16,     7,    60,     0,     0,    28,    38,    61,     0,
      64,     0,    65,    67,    69,     8,    42,     0,    39,    63,
      62,     0,     0,     0,    41,     0,    43,    44,     0,    54,
      56,    58,   286,     0,   287,   288,   289,   290,   291,   299,
     292,   293,   294,   295,   296,   297,   298,    29,    30,    34,
      32,    33,    37,   453,   453,    66,    68,    70,    40,    45,
       0,     0,     0,     0,    36,    31,   453,     0,   453,   453,
       0,   460,     0,   168,   167,     0,   453,   464,     0,     0,
      46,    55,    57,    59,    35,     0,    83,    82,   453,   455,
     453,   456,   207,     0,   197,   198,     0,   194,     0,   259,
       0,     0,   270,   272,   273,     0,   277,   264,   268,     0,
     276,   257,     0,     0,   260,   263,   308,   308,   269,   271,
     267,   180,     0,    86,     0,   306,   179,   182,    74,   279,
     258,   275,   181,   280,   274,     0,    88,   462,   463,   461,
       0,     0,   197,   198,   171,   454,   466,   465,   457,     0,
       0,    50,    47,    51,    48,     0,   169,   454,   237,   238,
       0,     0,     0,     0,     0,     0,   278,   266,   453,   265,
       0,     0,     0,   262,   261,     0,   453,     0,     0,   309,
     310,   453,     0,   453,     0,     0,   173,   313,   307,    80,
      81,     0,     0,     0,   240,     0,     0,     0,     0,   472,
     473,   239,     0,    72,     0,   453,   379,   250,   380,   450,
     451,   452,   251,   252,   197,   198,     0,   230,   229,   231,
     227,   306,     0,   306,   370,   222,   224,   225,   234,   306,
     306,   220,     0,   374,   235,   232,   233,   453,   472,     0,
      53,    49,   453,   453,     0,   129,   471,   229,   101,     0,
      93,    96,    95,    98,    99,   453,   472,     0,   208,     0,
     467,   468,   213,   214,   201,   210,   212,   199,   209,     0,
     467,   468,   204,   200,   285,     0,   430,   432,     0,     0,
     160,     0,   116,   124,   123,   125,   175,   453,   448,     0,
     441,   442,   447,   444,   197,   198,   196,     0,   433,     0,
     361,     0,     0,   104,   105,   115,   424,   424,   453,   471,
       0,     0,   453,     0,     0,   453,   366,     0,     0,     0,
     318,   227,     0,   382,   369,   306,     0,   315,   317,   319,
     322,   324,   326,   328,   330,   334,   335,   340,   341,     0,
     332,     0,   384,   333,   339,   316,   400,   402,   401,   412,
     413,   469,     0,   469,   453,     0,    87,    90,    89,   314,
       0,     0,     0,   458,     0,     0,   459,   242,     0,     0,
     343,     0,   358,     0,   344,   348,   350,   352,   354,   356,
     453,     0,     0,     0,   229,   223,     0,   172,     0,   377,
     373,   376,     0,     0,     0,    52,   218,   215,   453,   132,
     424,   145,   424,   424,   424,   218,   127,   127,   424,   424,
     150,     0,     0,   236,     0,     0,     0,    77,     0,     0,
       0,     0,     0,     0,     0,   284,     0,   195,     0,   437,
       0,     0,   183,   453,     0,   306,   122,   121,     0,   282,
       0,     0,     0,     0,   281,     0,     0,   453,   184,   453,
       0,   426,   112,   425,   113,   424,   424,     0,     0,     0,
     405,     0,   360,   381,   362,   363,   342,     0,     0,     0,
       0,     0,   383,   311,     0,     0,   300,   301,     0,   302,
     303,     0,     0,   408,     0,     0,     0,     0,     0,   471,
     186,   453,   470,   185,   190,   453,   470,    85,    84,     0,
      75,    76,    92,    91,   241,   246,   247,     0,     0,   359,
       0,     0,    71,     0,     0,     0,     0,   170,     0,   255,
     228,   253,   256,   371,   372,   378,   226,     0,     0,   424,
     133,   143,   146,   141,     0,   140,   144,   424,   127,   128,
     424,   424,   138,   139,     0,   126,   151,   130,   102,    94,
      97,   100,     0,   203,   205,   211,     0,   202,   206,   431,
     283,     0,     0,   161,     0,     0,   162,   163,   453,   108,
     117,   178,   174,   449,   443,     0,     0,   434,     0,     0,
     114,   108,   106,     0,   427,     0,   111,   110,   338,   323,
     403,     0,   406,   387,   385,     0,   386,   388,   389,   414,
       0,   331,   336,     0,   320,   325,   327,   329,   409,   410,
     368,   364,   367,   337,     0,     0,   418,     0,   175,   175,
     453,     0,   187,   175,   453,   191,    73,     0,     0,     0,
       0,   243,   349,   347,   357,   345,   351,   353,   355,   221,
     254,     0,   219,   147,   142,   216,   217,   135,   424,   137,
     134,     0,    78,    79,   438,     0,     0,     0,     0,     0,
       0,   453,   446,   445,   436,   435,   453,     0,     0,     0,
       0,     0,     0,   392,   473,   304,     0,   312,     0,   411,
       0,   420,   422,   417,     0,   416,   177,   176,   189,   454,
     193,   454,     0,     0,     0,     0,     0,   149,     0,   136,
     152,   439,   440,   165,   164,     0,   109,     0,   119,     0,
     428,   429,   404,   407,     0,   390,     0,   395,   305,   415,
     321,   421,     0,   419,   188,   192,   248,   244,   249,   245,
     346,   148,     0,     0,   118,   453,   107,     0,   393,   398,
     399,   397,   394,   396,   423,   156,   157,     0,     0,   154,
     158,   166,   120,   391,     0,   153,   155,   159
};

/* YYPGOTO[NTERM-NUM].  */
static const yytype_int16 yypgoto[] =
{
    -655,  -655,   925,   225,  -655,  -655,  -655,   835,  -655,   939,
    -655,  -655,   927,  -655,  -655,  -655,   874,  -655,  -655,  -655,
    -655,  -655,  -655,  -655,   894,  -655,   861,  -655,  -655,  -655,
     902,   425,  -655,   -96,  -655,   847,   743,  -228,   514,  -655,
     748,   265,   352,   485,  -655,  -655,  -453,   596,  -429,  -655,
     521,   714,  -655,  -655,  -655,  -655,   204,  -654,  -170,  -437,
     489,  -173,  -655,  -188,  -105,  -138,  -655,   -84,  -294,   519,
    -655,   -87,   788,   -47,   542,  -240,   715,   725,  -655,    56,
     271,  -655,  -144,  -108,   245,  -655,  -431,  -655,  -655,   230,
    -655,  -655,    37,    23,   579,  -405,  -655,  -196,   849,   -85,
     -56,  -655,  -655,  -655,  -361,  -655,   493,   498,  -459,  -201,
    -655,  -402,  -655,   458,   461,  -448,  -655,  -655,   625,  -655,
    -655,  -655,  -655,   497,  -275,    98,   103,  -655,  -655,  -655,
    -655,  -655,  -655,  -655,   266,   267,  -655,  -655,  -655,  -655,
    -655,  -655,  -655,  -655,  -655,  -655,   496,   308,   313,   355,
    -655,  -655,   568,  -655,   550,  -655,   437,  -655,  -655,   561,
    -206,  -655,  -101,     8,  -655,  -655,  -655,   -19,   657,   -12,
    -539,  -529
};

/* YYDEFGOTO[NTERM-NUM].  */
static const yytype_int16 yydefgoto[] =
{
       0,     4,     5,     6,    11,    43,    13,    14,    18,    19,
      30,    31,    32,    45,    46,    87,    88,    57,    58,    65,
      66,   193,   194,   280,    67,    68,    69,    47,    48,    51,
      52,   243,    89,   261,    90,   162,   163,   289,   290,   452,
     342,   343,   701,   344,   321,   747,   322,   126,   580,   284,
     285,   440,   441,   585,   586,   772,   788,   789,   323,   603,
     112,   113,   114,   363,   292,   325,   474,   530,   475,   165,
     166,   263,   168,   304,   305,   306,   443,   444,    91,   264,
     265,   426,   266,   201,   267,   268,   560,   561,   169,   170,
     171,   172,   270,   174,   518,   521,   757,   226,   218,   227,
     228,   366,   367,   368,   369,   370,   371,   372,   373,   412,
     413,   414,   415,   416,   417,   418,   419,   375,   376,   377,
     378,   379,   651,   380,   271,   381,   382,   274,   383,   384,
     634,   636,   637,   638,   712,   713,   782,   783,   385,   386,
     709,   387,   525,   388,   389,   390,   655,   656,   721,   492,
     493,   315,   316,   337,   338,   468,   469,   329,   330,   331,
     275,   276,   115,   277,   117,   180,   188,     7,   531,   278,
     240,   241
};

/* YYTABLE[YYPACT[STATE-NUM]] -- What to do in state STATE-NUM.  If
   positive, shift that token.  If negative, reduce the rule whose
   number is the opposite.  If YYTABLE_NINF, syntax error.  */
static const yytype_int16 yytable[] =
{
      20,   510,   262,   400,   332,   164,    20,   129,   131,   551,
     184,   555,    15,   164,   161,   185,   374,   177,   581,   161,
     610,   588,   161,   167,   774,    53,   100,   291,   167,   197,
     490,   167,    54,   215,   579,   324,   776,    70,    93,   629,
       9,   613,    53,   346,    71,    94,   345,    70,   346,    54,
      15,   345,   513,    12,    71,   621,   293,   217,   291,   514,
     232,    15,   286,   647,   216,   427,   217,   429,    93,   491,
     233,   219,   219,   430,   431,    94,   178,   643,   347,   161,
      92,   120,    70,   347,     1,     2,   281,   293,   167,    71,
      15,   176,   341,   179,   249,   250,   714,   101,    21,   176,
     672,   116,   116,   394,   161,    24,   715,   326,   678,   523,
      92,   107,    33,   167,   116,   326,   130,   130,   175,   164,
     326,  -365,    37,   106,   130,    15,   175,   524,   161,    16,
     340,   107,   407,   720,   796,   161,   116,   167,   130,  -365,
     796,    15,   785,   399,   167,    16,    34,   173,   673,   688,
     775,   490,   173,   563,   476,   173,   312,   564,   302,   303,
     786,   374,   489,   504,   785,    15,   314,   191,   239,   512,
     711,   320,    12,   108,   109,   495,   433,     3,   198,   199,
     302,   303,   786,   307,   313,   111,   186,    35,   296,   477,
     491,   458,   317,    36,   455,   609,   327,   187,   333,   328,
     339,   462,   286,   779,   348,   176,   397,    38,   295,   348,
     496,    15,   173,   398,   223,   714,   116,   714,   224,   296,
       1,     2,   108,   109,   116,   715,   326,   715,    49,   116,
      10,   116,   175,    10,   111,   217,   642,   173,   490,   295,
     262,    17,   108,   109,   262,    39,   110,   326,   748,    15,
     457,   653,   -27,   116,   111,    44,   215,    22,     1,     2,
     780,   173,  -467,   795,   781,   607,  -467,   202,   173,   502,
     787,   555,   607,    41,   332,   616,    42,   491,   752,   612,
     619,   291,    55,   679,   107,   130,   200,   221,   272,   217,
     116,   116,   787,   273,   445,   437,   639,   374,   604,    56,
     324,   640,   623,   130,    59,   604,   467,   470,   607,   534,
     293,   320,   425,   108,   109,   785,   346,   374,    62,   345,
     374,   374,   792,   262,    63,   111,   574,    15,   565,   544,
      50,   302,   303,   786,   770,   116,   245,   161,   262,   681,
     224,   604,   509,  -468,   286,   505,   167,  -468,   203,   620,
     590,   347,    15,    96,   541,    97,   116,   760,   161,   161,
     116,     1,     2,   116,   727,   728,   605,   167,   167,   730,
     262,    98,   326,   605,   341,   161,   312,   102,   161,   532,
     569,   536,   161,   542,   167,   572,   326,   167,   326,   578,
     543,   167,   545,   546,   291,   108,   109,   132,   229,   230,
     103,    64,   116,   307,   313,   334,   335,   111,   104,   605,
     545,   546,   593,   594,   562,   450,   597,   598,   161,   451,
     269,   122,   633,   293,   123,   238,   124,   167,   116,   107,
     659,   453,   750,   751,   663,   454,   312,   668,   670,   732,
     562,   734,   296,   787,   797,   294,   116,   365,   662,   286,
     628,   128,   665,   320,   317,   108,   109,   181,   107,   239,
    -103,   327,   295,   307,   313,   549,   239,   111,   333,   239,
     173,   161,   365,   339,   239,   286,   294,   348,   465,   608,
     167,   116,   466,   567,   399,   217,   608,   399,   364,   568,
     566,   173,   173,   399,   291,   130,   291,   116,   190,   107,
     671,   195,   239,     1,     2,   341,   231,   699,   173,   205,
     472,   173,   591,   364,   473,   173,   204,   374,   206,   262,
     262,   683,   608,   293,   207,   293,   272,   125,   324,   208,
     272,   273,   790,   346,   484,   273,   345,   209,   485,   660,
     108,   109,   210,   664,   118,   692,   624,   790,   790,   693,
     211,   173,   111,   212,   790,   296,   213,   632,   320,   729,
     108,   109,   214,   731,   225,   198,   199,   217,   347,   108,
     109,   161,   111,   161,   726,   295,   198,   199,    60,    61,
     167,   111,   167,   119,   320,   242,   108,   109,   625,   470,
     239,    25,   365,   273,   745,   127,   108,   109,   111,   202,
     326,    26,   324,   161,   173,   326,   282,   283,   111,   272,
     108,   109,   167,   203,   273,   559,   130,   196,   244,    15,
     279,   716,   111,   239,   272,    27,   297,    28,   540,   273,
     758,   600,   454,   364,   723,   601,    29,   318,   724,   319,
     298,   365,   722,   577,    15,   764,   391,   765,   300,   301,
     302,   303,   682,   302,   303,   296,   272,   296,   269,   725,
     393,   273,   269,   724,   567,  -237,   217,   737,   130,  -238,
     568,   454,   130,   667,   326,   295,   755,   295,   302,   303,
     756,   402,   364,    15,   669,   234,   767,   235,   769,   327,
     403,   771,   236,   237,   348,   401,   766,   562,   404,   294,
     454,    15,   494,   234,   173,   695,   173,   405,   722,   116,
     236,   237,   395,   768,   116,   793,   606,   454,   406,   756,
     269,   422,   107,   606,   507,   508,   615,   420,   365,   308,
     423,   618,   436,   437,   421,  -375,   173,   310,   311,   302,
     303,   269,   239,   428,   239,   432,   516,   517,   365,   434,
     784,   365,   365,   743,   744,   438,   269,   519,   520,   606,
     685,   686,   435,   327,    15,   308,   753,   309,  -257,   364,
     456,   442,   447,   310,   311,   302,   303,   459,   365,   460,
     365,   220,   220,   116,   365,   365,   365,   461,   269,   364,
     463,   464,   364,   364,   439,   571,   364,   573,   575,   576,
     471,   478,   479,   582,   583,   272,   272,   298,   480,   299,
     273,   273,   294,   481,   482,   300,   301,   302,   303,   364,
     483,   364,   486,   488,   487,   364,   364,   364,   489,   791,
     497,   506,   498,   108,   109,   499,   501,   511,  -131,   515,
     522,   500,  -131,   526,   503,   111,  -374,   696,   527,   528,
     626,   627,   246,   247,   248,    15,   529,   234,   533,   249,
     250,   251,   252,   253,   236,   237,    15,   298,   544,   299,
     539,   308,   547,   309,   548,   300,   301,   302,   303,   310,
     311,   302,   303,   538,    15,   550,   234,   256,   249,   250,
     552,   556,   553,   236,   237,   558,   579,   584,   592,   596,
     602,   630,   631,   257,   635,   641,  -373,   644,   648,   557,
     661,   649,   294,   674,   294,  -236,   675,   654,   658,   680,
     691,   424,   697,   698,   684,   700,   702,   570,     8,   710,
     703,   704,   687,   705,   717,   689,   690,   269,   269,   707,
     708,   718,   740,   733,   735,   719,   736,   259,   365,   738,
     741,   746,   762,   742,   759,   192,   754,    23,    40,   773,
      99,   105,   121,    95,   666,   189,   365,   396,   589,   392,
     260,   749,   587,   706,   622,   246,   247,   248,   349,   132,
     234,   133,   249,   250,   251,   252,   253,   254,   255,   364,
     537,   794,   136,   611,   554,   350,   137,   446,   448,   336,
     138,    72,   139,   595,   140,   141,   222,   364,   449,   351,
     352,   645,   676,   142,   143,   144,   677,   145,   353,   646,
     777,   146,   652,   778,   657,   147,   257,   354,   148,    74,
      75,    76,   763,   761,   599,   617,   355,   149,   694,   150,
      77,   614,   356,   739,   258,    78,   152,    79,   153,     0,
     535,   357,     0,     0,     0,    80,     0,   154,   155,   156,
     157,   358,   215,     0,     0,    81,     0,    82,   158,   159,
     259,     0,     0,     0,    83,   160,    84,    85,    86,   359,
       0,     0,     0,     0,     0,     0,     0,   360,     0,     0,
       0,     0,     0,   361,     0,   362,     0,     0,     0,     0,
       0,   111,   246,   247,   248,   349,   132,   234,   133,   249,
     250,   251,   252,   253,   254,   255,     0,     0,     0,   136,
       0,     0,   408,   137,     0,     0,     0,   138,    72,   139,
       0,   140,   141,     0,     0,     0,     0,   409,     0,     0,
     142,   143,   144,     0,   145,     0,     0,     0,   146,     0,
       0,     0,   147,   257,   354,   148,    74,    75,    76,     0,
       0,     0,     0,   355,   149,     0,   150,    77,     0,   356,
       0,   258,    78,   152,    79,   153,     0,     0,   357,     0,
       0,     0,    80,     0,   154,   155,   156,   157,   358,   215,
       0,     0,    81,     0,    82,   158,   159,   259,     0,     0,
       0,    83,   160,    84,    85,    86,   359,     0,     0,     0,
       0,     0,     0,     0,   410,     0,     0,     0,     0,     0,
     260,     0,   411,     0,     0,     0,     0,     0,   111,   246,
     247,   248,   349,   132,   234,   133,   249,   250,   251,   252,
     253,   254,   255,     0,     0,     0,   136,     0,     0,   408,
     137,     0,     0,     0,   138,    72,   139,     0,   140,   141,
       0,     0,     0,     0,   409,     0,     0,   142,   143,   144,
       0,   145,     0,     0,     0,   146,     0,     0,     0,   147,
     257,   354,   148,    74,    75,    76,     0,     0,     0,     0,
     355,   149,     0,   150,    77,     0,   356,     0,   258,    78,
     152,    79,   153,     0,     0,   357,     0,     0,     0,    80,
       0,   154,   155,   156,   157,   358,   215,     0,     0,    81,
       0,    82,   158,   159,   259,     0,     0,     0,    83,   160,
      84,    85,    86,   359,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,     0,     0,     0,   260,     0,   411,
       0,     0,     0,     0,     0,   111,   246,   247,   248,   349,
     132,   234,   133,   249,   250,   251,   252,   253,   254,   255,
       0,     0,     0,   136,     0,     0,   350,   137,     0,     0,
       0,   138,    72,   139,     0,   140,   141,     0,     0,     0,
       0,     0,     0,     0,   142,   143,   144,     0,   145,     0,
       0,     0,   146,     0,     0,     0,   147,   257,   354,   148,
      74,    75,    76,     0,     0,     0,     0,   355,   149,     0,
     150,    77,     0,   356,     0,   258,    78,   152,    79,   153,
       0,     0,   357,     0,     0,     0,    80,     0,   154,   155,
     156,   157,   358,   215,     0,     0,    81,     0,    82,   158,
     159,   259,     0,     0,     0,    83,   160,    84,    85,    86,
     359,     0,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   260,     0,   362,     0,     0,     0,
       0,     0,   111,   246,   247,   248,   349,   132,   234,   133,
     249,   250,   251,   252,   253,   254,   255,     0,     0,     0,
     136,     0,     0,     0,   137,     0,     0,     0,   138,    72,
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
       0,   137,     0,     0,     0,   138,    72,   139,     0,   140,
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
      15,   132,   234,   133,   249,   250,   251,   252,   253,   254,
     255,     0,     0,     0,   136,     0,     0,     0,   137,     0,
       0,     0,   138,    72,   139,     0,   140,   141,     0,     0,
       0,     0,   256,     0,     0,   142,   143,   144,     0,   145,
       0,     0,     0,   146,     0,     0,     0,   147,   257,     0,
     148,    74,    75,    76,     0,     0,     0,     0,     0,   149,
       0,   150,    77,     0,     0,     0,   258,    78,   152,    79,
     153,     0,     0,     0,     0,     0,     0,    80,     0,   154,
     155,   156,   157,     0,     0,     0,     0,    81,     0,    82,
     158,   159,   259,     0,     0,     0,    83,   160,    84,    85,
      86,   246,   247,   248,   286,   132,   234,   133,   249,   250,
     251,   252,   253,   254,   255,   260,     0,     0,   136,     0,
       0,     0,   137,   111,     0,     0,   138,    72,   139,     0,
     140,   141,     0,     0,     0,     0,     0,     0,     0,   142,
     143,   144,     0,   145,     0,     0,     0,   146,     0,     0,
       0,   147,   257,     0,   148,    74,    75,    76,     0,     0,
       0,     0,     0,   149,     0,   150,    77,     0,     0,     0,
     287,    78,   152,    79,   153,     0,     0,     0,     0,     0,
       0,    80,     0,   154,   155,   156,   157,     0,     0,     0,
       0,    81,     0,    82,   158,   159,   259,     0,     0,     0,
      83,   160,    84,    85,    86,     0,   286,   132,   234,   133,
     249,   250,     0,     0,     0,   254,   255,     0,     0,   288,
     136,     0,     0,     0,   137,     0,     0,   111,   138,    72,
     139,     0,   140,   141,     0,     0,     0,     0,     0,     0,
       0,   142,   143,   144,     0,   145,     0,     0,     0,   146,
       0,     0,     0,   147,     0,     0,   148,    74,    75,    76,
       0,     0,     0,     0,     0,   149,     0,   150,    77,     0,
       0,     0,   151,    78,   152,    79,   153,     0,     0,     0,
       0,     0,     0,    80,     0,   154,   155,   156,   157,     0,
       0,     0,     0,    81,     0,    82,   158,   159,     0,   132,
       0,   133,    83,   160,    84,    85,    86,   134,   135,     0,
       0,     0,   136,     0,     0,     0,   137,     0,     0,     0,
     138,    72,   139,     0,   140,   141,     0,     0,     0,   111,
       0,     0,     0,   142,   143,   144,     0,   145,     0,     0,
       0,   146,     0,     0,     0,   147,     0,     0,   148,    74,
      75,    76,     0,     0,     0,     0,     0,   149,     0,   150,
      77,     0,     0,     0,   151,    78,   152,    79,   153,     0,
       0,     0,     0,     0,     0,    80,     0,   154,   155,   156,
     157,     0,     0,     0,     0,    81,     0,    82,   158,   159,
       0,     0,     0,     0,    83,   160,    84,    85,    86,   246,
     247,   248,    15,     0,   234,     0,   249,   250,   251,   252,
     253,   236,   237,     0,     0,     0,     0,     0,     0,     0,
       0,   111,     0,     0,     0,     0,     0,     0,     0,     0,
       0,     0,     0,     0,   244,   132,     0,   133,     0,     0,
       0,     0,     0,   182,   183,     0,     0,     0,   136,     0,
     257,     0,   137,     0,     0,     0,   138,    72,   139,     0,
     140,   141,     0,     0,     0,   650,     0,     0,   424,   142,
     143,   144,     0,   145,     0,     0,     0,   146,     0,     0,
       0,   147,     0,     0,   148,    74,    75,    76,     0,     0,
       0,     0,     0,   149,   259,   150,    77,    15,     0,     0,
     151,    78,   152,    79,   153,     0,     1,     2,     0,     0,
       0,    80,     0,   154,   155,   156,   157,   260,     0,     0,
      72,    81,     0,    82,   158,   159,     0,     0,     0,     0,
      83,   160,    84,    85,    86,     0,     0,     0,    73,     0,
       0,     0,     0,     0,     0,     0,     0,     0,    74,    75,
      76,     0,     0,     0,     0,     0,     0,     0,     0,    77,
       0,     0,     0,     0,    78,     0,    79,     0,     0,     0,
       0,     0,     0,     0,    80,     0,     0,     0,     0,     0,
       0,   132,     0,   133,    81,     0,    82,     0,     0,   182,
     183,     0,     0,    83,   136,    84,    85,    86,   137,     0,
       0,     0,   138,    72,   139,     0,   140,   141,     0,     0,
       0,     0,     0,     0,     0,   142,   143,   144,     0,   145,
       0,     0,     0,   146,     0,     0,     0,   147,     0,     0,
     148,    74,    75,    76,     0,     0,     0,     0,     0,   149,
       0,   150,    77,     0,     0,     0,   151,    78,   152,    79,
     153,     0,     0,     0,     0,     0,     0,    80,     0,   154,
     155,   156,   157,     0,     0,     0,     0,    81,     0,    82,
     158,   159,     0,     0,     0,     0,    83,   160,    84,    85,
      86
};

static const yytype_int16 yycheck[] =
{
      12,   362,   190,   231,   210,   110,    18,   108,   109,   411,
     115,   416,    11,   118,   110,   116,   217,    30,   447,   115,
     473,   452,   118,   110,     5,    44,    60,   200,   115,   130,
      44,   118,    44,    95,   105,   208,     5,    56,    57,   498,
       0,   478,    61,   216,    56,    57,   216,    66,   221,    61,
      11,   221,   129,   126,    66,     4,   200,   128,   231,   136,
     168,    11,    11,   522,   126,   261,   128,   263,    87,    83,
     175,   156,   157,   269,   270,    87,    89,   514,   216,   175,
      57,   100,   101,   221,    20,    21,   194,   231,   175,   101,
      11,   110,    41,   106,    15,    16,   635,   131,    45,   118,
     548,    93,    94,     3,   200,   128,   635,   208,   556,   119,
      87,    11,    15,   200,   106,   216,   108,   109,   110,   224,
     221,   119,    67,     3,   116,    11,   118,   137,   224,    15,
     215,    11,   240,   132,   788,   231,   128,   224,   130,   137,
     794,    11,     6,   228,   231,    15,    71,   110,   550,   578,
     131,    44,   115,   428,   327,   118,   203,   432,    22,    23,
      24,   362,   131,     9,     6,    11,   127,   121,   180,   365,
     120,   120,   126,   122,   123,   348,   277,   113,    18,    19,
      22,    23,    24,   202,   203,   134,    55,    99,   200,   327,
      83,   299,   204,    99,   295,     4,   208,    66,   210,   120,
     212,   309,    11,    26,   216,   224,   225,    99,   200,   221,
     348,    11,   175,   225,   127,   754,   208,   756,   131,   231,
      20,    21,   122,   123,   216,   754,   327,   756,    28,   221,
       5,   223,   224,     8,   134,   128,   511,   200,    44,   231,
     428,   127,   122,   123,   432,     3,   126,   348,   701,    11,
     297,   526,    53,   245,   134,    56,    95,   127,    20,    21,
      83,   224,   127,   127,    87,   471,   131,   132,   231,   354,
     134,   676,   478,   129,   480,   481,    32,    83,   709,   475,
     486,   454,    53,   558,    11,   277,   126,   126,   190,   128,
     282,   283,   134,   190,    21,    22,   127,   498,   471,    68,
     473,   132,   490,   295,   130,   478,   318,   319,   514,   393,
     454,   120,   256,   122,   123,     6,   489,   518,   126,   489,
     521,   522,   775,   511,   126,   134,   132,    11,   433,    13,
     130,    22,    23,    24,   736,   327,   127,   433,   526,   567,
     131,   514,   361,   127,    11,   357,   433,   131,   132,   487,
     455,   489,    11,   127,   401,   127,   348,   718,   454,   455,
     352,    20,    21,   355,   658,   659,   471,   454,   455,   663,
     558,   130,   473,   478,    41,   471,   423,   126,   474,   391,
     436,   393,   478,   402,   471,   441,   487,   474,   489,   445,
     402,   478,   404,   405,   567,   122,   123,    12,    18,    19,
     126,    60,   394,   422,   423,    20,    21,   134,    21,   514,
     422,   423,   459,   460,   426,   127,   463,   464,   514,   131,
     190,   127,   507,   567,   127,   180,   124,   514,   420,    11,
     531,   127,   707,   708,   535,   131,   483,   545,   546,   667,
     452,   669,   454,   134,   135,   200,   438,   217,   532,    11,
     497,   137,   536,   120,   466,   122,   123,     3,    11,   471,
     127,   473,   454,   482,   483,   409,   478,   134,   480,   481,
     433,   567,   242,   485,   486,    11,   231,   489,   127,   471,
     567,   473,   131,   126,   569,   128,   478,   572,   217,   132,
     434,   454,   455,   578,   667,   487,   669,   489,     3,    11,
     547,   126,   514,    20,    21,    41,   126,   608,   471,    49,
     127,   474,   456,   242,   131,   478,   126,   718,    96,   707,
     708,   568,   514,   667,    96,   669,   428,    39,   701,   126,
     432,   428,   772,   706,   127,   432,   706,    85,   131,   531,
     122,   123,   126,   535,   126,   592,   490,   787,   788,   596,
      82,   514,   134,   126,   794,   567,    65,   501,   120,   660,
     122,   123,    96,   664,   133,    18,    19,   128,   706,   122,
     123,   667,   134,   669,   658,   567,    18,    19,   130,   131,
     667,   134,   669,    94,   120,   126,   122,   123,   490,   601,
     602,    21,   362,   490,   699,   106,   122,   123,   134,   132,
     701,    31,   775,   699,   567,   706,    22,    23,   134,   511,
     122,   123,   699,   132,   511,     7,   608,   128,    11,    11,
     112,   640,   134,   635,   526,    55,   132,    57,   127,   526,
     715,   127,   131,   362,   127,   131,    66,    36,   131,   126,
      12,   411,   654,   105,    11,   729,    82,   731,    20,    21,
      22,    23,    21,    22,    23,   667,   558,   669,   428,   127,
      82,   558,   432,   131,   126,   132,   128,   127,   660,   132,
     132,   131,   664,   126,   775,   667,   127,   669,    22,    23,
     131,   133,   411,    11,   126,    13,   733,    15,   735,   701,
     135,   738,    20,    21,   706,   132,   127,   709,   132,   454,
     131,    11,   347,    13,   667,    15,   669,   132,   720,   701,
      20,    21,   223,   127,   706,   127,   471,   131,   135,   131,
     490,   132,    11,   478,    40,    41,   481,   137,   498,    12,
     132,   486,    21,    22,   245,   133,   699,    20,    21,    22,
      23,   511,   754,   133,   756,   133,   117,   118,   518,   133,
     762,   521,   522,   697,   698,    44,   526,   115,   116,   514,
      22,    23,    21,   775,    11,    12,   710,    14,   128,   498,
     133,   282,   283,    20,    21,    22,    23,   132,   548,   132,
     550,   156,   157,   775,   554,   555,   556,   132,   558,   518,
     132,   132,   521,   522,    83,   440,   525,   442,   443,   444,
     136,   136,   127,   448,   449,   707,   708,    12,   131,    14,
     707,   708,   567,   128,   132,    20,    21,    22,    23,   548,
     132,   550,   128,   127,    82,   554,   555,   556,   131,   773,
     132,     9,   114,   122,   123,    36,    36,   133,   127,   131,
     114,   352,   131,   133,   355,   134,   133,   602,   126,   126,
     495,   496,     8,     9,    10,    11,    11,    13,   127,    15,
      16,    17,    18,    19,    20,    21,    11,    12,    13,    14,
       3,    12,   132,    14,   114,    20,    21,    22,    23,    20,
      21,    22,    23,   394,    11,   131,    13,    43,    15,    16,
     127,   114,   131,    20,    21,     3,   105,   112,   132,   132,
     128,   126,    51,    59,   126,   129,   133,   120,   137,   420,
      11,   119,   667,   129,   669,   132,   120,   138,   137,     7,
      97,    77,   133,   133,   569,    15,   129,   438,     3,    36,
     129,   129,   577,   129,   129,   580,   581,   707,   708,   133,
     133,   131,   126,   132,   132,   137,   131,   103,   718,   132,
     129,   133,   132,   129,   127,   120,   131,    18,    31,   133,
      66,    87,   101,    61,   539,   118,   736,   224,   454,   221,
     126,   706,   451,   621,   489,     8,     9,    10,    11,    12,
      13,    14,    15,    16,    17,    18,    19,    20,    21,   718,
     394,   787,    25,   474,   415,    28,    29,   283,   283,   211,
      33,    34,    35,   461,    37,    38,   157,   736,   283,    42,
      43,   518,   554,    46,    47,    48,   555,    50,    51,   521,
     754,    54,   525,   756,   528,    58,    59,    60,    61,    62,
      63,    64,   724,   720,   466,   485,    69,    70,   601,    72,
      73,   480,    75,   688,    77,    78,    79,    80,    81,    -1,
     393,    84,    -1,    -1,    -1,    88,    -1,    90,    91,    92,
      93,    94,    95,    -1,    -1,    98,    -1,   100,   101,   102,
     103,    -1,    -1,    -1,   107,   108,   109,   110,   111,   112,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   120,    -1,    -1,
      -1,    -1,    -1,   126,    -1,   128,    -1,    -1,    -1,    -1,
      -1,   134,     8,     9,    10,    11,    12,    13,    14,    15,
      16,    17,    18,    19,    20,    21,    -1,    -1,    -1,    25,
      -1,    -1,    28,    29,    -1,    -1,    -1,    33,    34,    35,
      -1,    37,    38,    -1,    -1,    -1,    -1,    43,    -1,    -1,
      46,    47,    48,    -1,    50,    -1,    -1,    -1,    54,    -1,
      -1,    -1,    58,    59,    60,    61,    62,    63,    64,    -1,
      -1,    -1,    -1,    69,    70,    -1,    72,    73,    -1,    75,
      -1,    77,    78,    79,    80,    81,    -1,    -1,    84,    -1,
      -1,    -1,    88,    -1,    90,    91,    92,    93,    94,    95,
      -1,    -1,    98,    -1,   100,   101,   102,   103,    -1,    -1,
      -1,   107,   108,   109,   110,   111,   112,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   120,    -1,    -1,    -1,    -1,    -1,
     126,    -1,   128,    -1,    -1,    -1,    -1,    -1,   134,     8,
       9,    10,    11,    12,    13,    14,    15,    16,    17,    18,
      19,    20,    21,    -1,    -1,    -1,    25,    -1,    -1,    28,
      29,    -1,    -1,    -1,    33,    34,    35,    -1,    37,    38,
      -1,    -1,    -1,    -1,    43,    -1,    -1,    46,    47,    48,
      -1,    50,    -1,    -1,    -1,    54,    -1,    -1,    -1,    58,
      59,    60,    61,    62,    63,    64,    -1,    -1,    -1,    -1,
      69,    70,    -1,    72,    73,    -1,    75,    -1,    77,    78,
      79,    80,    81,    -1,    -1,    84,    -1,    -1,    -1,    88,
      -1,    90,    91,    92,    93,    94,    95,    -1,    -1,    98,
      -1,   100,   101,   102,   103,    -1,    -1,    -1,   107,   108,
     109,   110,   111,   112,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,   126,    -1,   128,
      -1,    -1,    -1,    -1,    -1,   134,     8,     9,    10,    11,
      12,    13,    14,    15,    16,    17,    18,    19,    20,    21,
      -1,    -1,    -1,    25,    -1,    -1,    28,    29,    -1,    -1,
      -1,    33,    34,    35,    -1,    37,    38,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    46,    47,    48,    -1,    50,    -1,
      -1,    -1,    54,    -1,    -1,    -1,    58,    59,    60,    61,
      62,    63,    64,    -1,    -1,    -1,    -1,    69,    70,    -1,
      72,    73,    -1,    75,    -1,    77,    78,    79,    80,    81,
      -1,    -1,    84,    -1,    -1,    -1,    88,    -1,    90,    91,
      92,    93,    94,    95,    -1,    -1,    98,    -1,   100,   101,
     102,   103,    -1,    -1,    -1,   107,   108,   109,   110,   111,
     112,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,   126,    -1,   128,    -1,    -1,    -1,
      -1,    -1,   134,     8,     9,    10,    11,    12,    13,    14,
      15,    16,    17,    18,    19,    20,    21,    -1,    -1,    -1,
      25,    -1,    -1,    -1,    29,    -1,    -1,    -1,    33,    34,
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
      -1,    29,    -1,    -1,    -1,    33,    34,    35,    -1,    37,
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
      -1,    -1,    -1,    54,    -1,    -1,    -1,    58,    59,    -1,
      61,    62,    63,    64,    -1,    -1,    -1,    -1,    -1,    70,
      -1,    72,    73,    -1,    -1,    -1,    77,    78,    79,    80,
      81,    -1,    -1,    -1,    -1,    -1,    -1,    88,    -1,    90,
      91,    92,    93,    -1,    -1,    -1,    -1,    98,    -1,   100,
     101,   102,   103,    -1,    -1,    -1,   107,   108,   109,   110,
     111,     8,     9,    10,    11,    12,    13,    14,    15,    16,
      17,    18,    19,    20,    21,   126,    -1,    -1,    25,    -1,
      -1,    -1,    29,   134,    -1,    -1,    33,    34,    35,    -1,
      37,    38,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    46,
      47,    48,    -1,    50,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    58,    59,    -1,    61,    62,    63,    64,    -1,    -1,
      -1,    -1,    -1,    70,    -1,    72,    73,    -1,    -1,    -1,
      77,    78,    79,    80,    81,    -1,    -1,    -1,    -1,    -1,
      -1,    88,    -1,    90,    91,    92,    93,    -1,    -1,    -1,
      -1,    98,    -1,   100,   101,   102,   103,    -1,    -1,    -1,
     107,   108,   109,   110,   111,    -1,    11,    12,    13,    14,
      15,    16,    -1,    -1,    -1,    20,    21,    -1,    -1,   126,
      25,    -1,    -1,    -1,    29,    -1,    -1,   134,    33,    34,
      35,    -1,    37,    38,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    46,    47,    48,    -1,    50,    -1,    -1,    -1,    54,
      -1,    -1,    -1,    58,    -1,    -1,    61,    62,    63,    64,
      -1,    -1,    -1,    -1,    -1,    70,    -1,    72,    73,    -1,
      -1,    -1,    77,    78,    79,    80,    81,    -1,    -1,    -1,
      -1,    -1,    -1,    88,    -1,    90,    91,    92,    93,    -1,
      -1,    -1,    -1,    98,    -1,   100,   101,   102,    -1,    12,
      -1,    14,   107,   108,   109,   110,   111,    20,    21,    -1,
      -1,    -1,    25,    -1,    -1,    -1,    29,    -1,    -1,    -1,
      33,    34,    35,    -1,    37,    38,    -1,    -1,    -1,   134,
      -1,    -1,    -1,    46,    47,    48,    -1,    50,    -1,    -1,
      -1,    54,    -1,    -1,    -1,    58,    -1,    -1,    61,    62,
      63,    64,    -1,    -1,    -1,    -1,    -1,    70,    -1,    72,
      73,    -1,    -1,    -1,    77,    78,    79,    80,    81,    -1,
      -1,    -1,    -1,    -1,    -1,    88,    -1,    90,    91,    92,
      93,    -1,    -1,    -1,    -1,    98,    -1,   100,   101,   102,
      -1,    -1,    -1,    -1,   107,   108,   109,   110,   111,     8,
       9,    10,    11,    -1,    13,    -1,    15,    16,    17,    18,
      19,    20,    21,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,   134,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    11,    12,    -1,    14,    -1,    -1,
      -1,    -1,    -1,    20,    21,    -1,    -1,    -1,    25,    -1,
      59,    -1,    29,    -1,    -1,    -1,    33,    34,    35,    -1,
      37,    38,    -1,    -1,    -1,    74,    -1,    -1,    77,    46,
      47,    48,    -1,    50,    -1,    -1,    -1,    54,    -1,    -1,
      -1,    58,    -1,    -1,    61,    62,    63,    64,    -1,    -1,
      -1,    -1,    -1,    70,   103,    72,    73,    11,    -1,    -1,
      77,    78,    79,    80,    81,    -1,    20,    21,    -1,    -1,
      -1,    88,    -1,    90,    91,    92,    93,   126,    -1,    -1,
      34,    98,    -1,   100,   101,   102,    -1,    -1,    -1,    -1,
     107,   108,   109,   110,   111,    -1,    -1,    -1,    52,    -1,
      -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    62,    63,
      64,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    -1,    73,
      -1,    -1,    -1,    -1,    78,    -1,    80,    -1,    -1,    -1,
      -1,    -1,    -1,    -1,    88,    -1,    -1,    -1,    -1,    -1,
      -1,    12,    -1,    14,    98,    -1,   100,    -1,    -1,    20,
      21,    -1,    -1,   107,    25,   109,   110,   111,    29,    -1,
      -1,    -1,    33,    34,    35,    -1,    37,    38,    -1,    -1,
      -1,    -1,    -1,    -1,    -1,    46,    47,    48,    -1,    50,
      -1,    -1,    -1,    54,    -1,    -1,    -1,    58,    -1,    -1,
      61,    62,    63,    64,    -1,    -1,    -1,    -1,    -1,    70,
      -1,    72,    73,    -1,    -1,    -1,    77,    78,    79,    80,
      81,    -1,    -1,    -1,    -1,    -1,    -1,    88,    -1,    90,
      91,    92,    93,    -1,    -1,    -1,    -1,    98,    -1,   100,
     101,   102,    -1,    -1,    -1,    -1,   107,   108,   109,   110,
     111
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
     127,   131,   178,   127,   131,   301,   133,   212,   222,   132,
     132,   132,   222,   132,   132,   127,   131,   308,   294,   295,
     308,   136,   127,   131,   205,   207,   200,   204,   136,   127,
     131,   128,   132,   132,   127,   131,   128,    82,   127,   131,
      44,    83,   288,   289,   288,   200,   204,   132,   114,    36,
     199,    36,   238,   199,     9,   308,     9,    40,    41,   306,
     243,   133,   236,   129,   136,   131,   117,   118,   233,   115,
     116,   234,   114,   119,   137,   281,   133,   126,   126,    11,
     206,   307,   308,   127,   206,   307,   308,   186,   199,     3,
     127,   212,   306,   308,    13,   308,   308,   132,   114,   218,
     131,   250,   127,   131,   233,   234,   114,   199,     3,     7,
     225,   226,   308,   263,   263,   203,   218,   126,   132,   239,
     199,   288,   239,   288,   132,   288,   288,   105,   239,   105,
     187,   187,   288,   288,   112,   192,   193,   189,   225,   177,
     203,   218,   132,   212,   212,   213,   132,   212,   212,   291,
     127,   131,   128,   198,   200,   203,   223,   299,   302,     4,
     185,   208,   236,   198,   298,   223,   299,   293,   223,   299,
     204,     4,   182,   202,   218,   264,   288,   288,   212,   247,
     126,    51,   218,   238,   269,   126,   270,   271,   272,   127,
     132,   129,   263,   198,   120,   245,   246,   247,   137,   119,
      74,   261,   262,   263,   138,   285,   286,   285,   137,   301,
     302,    11,   206,   301,   302,   206,   170,   126,   222,   126,
     222,   212,   254,   250,   129,   120,   252,   253,   254,   263,
       7,   176,    21,   212,   288,    22,    23,   288,   187,   288,
     288,    97,   212,   212,   295,    15,   223,   133,   133,   301,
      15,   181,   129,   129,   129,   129,   181,   133,   133,   279,
      36,   120,   273,   274,   309,   310,   306,   129,   131,   137,
     132,   287,   308,   127,   131,   127,   206,   207,   207,   301,
     207,   301,   176,   132,   176,   132,   131,   127,   132,   288,
     126,   129,   129,   218,   218,   203,   133,   184,   185,   180,
     263,   263,   225,   218,   131,   127,   131,   235,   238,   127,
     243,   287,   132,   286,   206,   206,   127,   212,   127,   212,
     250,   212,   194,   133,     5,   131,     5,   273,   274,    26,
      83,    87,   275,   276,   308,     6,    24,   134,   195,   196,
     214,   218,   185,   127,   195,   127,   196,   135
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
     177,   178,   177,   179,   179,   180,   180,   180,   181,   181,
     182,   182,   182,   182,   182,   182,   183,   183,   183,   184,
     184,   185,   185,   185,   185,   185,   186,   187,   187,   188,
     188,   189,   189,   189,   189,   189,   189,   189,   189,   189,
     189,   189,   189,   189,   189,   190,   190,   191,   191,   191,
     192,   192,   194,   193,   195,   195,   196,   196,   196,   196,
     197,   197,   198,   198,   198,   198,   198,   199,   199,   200,
     200,   201,   202,   203,   204,   205,   206,   206,   207,   208,
     208,   209,   209,   210,   210,   210,   210,   210,   210,   210,
     210,   210,   210,   210,   210,   210,   210,   211,   211,   211,
     211,   211,   211,   211,   211,   211,   211,   211,   211,   211,
     212,   212,   213,   214,   214,   215,   215,   215,   216,   216,
     217,   217,   218,   218,   219,   219,   219,   220,   219,   221,
     221,   221,   221,   221,   221,   221,   222,   222,   222,   223,
     223,   223,   223,   223,   223,   223,   223,   223,   223,   223,
     224,   224,   224,   225,   225,   226,   226,   227,   227,   228,
     228,   228,   228,   228,   228,   228,   228,   228,   228,   228,
     228,   228,   228,   228,   228,   228,   229,   229,   229,   230,
     230,   231,   231,   231,   231,   231,   232,   232,   232,   232,
     232,   232,   232,   232,   232,   232,   232,   232,   232,   232,
     233,   233,   234,   234,   235,   235,   236,   236,   237,   237,
     237,   238,   238,   239,   239,   240,   240,   241,   242,   242,
     242,   242,   243,   243,   244,   244,   245,   245,   246,   246,
     247,   247,   248,   248,   248,   248,   248,   248,   248,   248,
     248,   248,   248,   249,   249,   249,   249,   249,   250,   250,
     251,   251,   252,   252,   253,   253,   254,   254,   255,   255,
     256,   257,   258,   258,   259,   260,   260,   261,   261,   262,
     263,   263,   263,   264,   264,   264,   265,   265,   265,   266,
     266,   267,   267,   267,   267,   268,   268,   269,   270,   270,
     271,   272,   273,   273,   274,   275,   275,   276,   276,   276,
     277,   277,   277,   279,   278,   280,   280,   280,   281,   281,
     281,   281,   282,   282,   283,   283,   284,   284,   285,   285,
     286,   286,   287,   287,   288,   288,   289,   289,   289,   289,
     290,   290,   291,   292,   292,   293,   293,   294,   294,   295,
     295,   296,   297,   297,   298,   298,   298,   298,   298,   298,
     299,   299,   300,   301,   301,   301,   301,   302,   303,   303,
     304,   304,   304,   304,   305,   305,   305,   306,   306,   307,
     307,   308,   309,   310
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
       3,     0,     3,     0,     1,     1,     3,     6,     0,     2,
       3,     3,     2,     2,     3,     1,     1,     3,     6,     1,
       3,     2,     2,     1,     1,     1,     5,     0,     1,     1,
       3,     1,     2,     3,     4,     4,     5,     4,     3,     3,
       3,     3,     4,     3,     3,     1,     2,     3,     5,     4,
       0,     1,     0,     6,     1,     2,     1,     1,     1,     3,
       1,     3,     1,     1,     3,     3,     5,     1,     1,     3,
       5,     2,     2,     2,     3,     0,     3,     3,     2,     1,
       1,     1,     1,     4,     4,     4,     4,     5,     7,     6,
       4,     5,     7,     6,     1,     4,     3,     1,     1,     3,
       3,     3,     5,     5,     3,     5,     5,     1,     3,     3,
       1,     3,     1,     1,     1,     1,     3,     3,     1,     3,
       4,     7,     1,     2,     1,     1,     3,     0,     3,     1,
       1,     1,     1,     1,     1,     1,     3,     1,     1,     1,
       1,     3,     2,     4,     6,     6,     3,     3,     6,     6,
       1,     1,     1,     1,     2,     1,     1,     1,     1,     1,
       1,     2,     2,     1,     1,     2,     2,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     2,     1,
       1,     4,     4,     5,     4,     3,     1,     1,     1,     1,
       1,     1,     1,     1,     1,     1,     1,     1,     1,     1,
       1,     1,     1,     1,     0,     1,     0,     1,     0,     1,
       1,     3,     5,     1,     2,     1,     1,     1,     1,     1,
       3,     5,     1,     3,     1,     3,     1,     3,     1,     3,
       1,     3,     1,     1,     1,     1,     3,     3,     3,     1,
       1,     1,     2,     1,     1,     3,     5,     3,     1,     3,
       1,     3,     1,     3,     1,     3,     1,     3,     1,     2,
       2,     2,     2,     2,     3,     1,     1,     1,     1,     1,
       1,     3,     3,     2,     1,     1,     2,     2,     3,     1,
       1,     2,     1,     2,     1,     3,     3,     1,     1,     1,
       3,     5,     1,     3,     3,     0,     1,     1,     1,     1,
       1,     1,     1,     0,     5,     2,     3,     5,     1,     2,
       2,     3,     1,     1,     3,     5,     4,     4,     1,     3,
       2,     3,     1,     3,     0,     1,     1,     2,     4,     4,
       1,     3,     1,     1,     3,     4,     4,     1,     3,     4,
       4,     1,     1,     3,     1,     4,     4,     1,     1,     3,
       1,     1,     1,     0,     2,     2,     2,     2,     4,     4,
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
#line 353 "asn1p_y.y"
            { asn1p_jer_release(((*yyvaluep).jer_instruction)); }
#line 2260 "asn1p_y.c"
        break;

    case YYSYMBOL_TOK_jer_control: /* TOK_jer_control  */
#line 356 "asn1p_y.y"
            { asn1p_jer_targets_free(((*yyvaluep).jer_targets)); }
#line 2266 "asn1p_y.c"
        break;

    case YYSYMBOL_optTag: /* optTag  */
#line 354 "asn1p_y.y"
            { asn1p_jer_clear(&((*yyvaluep).a_prefix).jer); }
#line 2272 "asn1p_y.c"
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
#line 524 "asn1p_y.y"
                            {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2544 "asn1p_y.c"
    break;

  case 3: /* ParsedGrammar: ModuleList  */
#line 527 "asn1p_y.y"
                     {
		*(void **)param = (yyvsp[0].a_grammar);
	}
#line 2552 "asn1p_y.c"
    break;

  case 4: /* ModuleList: ModuleDefinition  */
#line 533 "asn1p_y.y"
                         {
		(yyval.a_grammar) = asn1p_new();
		checkmem((yyval.a_grammar));
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2562 "asn1p_y.c"
    break;

  case 5: /* ModuleList: ModuleList ModuleDefinition  */
#line 538 "asn1p_y.y"
                                      {
		(yyval.a_grammar) = (yyvsp[-1].a_grammar);
		TQ_ADD(&((yyval.a_grammar)->modules), (yyvsp[0].a_module), mod_next);
	}
#line 2571 "asn1p_y.c"
    break;

  case 6: /* $@1: %empty  */
#line 555 "asn1p_y.y"
                    { currentModule = asn1p_module_new(); }
#line 2577 "asn1p_y.c"
    break;

  case 7: /* $@2: %empty  */
#line 560 "asn1p_y.y"
                        { currentModule->module_flags = (yyvsp[-2].a_module_flags) | asn1p_buffer_tags; }
#line 2583 "asn1p_y.c"
    break;

  case 8: /* ModuleDefinition: TypeRefName $@1 optObjectIdentifier TOK_DEFINITIONS optModuleDefinitionFlags TOK_PPEQ TOK_BEGIN $@2 optModuleBody TOK_END  */
#line 562 "asn1p_y.y"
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
#line 2606 "asn1p_y.c"
    break;

  case 9: /* optObjectIdentifier: %empty  */
#line 587 "asn1p_y.y"
        { (yyval.a_oid) = 0; }
#line 2612 "asn1p_y.c"
    break;

  case 10: /* optObjectIdentifier: ObjectIdentifier  */
#line 588 "asn1p_y.y"
                           { (yyval.a_oid) = (yyvsp[0].a_oid); }
#line 2618 "asn1p_y.c"
    break;

  case 11: /* ObjectIdentifier: '{' ObjectIdentifierBody '}'  */
#line 592 "asn1p_y.y"
                                     {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
	}
#line 2626 "asn1p_y.c"
    break;

  case 12: /* ObjectIdentifier: '{' '}'  */
#line 595 "asn1p_y.y"
                  {
		(yyval.a_oid) = asn1p_oid_new();
	}
#line 2634 "asn1p_y.c"
    break;

  case 13: /* ObjectIdentifierBody: ObjectIdentifierElement  */
#line 601 "asn1p_y.y"
                                {
		(yyval.a_oid) = asn1p_oid_new();
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2645 "asn1p_y.c"
    break;

  case 14: /* ObjectIdentifierBody: ObjectIdentifierBody ObjectIdentifierElement  */
#line 607 "asn1p_y.y"
                                                       {
		(yyval.a_oid) = (yyvsp[-1].a_oid);
		asn1p_oid_add_arc((yyval.a_oid), &(yyvsp[0].a_oid_arc));
		if((yyvsp[0].a_oid_arc).name)
			free((yyvsp[0].a_oid_arc).name);
	}
#line 2656 "asn1p_y.c"
    break;

  case 15: /* ObjectIdentifierElement: Identifier  */
#line 616 "asn1p_y.y"
                   {					/* iso */
		(yyval.a_oid_arc).name = (yyvsp[0].tv_str);
		(yyval.a_oid_arc).number = -1;
	}
#line 2665 "asn1p_y.c"
    break;

  case 16: /* ObjectIdentifierElement: Identifier '(' "number" ')'  */
#line 620 "asn1p_y.y"
                                        {		/* iso(1) */
		(yyval.a_oid_arc).name = (yyvsp[-3].tv_str);
		(yyval.a_oid_arc).number = (yyvsp[-1].a_int);
	}
#line 2674 "asn1p_y.c"
    break;

  case 17: /* ObjectIdentifierElement: "number"  */
#line 624 "asn1p_y.y"
                     {					/* 1 */
		(yyval.a_oid_arc).name = 0;
		(yyval.a_oid_arc).number = (yyvsp[0].a_int);
	}
#line 2683 "asn1p_y.c"
    break;

  case 18: /* optModuleDefinitionFlags: %empty  */
#line 634 "asn1p_y.y"
        { (yyval.a_module_flags) = MSF_NOFLAGS; }
#line 2689 "asn1p_y.c"
    break;

  case 19: /* optModuleDefinitionFlags: ModuleDefinitionFlags  */
#line 635 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2697 "asn1p_y.c"
    break;

  case 20: /* ModuleDefinitionFlags: ModuleDefinitionFlag  */
#line 644 "asn1p_y.y"
                             {
		(yyval.a_module_flags) = (yyvsp[0].a_module_flags);
	}
#line 2705 "asn1p_y.c"
    break;

  case 21: /* ModuleDefinitionFlags: ModuleDefinitionFlags ModuleDefinitionFlag  */
#line 647 "asn1p_y.y"
                                                     {
		(yyval.a_module_flags) = (yyvsp[-1].a_module_flags) | (yyvsp[0].a_module_flags);
	}
#line 2713 "asn1p_y.c"
    break;

  case 22: /* ModuleDefinitionFlag: TOK_EXPLICIT TOK_TAGS  */
#line 656 "asn1p_y.y"
                              {
		(yyval.a_module_flags) = MSF_EXPLICIT_TAGS;
	}
#line 2721 "asn1p_y.c"
    break;

  case 23: /* ModuleDefinitionFlag: TOK_IMPLICIT TOK_TAGS  */
#line 659 "asn1p_y.y"
                                {
		(yyval.a_module_flags) = MSF_IMPLICIT_TAGS;
	}
#line 2729 "asn1p_y.c"
    break;

  case 24: /* ModuleDefinitionFlag: TOK_AUTOMATIC TOK_TAGS  */
#line 662 "asn1p_y.y"
                                 {
		(yyval.a_module_flags) = MSF_AUTOMATIC_TAGS;
	}
#line 2737 "asn1p_y.c"
    break;

  case 25: /* ModuleDefinitionFlag: TOK_EXTENSIBILITY TOK_IMPLIED  */
#line 665 "asn1p_y.y"
                                        {
		(yyval.a_module_flags) = MSF_EXTENSIBILITY_IMPLIED;
	}
#line 2745 "asn1p_y.c"
    break;

  case 26: /* ModuleDefinitionFlag: TOK_capitalreference TOK_INSTRUCTIONS  */
#line 669 "asn1p_y.y"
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
#line 2767 "asn1p_y.c"
    break;

  case 27: /* optModuleBody: %empty  */
#line 692 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2773 "asn1p_y.c"
    break;

  case 28: /* optModuleBody: ModuleBody  */
#line 693 "asn1p_y.y"
                     {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2781 "asn1p_y.c"
    break;

  case 29: /* ModuleBody: optExports optImports AssignmentList  */
#line 702 "asn1p_y.y"
                                             {
		(yyval.a_module) = asn1p_module_new();
		AL_IMPORT((yyval.a_module), exports, (yyvsp[-2].a_module), xp_next);
		AL_IMPORT((yyval.a_module), imports, (yyvsp[-1].a_module), xp_next);
		asn1p_module_move_members((yyval.a_module), (yyvsp[0].a_module));

		asn1p_module_free((yyvsp[-2].a_module));
		asn1p_module_free((yyvsp[-1].a_module));
		asn1p_module_free((yyvsp[0].a_module));
	}
#line 2796 "asn1p_y.c"
    break;

  case 30: /* AssignmentList: Assignment  */
#line 715 "asn1p_y.y"
                   {
		(yyval.a_module) = (yyvsp[0].a_module);
	}
#line 2804 "asn1p_y.c"
    break;

  case 31: /* AssignmentList: AssignmentList Assignment  */
#line 718 "asn1p_y.y"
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
#line 2819 "asn1p_y.c"
    break;

  case 32: /* Assignment: DataTypeReference  */
#line 735 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2832 "asn1p_y.c"
    break;

  case 33: /* Assignment: ValueAssignment  */
#line 743 "asn1p_y.y"
                          {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2845 "asn1p_y.c"
    break;

  case 34: /* Assignment: ValueSetTypeAssignment  */
#line 758 "asn1p_y.y"
                                 {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		assert((yyvsp[0].a_expr)->expr_type != A1TC_INVALID);
		assert((yyvsp[0].a_expr)->meta_type != AMT_INVALID);
		if(!exception_specs_allowed((yyvsp[0].a_expr))) YYABORT;
		asn1p_module_member_add((yyval.a_module), (yyvsp[0].a_expr));
	}
#line 2858 "asn1p_y.c"
    break;

  case 35: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference TOK_jer_control  */
#line 766 "asn1p_y.y"
                                                                {
        free((yyvsp[-1].tv_str));
        (yyval.a_module) = asn1p_module_new();
        checkmem((yyval.a_module));
        (yyval.a_module)->jer_targets = (yyvsp[0].jer_targets);
    }
#line 2869 "asn1p_y.c"
    break;

  case 36: /* Assignment: TOK_ENCODING_CONTROL TOK_capitalreference  */
#line 772 "asn1p_y.y"
                                                    {
		fprintf(stderr,
			"WARNING: ENCODING-CONTROL %s "
			"specification at %s:%d ignored\n",
			(yyvsp[0].tv_str), ASN_FILENAME, yylineno);
		free((yyvsp[0].tv_str));
		(yyval.a_module) = 0;
	}
#line 2882 "asn1p_y.c"
    break;

  case 37: /* Assignment: BasicString  */
#line 784 "asn1p_y.y"
                      {
		return asn1p_report(
			"Attempt to redefine a standard basic string type, "
			"please comment out or remove this type redefinition.");
	}
#line 2892 "asn1p_y.c"
    break;

  case 38: /* optImports: %empty  */
#line 797 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 2898 "asn1p_y.c"
    break;

  case 40: /* ImportsDefinition: TOK_IMPORTS optImportsBundleSet ';'  */
#line 801 "asn1p_y.y"
                                            {
		(yyval.a_module) = (yyvsp[-1].a_module);
	}
#line 2906 "asn1p_y.c"
    break;

  case 41: /* ImportsDefinition: TOK_IMPORTS TOK_FROM  */
#line 807 "asn1p_y.y"
                                         {
		return asn1p_report("Empty IMPORTS list");
	}
#line 2914 "asn1p_y.c"
    break;

  case 42: /* optImportsBundleSet: %empty  */
#line 813 "asn1p_y.y"
        { (yyval.a_module) = asn1p_module_new(); }
#line 2920 "asn1p_y.c"
    break;

  case 44: /* ImportsBundleSet: ImportsBundle  */
#line 817 "asn1p_y.y"
                      {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2930 "asn1p_y.c"
    break;

  case 45: /* ImportsBundleSet: ImportsBundleSet ImportsBundle  */
#line 822 "asn1p_y.y"
                                         {
		(yyval.a_module) = (yyvsp[-1].a_module);
		TQ_ADD(&((yyval.a_module)->imports), (yyvsp[0].a_xports), xp_next);
	}
#line 2939 "asn1p_y.c"
    break;

  case 46: /* AssignedIdentifier: %empty  */
#line 829 "asn1p_y.y"
        { memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid))); }
#line 2945 "asn1p_y.c"
    break;

  case 47: /* AssignedIdentifier: ObjectIdentifier  */
#line 830 "asn1p_y.y"
                           {
		asn1p_oid_t *oid = (yyvsp[0].a_oid);
		/* the other members too: the value on the stack has only $1 */
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		if(oid && oid->arcs_count == 0)
			asn1p_oid_free(oid);
		else
			(yyval.a_aid).oid = oid;
	}
#line 2959 "asn1p_y.c"
    break;

  case 48: /* AssignedIdentifier: ModuleValueReference  */
#line 843 "asn1p_y.y"
                               {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[0].a_value);
	}
#line 2968 "asn1p_y.c"
    break;

  case 49: /* AssignedIdentifier: ModuleValueReference ValueActuals  */
#line 848 "asn1p_y.y"
                                            {
		memset(&(yyval.a_aid), 0, sizeof((yyval.a_aid)));
		(yyval.a_aid).value = (yyvsp[-1].a_value);
		(yyval.a_aid).value->pspecs = (yyvsp[0].a_expr);
	}
#line 2978 "asn1p_y.c"
    break;

  case 50: /* ModuleValueReference: TOK_modulevaluereference  */
#line 856 "asn1p_y.y"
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
#line 2995 "asn1p_y.c"
    break;

  case 51: /* SelectionOption: %empty  */
#line 872 "asn1p_y.y"
        { (yyval.a_int) = XPS_NONE; }
#line 3001 "asn1p_y.c"
    break;

  case 52: /* SelectionOption: TOK_WITH TOK_capitalreference  */
#line 873 "asn1p_y.y"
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
#line 3016 "asn1p_y.c"
    break;

  case 53: /* ImportsBundle: ImportsList TOK_FROM TypeRefName AssignedIdentifier SelectionOption  */
#line 886 "asn1p_y.y"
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
#line 3033 "asn1p_y.c"
    break;

  case 54: /* ImportsList: ImportsElement  */
#line 901 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3043 "asn1p_y.c"
    break;

  case 55: /* ImportsList: ImportsList ',' ImportsElement  */
#line 906 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3052 "asn1p_y.c"
    break;

  case 56: /* ImportsElement: TypeRefName  */
#line 913 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3063 "asn1p_y.c"
    break;

  case 57: /* ImportsElement: TypeRefName '{' '}'  */
#line 919 "asn1p_y.y"
                              {		/* Completely equivalent to above */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3074 "asn1p_y.c"
    break;

  case 58: /* ImportsElement: Identifier  */
#line 925 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3085 "asn1p_y.c"
    break;

  case 59: /* ImportsElement: Identifier '{' '}'  */
#line 931 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
	}
#line 3096 "asn1p_y.c"
    break;

  case 60: /* optExports: %empty  */
#line 941 "asn1p_y.y"
        { (yyval.a_module) = 0; }
#line 3102 "asn1p_y.c"
    break;

  case 61: /* optExports: ExportsDefinition  */
#line 942 "asn1p_y.y"
                            {
		(yyval.a_module) = asn1p_module_new();
		checkmem((yyval.a_module));
		if((yyvsp[0].a_xports)) {
			TQ_ADD(&((yyval.a_module)->exports), (yyvsp[0].a_xports), xp_next);
		} else {
			/* "EXPORTS ALL;" */
		}
	}
#line 3116 "asn1p_y.c"
    break;

  case 62: /* ExportsDefinition: TOK_EXPORTS ExportsBody ';'  */
#line 954 "asn1p_y.y"
                                    {
		(yyval.a_xports) = (yyvsp[-1].a_xports);
	}
#line 3124 "asn1p_y.c"
    break;

  case 63: /* ExportsDefinition: TOK_EXPORTS TOK_ALL ';'  */
#line 957 "asn1p_y.y"
                                  {
		(yyval.a_xports) = 0;
	}
#line 3132 "asn1p_y.c"
    break;

  case 64: /* ExportsDefinition: TOK_EXPORTS ';'  */
#line 960 "asn1p_y.y"
                          {
		/* Empty EXPORTS clause effectively prohibits export. */
		(yyval.a_xports) = asn1p_xports_new();
		checkmem((yyval.a_xports));
	}
#line 3142 "asn1p_y.c"
    break;

  case 65: /* ExportsBody: ExportsElement  */
#line 968 "asn1p_y.y"
                       {
		(yyval.a_xports) = asn1p_xports_new();
		assert((yyval.a_xports));
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3152 "asn1p_y.c"
    break;

  case 66: /* ExportsBody: ExportsBody ',' ExportsElement  */
#line 973 "asn1p_y.y"
                                         {
		(yyval.a_xports) = (yyvsp[-2].a_xports);
		TQ_ADD(&((yyval.a_xports)->xp_members), (yyvsp[0].a_expr), next);
	}
#line 3161 "asn1p_y.c"
    break;

  case 67: /* ExportsElement: TypeRefName  */
#line 980 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3172 "asn1p_y.c"
    break;

  case 68: /* ExportsElement: TypeRefName '{' '}'  */
#line 986 "asn1p_y.y"
                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3183 "asn1p_y.c"
    break;

  case 69: /* ExportsElement: Identifier  */
#line 992 "asn1p_y.y"
                     {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3194 "asn1p_y.c"
    break;

  case 70: /* ExportsElement: Identifier '{' '}'  */
#line 998 "asn1p_y.y"
                             {		/* ParameterizedReference, X.683 9.1 */
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyval.a_expr)->expr_type = A1TC_EXPORTVAR;
	}
#line 3205 "asn1p_y.c"
    break;

  case 71: /* ValueSet: '{' VSElementSetSpecs '}'  */
#line 1007 "asn1p_y.y"
                                    { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 3211 "asn1p_y.c"
    break;

  case 72: /* ValueSetTypeAssignment: TypeRefName Type TOK_PPEQ ValueSet  */
#line 1010 "asn1p_y.y"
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
#line 3226 "asn1p_y.c"
    break;

  case 73: /* ValueSetTypeAssignment: TypeRefName '{' ParameterArgumentList '}' Type TOK_PPEQ ValueSet  */
#line 1020 "asn1p_y.y"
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
#line 3248 "asn1p_y.c"
    break;

  case 74: /* DefinedType: ComplexTypeReference  */
#line 1050 "asn1p_y.y"
                             {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3260 "asn1p_y.c"
    break;

  case 75: /* DefinedType: ComplexTypeReference '{' ActualParameterList '}'  */
#line 1060 "asn1p_y.y"
                                                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[-3].a_ref);
		(yyval.a_expr)->rhs_pspecs = (yyvsp[-1].a_expr);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 3273 "asn1p_y.c"
    break;

  case 76: /* DefinedType: ComplexTypeReference ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1073 "asn1p_y.y"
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
#line 3289 "asn1p_y.c"
    break;

  case 77: /* DefinedType: TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1085 "asn1p_y.y"
                                                                     {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3300 "asn1p_y.c"
    break;

  case 78: /* DefinedType: TOK_typereference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1091 "asn1p_y.y"
                                                                                           {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3313 "asn1p_y.c"
    break;

  case 79: /* DefinedType: TOK_capitalreference '.' TOK_parobject ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 1099 "asn1p_y.y"
                                                                                              {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_expr) = field_of_actuals(NULL, ref, (yyvsp[-2].a_expr));
		checkmem((yyval.a_expr));
	}
#line 3326 "asn1p_y.c"
    break;

  case 80: /* DefinedType: ComplexTypeReference TOK_tuple  */
#line 1107 "asn1p_y.y"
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
#line 3357 "asn1p_y.c"
    break;

  case 81: /* DefinedType: ComplexTypeReference TOK_quadruple  */
#line 1133 "asn1p_y.y"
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
#line 3383 "asn1p_y.c"
    break;

  case 82: /* DataTypeReference: TypeRefName TOK_PPEQ Type  */
#line 1166 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type);
		assert((yyval.a_expr)->meta_type);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3395 "asn1p_y.c"
    break;

  case 83: /* DataTypeReference: TypeRefName TOK_PPEQ ObjectClass  */
#line 1173 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3407 "asn1p_y.c"
    break;

  case 84: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ Type  */
#line 1190 "asn1p_y.y"
                                                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3418 "asn1p_y.c"
    break;

  case 85: /* DataTypeReference: TypeRefName '{' ParameterArgumentList '}' TOK_PPEQ ObjectClass  */
#line 1197 "asn1p_y.y"
                                                                         {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->Identifier = (yyvsp[-5].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-3].a_plist);
		name_line((yyval.a_expr), (yyvsp[-5].tv_str));
	}
#line 3429 "asn1p_y.c"
    break;

  case 86: /* ParameterArgumentList: ParameterArgumentName  */
#line 1206 "asn1p_y.y"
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
#line 3445 "asn1p_y.c"
    break;

  case 87: /* ParameterArgumentList: ParameterArgumentList ',' ParameterArgumentName  */
#line 1217 "asn1p_y.y"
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
#line 3460 "asn1p_y.c"
    break;

  case 88: /* ParameterArgumentName: TypeRefName  */
#line 1230 "asn1p_y.y"
                    {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = NULL;
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3470 "asn1p_y.c"
    break;

  case 89: /* ParameterArgumentName: UntaggedType ':' Identifier  */
#line 1235 "asn1p_y.y"
                                      {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3480 "asn1p_y.c"
    break;

  case 90: /* ParameterArgumentName: UntaggedType ':' TypeRefName  */
#line 1240 "asn1p_y.y"
                                       {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3490 "asn1p_y.c"
    break;

  case 91: /* ParameterArgumentName: Tag UntaggedType ':' Identifier  */
#line 1245 "asn1p_y.y"
                                          {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3501 "asn1p_y.c"
    break;

  case 92: /* ParameterArgumentName: Tag UntaggedType ':' TypeRefName  */
#line 1251 "asn1p_y.y"
                                           {
		(yyval.a_parg).governor = NULL;
		(yyval.a_parg).governor_expr = (yyvsp[-2].a_expr);
		(yyval.a_parg).governor_expr->tag = (yyvsp[-3].a_tag);
		(yyval.a_parg).argument = (yyvsp[0].tv_str);
	}
#line 3512 "asn1p_y.c"
    break;

  case 93: /* ActualParameterList: ActualParameter  */
#line 1260 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3522 "asn1p_y.c"
    break;

  case 94: /* ActualParameterList: ActualParameterList ',' ActualParameter  */
#line 1265 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3531 "asn1p_y.c"
    break;

  case 97: /* ActualParameter: Tag optTag UntaggedType  */
#line 1274 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 3543 "asn1p_y.c"
    break;

  case 98: /* ActualParameter: SimpleValue  */
#line 1281 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3556 "asn1p_y.c"
    break;

  case 99: /* ActualParameter: DefinedValue  */
#line 1289 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("?");
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 3569 "asn1p_y.c"
    break;

  case 100: /* ActualParameter: Identifier ':' Value  */
#line 1297 "asn1p_y.y"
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
#line 3588 "asn1p_y.c"
    break;

  case 101: /* $@3: %empty  */
#line 1311 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 3594 "asn1p_y.c"
    break;

  case 102: /* ActualParameter: '{' $@3 Opaque  */
#line 1311 "asn1p_y.y"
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
#line 3611 "asn1p_y.c"
    break;

  case 103: /* optComponentTypeLists: %empty  */
#line 1340 "asn1p_y.y"
        { (yyval.a_expr) = NEW_EXPR(); }
#line 3617 "asn1p_y.c"
    break;

  case 104: /* optComponentTypeLists: ComponentTypeLists  */
#line 1341 "asn1p_y.y"
                             { (yyval.a_expr) = (yyvsp[0].a_expr); }
#line 3623 "asn1p_y.c"
    break;

  case 105: /* ComponentTypeLists: ComponentType  */
#line 1344 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3633 "asn1p_y.c"
    break;

  case 106: /* ComponentTypeLists: ComponentTypeLists ',' ComponentType  */
#line 1349 "asn1p_y.y"
                                               {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3645 "asn1p_y.c"
    break;

  case 107: /* ComponentTypeLists: ComponentTypeLists ',' TOK_VBracketLeft optVersionNumber ComponentTypeLists TOK_VBracketRight  */
#line 1356 "asn1p_y.y"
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
#line 3660 "asn1p_y.c"
    break;

  case 108: /* optVersionNumber: %empty  */
#line 1370 "asn1p_y.y"
        { (yyval.a_int) = -1; }
#line 3666 "asn1p_y.c"
    break;

  case 109: /* optVersionNumber: "number" ':'  */
#line 1371 "asn1p_y.y"
                         { (yyval.a_int) = (yyvsp[-1].a_int); }
#line 3672 "asn1p_y.c"
    break;

  case 110: /* ComponentType: Identifier MaybeIndirectTaggedType optMarker  */
#line 1375 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3685 "asn1p_y.c"
    break;

  case 111: /* ComponentType: Identifier SelectionType optMarker  */
#line 1383 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
	}
#line 3698 "asn1p_y.c"
    break;

  case 112: /* ComponentType: SelectionType optMarker  */
#line 1391 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_name_selection((yyval.a_expr));
	}
#line 3709 "asn1p_y.c"
    break;

  case 113: /* ComponentType: MaybeIndirectTaggedType optMarker  */
#line 1397 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyvsp[0].a_marker).flags |= (yyval.a_expr)->marker.flags;
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3720 "asn1p_y.c"
    break;

  case 114: /* ComponentType: TOK_COMPONENTS TOK_OF MaybeIndirectTaggedType  */
#line 1403 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->meta_type = (yyvsp[0].a_expr)->meta_type;
		(yyval.a_expr)->expr_type = A1TC_COMPONENTS_OF;
		(yyval.a_expr)->_lineno = (yyvsp[0].a_expr)->_lineno = (yyvsp[-1].a_int);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3733 "asn1p_y.c"
    break;

  case 115: /* ComponentType: ExtensionAndException  */
#line 1411 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3741 "asn1p_y.c"
    break;

  case 116: /* AlternativeTypeLists: AlternativeType  */
#line 1417 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3751 "asn1p_y.c"
    break;

  case 117: /* AlternativeTypeLists: AlternativeTypeLists ',' AlternativeType  */
#line 1422 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type != A1TC_EXTENSIBLE
		   && check_version_number((yyval.a_expr), -1))
			YYABORT;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3763 "asn1p_y.c"
    break;

  case 118: /* AlternativeTypeLists: AlternativeTypeLists ',' TOK_VBracketLeft optVersionNumber AlternativeGroupTypes TOK_VBracketRight  */
#line 1433 "asn1p_y.y"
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
#line 3788 "asn1p_y.c"
    break;

  case 119: /* AlternativeGroupTypes: AlternativeType  */
#line 1456 "asn1p_y.y"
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
#line 3804 "asn1p_y.c"
    break;

  case 120: /* AlternativeGroupTypes: AlternativeGroupTypes ',' AlternativeType  */
#line 1467 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		if((yyvsp[0].a_expr)->expr_type == A1TC_EXTENSIBLE) {
			fprintf(stderr, "ERROR: \"...\" in a [[ ]] group at "
				"line %d (X.680 29.1)\n", (yyvsp[0].a_expr)->_lineno);
			YYABORT;
		}
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3818 "asn1p_y.c"
    break;

  case 121: /* AlternativeType: Identifier MaybeIndirectTaggedType  */
#line 1479 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3829 "asn1p_y.c"
    break;

  case 122: /* AlternativeType: Identifier SelectionType  */
#line 1485 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		assert((yyval.a_expr)->Identifier == 0);
		(yyval.a_expr)->Identifier = (yyvsp[-1].tv_str);
		name_line((yyval.a_expr), (yyvsp[-1].tv_str));
	}
#line 3840 "asn1p_y.c"
    break;

  case 123: /* AlternativeType: SelectionType  */
#line 1491 "asn1p_y.y"
                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_name_selection((yyval.a_expr));
	}
#line 3849 "asn1p_y.c"
    break;

  case 124: /* AlternativeType: ExtensionAndException  */
#line 1495 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
	}
#line 3857 "asn1p_y.c"
    break;

  case 125: /* AlternativeType: MaybeIndirectTaggedType  */
#line 1498 "asn1p_y.y"
                                  {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		_fixup_anonymous_identifier((yyval.a_expr));
	}
#line 3866 "asn1p_y.c"
    break;

  case 126: /* ObjectClass: TOK_CLASS '{' FieldSpec '}' optWithSyntax  */
#line 1505 "asn1p_y.y"
                                                  {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		checkmem((yyval.a_expr));
		(yyval.a_expr)->with_syntax = (yyvsp[0].a_wsynt);
		assert((yyval.a_expr)->expr_type == A1TC_CLASSDEF);
		assert((yyval.a_expr)->meta_type == AMT_OBJECTCLASS);
	}
#line 3878 "asn1p_y.c"
    break;

  case 127: /* optUNIQUE: %empty  */
#line 1515 "asn1p_y.y"
        { (yyval.a_int) = 0; }
#line 3884 "asn1p_y.c"
    break;

  case 128: /* optUNIQUE: TOK_UNIQUE  */
#line 1516 "asn1p_y.y"
                     { (yyval.a_int) = 1; }
#line 3890 "asn1p_y.c"
    break;

  case 129: /* FieldSpec: ClassField  */
#line 1520 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_CLASSDEF;
		(yyval.a_expr)->meta_type = AMT_OBJECTCLASS;
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3902 "asn1p_y.c"
    break;

  case 130: /* FieldSpec: FieldSpec ',' ClassField  */
#line 1527 "asn1p_y.y"
                                   {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 3911 "asn1p_y.c"
    break;

  case 131: /* ClassField: TOK_typefieldreference  */
#line 1537 "asn1p_y.y"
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
#line 3926 "asn1p_y.c"
    break;

  case 132: /* ClassField: TOK_typefieldreference TOK_OPTIONAL  */
#line 1547 "asn1p_y.y"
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
#line 3941 "asn1p_y.c"
    break;

  case 133: /* ClassField: TOK_typefieldreference TOK_DEFAULT Type  */
#line 1558 "asn1p_y.y"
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
#line 3957 "asn1p_y.c"
    break;

  case 134: /* ClassField: TOK_valuefieldreference Type optUNIQUE optMarker  */
#line 1571 "asn1p_y.y"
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
#line 3972 "asn1p_y.c"
    break;

  case 135: /* ClassField: TOK_valuefieldreference TOK_capitalreference TOK_UNIQUE optMarker  */
#line 1587 "asn1p_y.y"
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
#line 3998 "asn1p_y.c"
    break;

  case 136: /* ClassField: TOK_valuefieldreference TOK_capitalreference ManyConstraints optUNIQUE optMarker  */
#line 1613 "asn1p_y.y"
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
#line 4025 "asn1p_y.c"
    break;

  case 137: /* ClassField: TOK_valuefieldreference ClassFieldTypeRef optUNIQUE optMarker  */
#line 1642 "asn1p_y.y"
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
#line 4041 "asn1p_y.c"
    break;

  case 138: /* ClassField: TOK_valuefieldreference FieldName optMarker  */
#line 1655 "asn1p_y.y"
                                                      {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4055 "asn1p_y.c"
    break;

  case 139: /* ClassField: TOK_valuefieldreference DefinedObjectClass optMarker  */
#line 1666 "asn1p_y.y"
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
#line 4070 "asn1p_y.c"
    break;

  case 140: /* ClassField: TOK_typefieldreference FieldName optMarker  */
#line 1678 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = NEW_EXPR();
		(yyval.a_expr)->Identifier = (yyvsp[-2].tv_str);
		name_line((yyval.a_expr), (yyvsp[-2].tv_str));
		(yyval.a_expr)->meta_type = AMT_OBJECTFIELD;
		(yyval.a_expr)->expr_type = A1TC_CLASSFIELD_VTVSFS;
		(yyval.a_expr)->reference = (yyvsp[-1].a_ref);
		(yyval.a_expr)->marker = (yyvsp[0].a_marker);
	}
#line 4084 "asn1p_y.c"
    break;

  case 141: /* ClassField: TOK_typefieldreference Type optMarker  */
#line 1689 "asn1p_y.y"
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
#line 4099 "asn1p_y.c"
    break;

  case 142: /* ClassField: TOK_typefieldreference TOK_capitalreference ManyConstraints optMarker  */
#line 1701 "asn1p_y.y"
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
#line 4125 "asn1p_y.c"
    break;

  case 143: /* ClassField: TOK_typefieldreference ClassFieldTypeRef optMarker  */
#line 1724 "asn1p_y.y"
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
#line 4140 "asn1p_y.c"
    break;

  case 144: /* ClassField: TOK_typefieldreference DefinedObjectClass optMarker  */
#line 1736 "asn1p_y.y"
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
#line 4155 "asn1p_y.c"
    break;

  case 146: /* ClassFieldTypeRef: ClassFieldTypeRef0 ManyConstraints  */
#line 1750 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 4164 "asn1p_y.c"
    break;

  case 147: /* ClassFieldTypeRef0: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1757 "asn1p_y.y"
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
#line 4189 "asn1p_y.c"
    break;

  case 148: /* ClassFieldTypeRef0: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 1777 "asn1p_y.y"
                                                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_expr)->reference);
		(yyval.a_expr)->expr_type = A1TC_REFERENCE;
		(yyval.a_expr)->meta_type = AMT_TYPEREF;
	}
#line 4202 "asn1p_y.c"
    break;

  case 149: /* ClassFieldTypeRef0: TOK_capitalreference '{' ActualParameterList '}'  */
#line 1785 "asn1p_y.y"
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
#line 4221 "asn1p_y.c"
    break;

  case 150: /* optWithSyntax: %empty  */
#line 1802 "asn1p_y.y"
        { (yyval.a_wsynt) = 0; }
#line 4227 "asn1p_y.c"
    break;

  case 151: /* optWithSyntax: WithSyntax  */
#line 1803 "asn1p_y.y"
                     {
		(yyval.a_wsynt) = (yyvsp[0].a_wsynt);
	}
#line 4235 "asn1p_y.c"
    break;

  case 152: /* $@4: %empty  */
#line 1810 "asn1p_y.y"
                { asn1p_lexer_hack_enable_with_syntax(); }
#line 4241 "asn1p_y.c"
    break;

  case 153: /* WithSyntax: TOK_WITH TOK_SYNTAX '{' $@4 WithSyntaxList '}'  */
#line 1812 "asn1p_y.y"
                    {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
	}
#line 4249 "asn1p_y.c"
    break;

  case 154: /* WithSyntaxList: WithSyntaxToken  */
#line 1818 "asn1p_y.y"
                        {
		(yyval.a_wsynt) = asn1p_wsyntx_new();
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4258 "asn1p_y.c"
    break;

  case 155: /* WithSyntaxList: WithSyntaxList WithSyntaxToken  */
#line 1822 "asn1p_y.y"
                                         {
		(yyval.a_wsynt) = (yyvsp[-1].a_wsynt);
		TQ_ADD(&((yyval.a_wsynt)->chunks), (yyvsp[0].a_wchunk), next);
	}
#line 4267 "asn1p_y.c"
    break;

  case 156: /* WithSyntaxToken: TOK_whitespace  */
#line 1829 "asn1p_y.y"
                       {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_opaque).buf, 0);
		(yyval.a_wchunk)->type = WC_WHITESPACE;
	}
#line 4276 "asn1p_y.c"
    break;

  case 157: /* WithSyntaxToken: TOK_Literal  */
#line 1833 "asn1p_y.y"
                      {
		if(wsyntx_reserved_word((yyvsp[0].tv_str)))
		{
			fprintf(stderr, "ERROR: \"%s\" at line %d is a reserved word which "
				"must not be a literal of WITH SYNTAX\n", (yyvsp[0].tv_str), yylineno);
			return asn1p_report("Forbidden WITH SYNTAX literal (X.681 10.6)");
		}
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].tv_str), 0);
	}
#line 4290 "asn1p_y.c"
    break;

  case 158: /* WithSyntaxToken: PrimitiveFieldReference  */
#line 1842 "asn1p_y.y"
                                  {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromstring((yyvsp[0].a_refcomp).name, 0);
		(yyval.a_wchunk)->type = WC_FIELD;
	}
#line 4299 "asn1p_y.c"
    break;

  case 159: /* WithSyntaxToken: '[' WithSyntaxList ']'  */
#line 1846 "asn1p_y.y"
                                 {
		(yyval.a_wchunk) = asn1p_wsyntx_chunk_fromsyntax((yyvsp[-1].a_wsynt));
	}
#line 4307 "asn1p_y.c"
    break;

  case 160: /* ExtensionAndException: "..."  */
#line 1852 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4320 "asn1p_y.c"
    break;

  case 161: /* ExtensionAndException: "..." '!' ExceptionIdentification  */
#line 1860 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4334 "asn1p_y.c"
    break;

  case 164: /* ExceptionIdentification: UntaggedType ':' Value  */
#line 1879 "asn1p_y.y"
                                 {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4344 "asn1p_y.c"
    break;

  case 165: /* ExceptionIdentification: SelectionType ':' Value  */
#line 1884 "asn1p_y.y"
                                  {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4354 "asn1p_y.c"
    break;

  case 166: /* ExceptionIdentification: Tag optTag UntaggedType ':' Value  */
#line 1890 "asn1p_y.y"
                                            {
		asn1p_expr_free((yyvsp[-2].a_expr));
		asn1p_value_free((yyvsp[0].a_value));
		(yyval.a_value) = 0;
	}
#line 4364 "asn1p_y.c"
    break;

  case 169: /* SelectionType: "identifier" '<' Type  */
#line 1904 "asn1p_y.y"
                                {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem((yyval.a_expr));
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4374 "asn1p_y.c"
    break;

  case 170: /* SelectionType: Tag optTag "identifier" '<' Type  */
#line 1909 "asn1p_y.y"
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
#line 4389 "asn1p_y.c"
    break;

  case 171: /* TaggedType: optTag UntaggedType  */
#line 1921 "asn1p_y.y"
                        {
        (yyval.a_expr) = (yyvsp[0].a_expr);
        (yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
        (yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
        (yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
    }
#line 4400 "asn1p_y.c"
    break;

  case 172: /* DefinedUntaggedType: DefinedType optManyConstraints  */
#line 1930 "asn1p_y.y"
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
#line 4424 "asn1p_y.c"
    break;

  case 173: /* UntaggedType: TypeDeclaration optManyConstraints  */
#line 1952 "asn1p_y.y"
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
#line 4448 "asn1p_y.c"
    break;

  case 174: /* MaybeIndirectTaggedType: optTag MaybeIndirectTypeDeclaration optManyConstraints  */
#line 1974 "asn1p_y.y"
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
#line 4475 "asn1p_y.c"
    break;

  case 175: /* NSTD_IndirectMarker: %empty  */
#line 1999 "asn1p_y.y"
        {
		(yyval.a_int) = asn1p_as_pointer ? EM_INDIRECT : 0;
		asn1p_as_pointer = 0;
	}
#line 4484 "asn1p_y.c"
    break;

  case 176: /* ElementSelection: "identifier" '<' MaybeIndirectTypeDeclaration  */
#line 2010 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4493 "asn1p_y.c"
    break;

  case 177: /* ElementSelection: "identifier" '<' ElementSelection  */
#line 2014 "asn1p_y.y"
                                              {
		(yyval.a_expr) = (yyvsp[0].a_expr);
		checkmem(_add_selection((yyval.a_expr), (yyvsp[-2].tv_str)));
	}
#line 4502 "asn1p_y.c"
    break;

  case 178: /* MaybeIndirectTypeDeclaration: NSTD_IndirectMarker TypeDeclaration  */
#line 2021 "asn1p_y.y"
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
#line 4523 "asn1p_y.c"
    break;

  case 183: /* ConstructedType: TOK_CHOICE '{' AlternativeTypeLists '}'  */
#line 2049 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_CHOICE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4534 "asn1p_y.c"
    break;

  case 184: /* ConstructedType: TOK_SEQUENCE '{' optComponentTypeLists '}'  */
#line 2055 "asn1p_y.y"
                                                     {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SEQUENCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4545 "asn1p_y.c"
    break;

  case 185: /* ConstructedType: TOK_SET '{' optComponentTypeLists '}'  */
#line 2061 "asn1p_y.y"
                                                {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		assert((yyval.a_expr)->expr_type == A1TC_INVALID);
		(yyval.a_expr)->expr_type = ASN_CONSTR_SET;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4556 "asn1p_y.c"
    break;

  case 186: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF ElementSelection  */
#line 2067 "asn1p_y.y"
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
#line 4571 "asn1p_y.c"
    break;

  case 187: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2077 "asn1p_y.y"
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
#line 4586 "asn1p_y.c"
    break;

  case 188: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2087 "asn1p_y.y"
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
#line 4605 "asn1p_y.c"
    break;

  case 189: /* ConstructedType: TOK_SEQUENCE optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2101 "asn1p_y.y"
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
#line 4624 "asn1p_y.c"
    break;

  case 190: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF ElementSelection  */
#line 2115 "asn1p_y.y"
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
#line 4639 "asn1p_y.c"
    break;

  case 191: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF Identifier ElementSelection  */
#line 2125 "asn1p_y.y"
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
#line 4654 "asn1p_y.c"
    break;

  case 192: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier Tag optTag ElementSelection  */
#line 2135 "asn1p_y.y"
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
#line 4673 "asn1p_y.c"
    break;

  case 193: /* ConstructedType: TOK_SET optSizeOrConstraint TOK_OF optIdentifier optTag MaybeIndirectTypeDeclaration  */
#line 2149 "asn1p_y.y"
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
#line 4692 "asn1p_y.c"
    break;

  case 194: /* ConstructedType: TOK_ANY  */
#line 2163 "asn1p_y.y"
                                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_TYPE_ANY;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4703 "asn1p_y.c"
    break;

  case 195: /* ConstructedType: TOK_ANY TOK_DEFINED TOK_BY Identifier  */
#line 2169 "asn1p_y.y"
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
#line 4720 "asn1p_y.c"
    break;

  case 196: /* ConstructedType: TOK_INSTANCE TOK_OF ComplexTypeReference  */
#line 2181 "asn1p_y.y"
                                                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->reference = (yyvsp[0].a_ref);
		(yyval.a_expr)->expr_type = A1TC_INSTANCE;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 4732 "asn1p_y.c"
    break;

  case 197: /* ComplexTypeReference: TOK_typereference  */
#line 2196 "asn1p_y.y"
                          {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_UNKNOWN);
		checkmem(ret == 0);
		free((yyvsp[0].tv_str));
	}
#line 4745 "asn1p_y.c"
    break;

  case 198: /* ComplexTypeReference: TOK_capitalreference  */
#line 2204 "asn1p_y.y"
                               {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
		checkmem(ret == 0);
	}
#line 4758 "asn1p_y.c"
    break;

  case 199: /* ComplexTypeReference: TOK_typereference '.' TypeRefName  */
#line 2212 "asn1p_y.y"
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
#line 4774 "asn1p_y.c"
    break;

  case 200: /* ComplexTypeReference: TOK_capitalreference '.' TypeRefName  */
#line 2223 "asn1p_y.y"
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
#line 4790 "asn1p_y.c"
    break;

  case 201: /* ComplexTypeReference: TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2238 "asn1p_y.y"
                                                            {
		(yyval.a_ref) = named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4799 "asn1p_y.c"
    break;

  case 202: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2242 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4809 "asn1p_y.c"
    break;

  case 203: /* ComplexTypeReference: TOK_typereference '.' TOK_typereference '.' ComplexTypeReferenceAmpList  */
#line 2247 "asn1p_y.y"
                                                                                  {
		(yyval.a_ref) = named_field_ref((yyvsp[-4].tv_str), RLT_UNKNOWN,
			named_field_ref((yyvsp[-2].tv_str), RLT_UNKNOWN, (yyvsp[0].a_ref)));
		checkmem((yyval.a_ref));
	}
#line 4819 "asn1p_y.c"
    break;

  case 204: /* ComplexTypeReference: TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2252 "asn1p_y.y"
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
#line 4843 "asn1p_y.c"
    break;

  case 205: /* ComplexTypeReference: TOK_typereference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2277 "asn1p_y.y"
                                                                                     {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4852 "asn1p_y.c"
    break;

  case 206: /* ComplexTypeReference: TOK_capitalreference '.' TOK_capitalreference '.' ComplexTypeReferenceAmpList  */
#line 2281 "asn1p_y.y"
                                                                                        {
		(yyval.a_ref) = qualified_class_field((yyvsp[-4].tv_str), (yyvsp[-2].tv_str), (yyvsp[0].a_ref));
		checkmem((yyval.a_ref));
	}
#line 4861 "asn1p_y.c"
    break;

  case 207: /* ComplexTypeReference: TOK_typefromobject  */
#line 2289 "asn1p_y.y"
                             {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, NULL, (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4870 "asn1p_y.c"
    break;

  case 208: /* ComplexTypeReference: TOK_typereference '.' TOK_typefromobject  */
#line 2293 "asn1p_y.y"
                                                   {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4879 "asn1p_y.c"
    break;

  case 209: /* ComplexTypeReference: TOK_capitalreference '.' TOK_typefromobject  */
#line 2297 "asn1p_y.y"
                                                      {
		(yyval.a_ref) = object_field_ref(yylineno, currentModule, (yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem((yyval.a_ref));
	}
#line 4888 "asn1p_y.c"
    break;

  case 210: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceElement  */
#line 2304 "asn1p_y.y"
                                    {
		int ret;
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		checkmem((yyval.a_ref));
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4901 "asn1p_y.c"
    break;

  case 211: /* ComplexTypeReferenceAmpList: ComplexTypeReferenceAmpList '.' ComplexTypeReferenceElement  */
#line 2312 "asn1p_y.y"
                                                                      {
		int ret;
		(yyval.a_ref) = (yyvsp[-2].a_ref);
		ret = asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].a_refcomp).name, (yyvsp[0].a_refcomp).lex_type);
		free((yyvsp[0].a_refcomp).name);
		checkmem(ret == 0);
	}
#line 4913 "asn1p_y.c"
    break;

  case 213: /* PrimitiveFieldReference: TOK_typefieldreference  */
#line 2325 "asn1p_y.y"
                               {
		(yyval.a_refcomp).lex_type = RLT_AmpUppercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4922 "asn1p_y.c"
    break;

  case 214: /* PrimitiveFieldReference: TOK_valuefieldreference  */
#line 2330 "asn1p_y.y"
                                  {
		(yyval.a_refcomp).lex_type = RLT_Amplowercase;
		(yyval.a_refcomp).name = (yyvsp[0].tv_str);
	}
#line 4931 "asn1p_y.c"
    break;

  case 215: /* FieldName: TOK_typefieldreference  */
#line 2339 "asn1p_y.y"
                               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4941 "asn1p_y.c"
    break;

  case 216: /* FieldName: FieldName '.' TOK_typefieldreference  */
#line 2344 "asn1p_y.y"
                                               {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_AmpUppercase);
		free((yyvsp[0].tv_str));
	}
#line 4951 "asn1p_y.c"
    break;

  case 217: /* FieldName: FieldName '.' TOK_valuefieldreference  */
#line 2349 "asn1p_y.y"
                                                {
		(yyval.a_ref) = (yyval.a_ref);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_Amplowercase);
		free((yyvsp[0].tv_str));
	}
#line 4961 "asn1p_y.c"
    break;

  case 218: /* DefinedObjectClass: TOK_capitalreference  */
#line 2357 "asn1p_y.y"
                             {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		free((yyvsp[0].tv_str));
	}
#line 4971 "asn1p_y.c"
    break;

  case 219: /* DefinedObjectClass: TOK_capitalreference '.' TOK_capitalreference  */
#line 2363 "asn1p_y.y"
                                                        {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_CAPITALS);
		(yyval.a_ref)->via_module = (yyvsp[-2].tv_str);
		free((yyvsp[0].tv_str));
	}
#line 4982 "asn1p_y.c"
    break;

  case 220: /* ValueAssignment: Identifier Type TOK_PPEQ TypedValue  */
#line 2378 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-3].tv_str));
	}
#line 4995 "asn1p_y.c"
    break;

  case 221: /* ValueAssignment: Identifier '{' ParameterArgumentList '}' Type TOK_PPEQ TypedValue  */
#line 2387 "asn1p_y.y"
                                                                            {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		assert((yyval.a_expr)->Identifier == NULL);
		(yyval.a_expr)->Identifier = (yyvsp[-6].tv_str);
		(yyval.a_expr)->lhs_params = (yyvsp[-4].a_plist);
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
		name_line((yyval.a_expr), (yyvsp[-6].tv_str));
	}
#line 5009 "asn1p_y.c"
    break;

  case 223: /* Value: TOK_CONTAINING Value  */
#line 2400 "asn1p_y.y"
                               {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CONTAINING;
		(yyval.a_value)->value.v_value = (yyvsp[0].a_value);
	}
#line 5020 "asn1p_y.c"
    break;

  case 226: /* NonContainingValue: Identifier ':' Value  */
#line 2411 "asn1p_y.y"
                               {
		/* ChoiceValue ::= identifier ":" Value (X.680 29.8) */
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_CHOICE_IDENTIFIER;
		(yyval.a_value)->value.choice_identifier.identifier = (yyvsp[-2].tv_str);
		(yyval.a_value)->value.choice_identifier.value = (yyvsp[0].a_value);
	}
#line 5033 "asn1p_y.c"
    break;

  case 227: /* $@5: %empty  */
#line 2419 "asn1p_y.y"
              { asn1p_lexer_hack_push_opaque_state(); }
#line 5039 "asn1p_y.c"
    break;

  case 228: /* NonContainingValue: '{' $@5 Opaque  */
#line 2419 "asn1p_y.y"
                                                               {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_UNPARSED;
		checkmem(asn1p_value_blank_comments((yyval.a_value)) == 0);
	}
#line 5050 "asn1p_y.c"
    break;

  case 229: /* SimpleValue: TOK_NULL  */
#line 2428 "asn1p_y.y"
                 {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_NULL;
	}
#line 5060 "asn1p_y.c"
    break;

  case 230: /* SimpleValue: TOK_FALSE  */
#line 2433 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint(0);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_FALSE;
	}
#line 5070 "asn1p_y.c"
    break;

  case 231: /* SimpleValue: TOK_TRUE  */
#line 2438 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint(1);
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TRUE;
	}
#line 5080 "asn1p_y.c"
    break;

  case 236: /* ValueActuals: '{' ActualParameterList '}'  */
#line 2451 "asn1p_y.y"
                                    { (yyval.a_expr) = (yyvsp[-1].a_expr); }
#line 5086 "asn1p_y.c"
    break;

  case 237: /* ValueActuals: TOK_tuple  */
#line 2453 "asn1p_y.y"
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
#line 5106 "asn1p_y.c"
    break;

  case 238: /* ValueActuals: TOK_quadruple  */
#line 2468 "asn1p_y.y"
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
#line 5126 "asn1p_y.c"
    break;

  case 240: /* DefinedValue: TOK_valuefromobject  */
#line 2488 "asn1p_y.y"
                              {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			NULL, (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5138 "asn1p_y.c"
    break;

  case 241: /* DefinedValue: TOK_typereference '.' TOK_valuefromobject  */
#line 2495 "asn1p_y.y"
                                                    {
		asn1p_ref_t *ref = object_field_ref(yylineno, currentModule,
			(yyvsp[-2].tv_str), (yyvsp[0].tv_str));
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
	}
#line 5150 "asn1p_y.c"
    break;

  case 242: /* DefinedValue: IdentifierAsReference ValueActuals  */
#line 2503 "asn1p_y.y"
                                             {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[-1].a_ref), 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[0].a_expr);
	}
#line 5160 "asn1p_y.c"
    break;

  case 243: /* DefinedValue: IdentifierAsReference ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2512 "asn1p_y.y"
                                                                             {
		asn1p_ref_t *ref = (yyvsp[-3].a_ref);
		checkmem(append_fields(ref, (yyvsp[0].a_ref)) == 0);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5172 "asn1p_y.c"
    break;

  case 244: /* DefinedValue: TOK_typereference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2519 "asn1p_y.y"
                                                                                        {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5186 "asn1p_y.c"
    break;

  case 245: /* DefinedValue: TOK_capitalreference '.' Identifier ValueActuals '.' ComplexTypeReferenceAmpList  */
#line 2528 "asn1p_y.y"
                                                                                           {
		asn1p_ref_t *ref = named_field_ref((yyvsp[-3].tv_str), RLT_lowercase, (yyvsp[0].a_ref));
		checkmem(ref);
		ref = named_field_ref((yyvsp[-5].tv_str), RLT_UNKNOWN, ref);
		checkmem(ref);
		(yyval.a_value) = asn1p_value_fromref(ref, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->pspecs = (yyvsp[-2].a_expr);
	}
#line 5200 "asn1p_y.c"
    break;

  case 246: /* DefinedValue: TOK_typereference '.' Identifier  */
#line 2543 "asn1p_y.y"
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
#line 5219 "asn1p_y.c"
    break;

  case 247: /* DefinedValue: TOK_capitalreference '.' Identifier  */
#line 2557 "asn1p_y.y"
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
#line 5238 "asn1p_y.c"
    break;

  case 248: /* DefinedValue: TOK_typereference '.' Identifier '{' ActualParameterList '}'  */
#line 2575 "asn1p_y.y"
                                                                       {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5247 "asn1p_y.c"
    break;

  case 249: /* DefinedValue: TOK_capitalreference '.' Identifier '{' ActualParameterList '}'  */
#line 2579 "asn1p_y.y"
                                                                          {
		(yyval.a_value) = external_pvalue(yylineno, currentModule, (yyvsp[-5].tv_str), (yyvsp[-3].tv_str), (yyvsp[-1].a_expr));
		checkmem((yyval.a_value));
	}
#line 5256 "asn1p_y.c"
    break;

  case 250: /* RestrictedCharacterStringValue: TOK_cstring  */
#line 2587 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_value));
		(yyval.a_value)->string_folded = (yyvsp[0].tv_opaque).folded;
	}
#line 5266 "asn1p_y.c"
    break;

  case 251: /* RestrictedCharacterStringValue: TOK_tuple  */
#line 2592 "asn1p_y.y"
                    {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_TUPLE;
	}
#line 5276 "asn1p_y.c"
    break;

  case 252: /* RestrictedCharacterStringValue: TOK_quadruple  */
#line 2597 "asn1p_y.y"
                        {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
		(yyval.a_value)->type = ATV_QUADRUPLE;
	}
#line 5286 "asn1p_y.c"
    break;

  case 253: /* Opaque: OpaqueFirstToken  */
#line 2604 "asn1p_y.y"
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
#line 5302 "asn1p_y.c"
    break;

  case 254: /* Opaque: Opaque TOK_opaque  */
#line 2615 "asn1p_y.y"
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
#line 5319 "asn1p_y.c"
    break;

  case 256: /* OpaqueFirstToken: Identifier  */
#line 2630 "asn1p_y.y"
                 {
        (yyval.tv_opaque).len = strlen((yyvsp[0].tv_str));
        (yyval.tv_opaque).buf = (yyvsp[0].tv_str);
    }
#line 5328 "asn1p_y.c"
    break;

  case 257: /* BasicTypeId: TOK_NULL  */
#line 2636 "asn1p_y.y"
                 { (yyval.a_type) = ASN_BASIC_NULL; }
#line 5334 "asn1p_y.c"
    break;

  case 259: /* BasicTypeIdNotNull: TOK_BOOLEAN  */
#line 2642 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_BOOLEAN; }
#line 5340 "asn1p_y.c"
    break;

  case 260: /* BasicTypeIdNotNull: TOK_REAL  */
#line 2643 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_REAL; }
#line 5346 "asn1p_y.c"
    break;

  case 261: /* BasicTypeIdNotNull: TOK_OCTET TOK_STRING  */
#line 2644 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_OCTET_STRING; }
#line 5352 "asn1p_y.c"
    break;

  case 262: /* BasicTypeIdNotNull: TOK_OBJECT TOK_IDENTIFIER  */
#line 2645 "asn1p_y.y"
                                    { (yyval.a_type) = ASN_BASIC_OBJECT_IDENTIFIER; }
#line 5358 "asn1p_y.c"
    break;

  case 263: /* BasicTypeIdNotNull: TOK_RELATIVE_OID  */
#line 2646 "asn1p_y.y"
                           { (yyval.a_type) = ASN_BASIC_RELATIVE_OID; }
#line 5364 "asn1p_y.c"
    break;

  case 264: /* BasicTypeIdNotNull: TOK_EXTERNAL  */
#line 2647 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_EXTERNAL; }
#line 5370 "asn1p_y.c"
    break;

  case 265: /* BasicTypeIdNotNull: TOK_EMBEDDED TOK_PDV  */
#line 2648 "asn1p_y.y"
                               { (yyval.a_type) = ASN_BASIC_EMBEDDED_PDV; }
#line 5376 "asn1p_y.c"
    break;

  case 266: /* BasicTypeIdNotNull: TOK_CHARACTER TOK_STRING  */
#line 2649 "asn1p_y.y"
                                   { (yyval.a_type) = ASN_BASIC_CHARACTER_STRING; }
#line 5382 "asn1p_y.c"
    break;

  case 267: /* BasicTypeIdNotNull: TOK_UTCTime  */
#line 2650 "asn1p_y.y"
                      { (yyval.a_type) = ASN_BASIC_UTCTime; }
#line 5388 "asn1p_y.c"
    break;

  case 268: /* BasicTypeIdNotNull: TOK_GeneralizedTime  */
#line 2651 "asn1p_y.y"
                              { (yyval.a_type) = ASN_BASIC_GeneralizedTime; }
#line 5394 "asn1p_y.c"
    break;

  case 269: /* BasicTypeIdNotNull: TOK_TIME  */
#line 2652 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_TIME; }
#line 5400 "asn1p_y.c"
    break;

  case 270: /* BasicTypeIdNotNull: TOK_DATE  */
#line 2653 "asn1p_y.y"
                   { (yyval.a_type) = ASN_BASIC_DATE; }
#line 5406 "asn1p_y.c"
    break;

  case 271: /* BasicTypeIdNotNull: TOK_TIME_OF_DAY  */
#line 2654 "asn1p_y.y"
                          { (yyval.a_type) = ASN_BASIC_TIME_OF_DAY; }
#line 5412 "asn1p_y.c"
    break;

  case 272: /* BasicTypeIdNotNull: TOK_DATE_TIME  */
#line 2655 "asn1p_y.y"
                        { (yyval.a_type) = ASN_BASIC_DATE_TIME; }
#line 5418 "asn1p_y.c"
    break;

  case 273: /* BasicTypeIdNotNull: TOK_DURATION  */
#line 2656 "asn1p_y.y"
                       { (yyval.a_type) = ASN_BASIC_DURATION; }
#line 5424 "asn1p_y.c"
    break;

  case 276: /* BasicTypeId_UniverationCompatible: TOK_INTEGER  */
#line 2665 "asn1p_y.y"
                    { (yyval.a_type) = ASN_BASIC_INTEGER; }
#line 5430 "asn1p_y.c"
    break;

  case 277: /* BasicTypeId_UniverationCompatible: TOK_ENUMERATED  */
#line 2666 "asn1p_y.y"
                         { (yyval.a_type) = ASN_BASIC_ENUMERATED; }
#line 5436 "asn1p_y.c"
    break;

  case 278: /* BasicTypeId_UniverationCompatible: TOK_BIT TOK_STRING  */
#line 2667 "asn1p_y.y"
                             { (yyval.a_type) = ASN_BASIC_BIT_STRING; }
#line 5442 "asn1p_y.c"
    break;

  case 279: /* BuiltinType: BasicTypeId  */
#line 2671 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[0].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 5453 "asn1p_y.c"
    break;

  case 281: /* NamedBuiltinType: TOK_INTEGER '{' NamedNumberList '}'  */
#line 2681 "asn1p_y.y"
                                        {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_INTEGER;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5463 "asn1p_y.c"
    break;

  case 282: /* NamedBuiltinType: TOK_ENUMERATED '{' Enumerations '}'  */
#line 2686 "asn1p_y.y"
                                          {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_ENUMERATED;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5473 "asn1p_y.c"
    break;

  case 283: /* NamedBuiltinType: TOK_BIT TOK_STRING '{' NamedBitList '}'  */
#line 2691 "asn1p_y.y"
                                              {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5483 "asn1p_y.c"
    break;

  case 284: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' IdentifierList '}'  */
#line 2696 "asn1p_y.y"
                                                     {
        (yyval.a_expr) = (yyvsp[-1].a_expr);
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5493 "asn1p_y.c"
    break;

  case 285: /* NamedBuiltinType: TOK_ExtValue_BIT_STRING '{' '}'  */
#line 2701 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
        (yyval.a_expr)->expr_type = ASN_BASIC_BIT_STRING;
        (yyval.a_expr)->meta_type = AMT_TYPE;
    }
#line 5504 "asn1p_y.c"
    break;

  case 286: /* BasicString: TOK_BMPString  */
#line 2710 "asn1p_y.y"
                      { (yyval.a_type) = ASN_STRING_BMPString; }
#line 5510 "asn1p_y.c"
    break;

  case 287: /* BasicString: TOK_GeneralString  */
#line 2711 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GeneralString;
		fprintf(stderr, "WARNING: GeneralString is not fully supported\n");
	}
#line 5519 "asn1p_y.c"
    break;

  case 288: /* BasicString: TOK_GraphicString  */
#line 2715 "asn1p_y.y"
                            {
		(yyval.a_type) = ASN_STRING_GraphicString;
		fprintf(stderr, "WARNING: GraphicString is not fully supported\n");
	}
#line 5528 "asn1p_y.c"
    break;

  case 289: /* BasicString: TOK_IA5String  */
#line 2719 "asn1p_y.y"
                        { (yyval.a_type) = ASN_STRING_IA5String; }
#line 5534 "asn1p_y.c"
    break;

  case 290: /* BasicString: TOK_ISO646String  */
#line 2720 "asn1p_y.y"
                           { (yyval.a_type) = ASN_STRING_ISO646String; }
#line 5540 "asn1p_y.c"
    break;

  case 291: /* BasicString: TOK_NumericString  */
#line 2721 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_NumericString; }
#line 5546 "asn1p_y.c"
    break;

  case 292: /* BasicString: TOK_PrintableString  */
#line 2722 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_PrintableString; }
#line 5552 "asn1p_y.c"
    break;

  case 293: /* BasicString: TOK_T61String  */
#line 2723 "asn1p_y.y"
                        {
		(yyval.a_type) = ASN_STRING_T61String;
		fprintf(stderr, "WARNING: T61String is not fully supported\n");
	}
#line 5561 "asn1p_y.c"
    break;

  case 294: /* BasicString: TOK_TeletexString  */
#line 2727 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_TeletexString; }
#line 5567 "asn1p_y.c"
    break;

  case 295: /* BasicString: TOK_UniversalString  */
#line 2728 "asn1p_y.y"
                              { (yyval.a_type) = ASN_STRING_UniversalString; }
#line 5573 "asn1p_y.c"
    break;

  case 296: /* BasicString: TOK_UTF8String  */
#line 2729 "asn1p_y.y"
                         { (yyval.a_type) = ASN_STRING_UTF8String; }
#line 5579 "asn1p_y.c"
    break;

  case 297: /* BasicString: TOK_VideotexString  */
#line 2730 "asn1p_y.y"
                             {
		(yyval.a_type) = ASN_STRING_VideotexString;
		fprintf(stderr, "WARNING: VideotexString is not fully supported\n");
	}
#line 5588 "asn1p_y.c"
    break;

  case 298: /* BasicString: TOK_VisibleString  */
#line 2734 "asn1p_y.y"
                            { (yyval.a_type) = ASN_STRING_VisibleString; }
#line 5594 "asn1p_y.c"
    break;

  case 299: /* BasicString: TOK_ObjectDescriptor  */
#line 2735 "asn1p_y.y"
                               { (yyval.a_type) = ASN_STRING_ObjectDescriptor; }
#line 5600 "asn1p_y.c"
    break;

  case 304: /* optConstraint: %empty  */
#line 2747 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5606 "asn1p_y.c"
    break;

  case 306: /* optManyConstraints: %empty  */
#line 2752 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5612 "asn1p_y.c"
    break;

  case 308: /* optSizeOrConstraint: %empty  */
#line 2757 "asn1p_y.y"
        { (yyval.a_constr) = 0; }
#line 5618 "asn1p_y.c"
    break;

  case 310: /* optSizeOrConstraint: SizeConstraint  */
#line 2759 "asn1p_y.y"
                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[0].a_constr), 0);
	}
#line 5626 "asn1p_y.c"
    break;

  case 311: /* Constraint: '(' ConstraintSpec ')'  */
#line 2765 "asn1p_y.y"
                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), 0);
    }
#line 5634 "asn1p_y.c"
    break;

  case 312: /* Constraint: '(' ConstraintSpec '!' ExceptionIdentification ')'  */
#line 2769 "asn1p_y.y"
                                                             {
		/* Where it may stand is checked with the assignment. */
		(yyvsp[-3].a_constr)->_exception = 1;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-3].a_constr), 0);
		asn1p_value_free((yyvsp[-1].a_value));
    }
#line 5645 "asn1p_y.c"
    break;

  case 314: /* ManyConstraints: ManyConstraints Constraint  */
#line 2779 "asn1p_y.y"
                                     {
        if((yyvsp[0].a_constr)->type == ACT_CA_SET && (yyvsp[0].a_constr)->el_count == 1) {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr)->elements[0]);
        } else {
            CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_SET, (yyvsp[-1].a_constr), (yyvsp[0].a_constr));
        }
	}
#line 5657 "asn1p_y.c"
    break;

  case 318: /* ElementSetSpecs: "..."  */
#line 2793 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5666 "asn1p_y.c"
    break;

  case 320: /* ElementSetSpecs: ElementSetSpec ',' "..."  */
#line 2798 "asn1p_y.y"
                                      {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
   }
#line 5677 "asn1p_y.c"
    break;

  case 321: /* ElementSetSpecs: ElementSetSpec ',' "..." ',' ElementSetSpec  */
#line 2804 "asn1p_y.y"
                                                         {
       asn1p_constraint_t *ct;
       ct = asn1p_constraint_new(yylineno, currentModule);
       ct->type = ACT_EL_EXT;
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
       ct = (yyval.a_constr);
       CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
   }
#line 5690 "asn1p_y.c"
    break;

  case 323: /* ElementSetSpec: TOK_ALL TOK_EXCEPT Elements  */
#line 2816 "asn1p_y.y"
                                      {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5698 "asn1p_y.c"
    break;

  case 325: /* Unions: Unions UnionMark Intersections  */
#line 2823 "asn1p_y.y"
                                         {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5706 "asn1p_y.c"
    break;

  case 327: /* Intersections: Intersections IntersectionMark IntersectionElements  */
#line 2830 "asn1p_y.y"
                                                               {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5714 "asn1p_y.c"
    break;

  case 329: /* IntersectionElements: Elements TOK_EXCEPT Elements  */
#line 2838 "asn1p_y.y"
                                       {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5722 "asn1p_y.c"
    break;

  case 331: /* Elements: '(' ElementSetSpec ')'  */
#line 2845 "asn1p_y.y"
                             {
        int ret;
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_CA_SET;
        ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        checkmem(ret == 0);
    }
#line 5735 "asn1p_y.c"
    break;

  case 332: /* SubtypeElements: SingleValue  */
#line 2856 "asn1p_y.y"
                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = (yyvsp[0].a_value);
	}
#line 5746 "asn1p_y.c"
    break;

  case 333: /* SubtypeElements: ContainedSubtype  */
#line 2862 "asn1p_y.y"
                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_TYPE;
		(yyval.a_constr)->containedSubtype = (yyvsp[0].a_value);
	}
#line 5757 "asn1p_y.c"
    break;

  case 336: /* SubtypeElements: DefinedUntaggedType ':' TypedValue  */
#line 2875 "asn1p_y.y"
                                             {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5766 "asn1p_y.c"
    break;

  case 337: /* SubtypeElements: OpenTypeValueType ':' TypedValue  */
#line 2879 "asn1p_y.y"
                                           {
		(yyval.a_constr) = open_type_value_element((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_constr));
	}
#line 5775 "asn1p_y.c"
    break;

  case 338: /* SubtypeElements: "identifier" '.' ComplexTypeReferenceAmpList  */
#line 2887 "asn1p_y.y"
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
#line 5794 "asn1p_y.c"
    break;

  case 342: /* SubtypeElements: TOK_SETTINGS TOK_cstring  */
#line 2905 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_SETTINGS;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
	}
#line 5806 "asn1p_y.c"
    break;

  case 343: /* VSElementSetSpecs: "..."  */
#line 2915 "asn1p_y.y"
                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_EL_EXT;
	}
#line 5815 "asn1p_y.c"
    break;

  case 345: /* VSElementSetSpecs: VSElementSetSpec ',' "..."  */
#line 2920 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 5826 "asn1p_y.c"
    break;

  case 346: /* VSElementSetSpecs: VSElementSetSpec ',' "..." ',' VSElementSetSpec  */
#line 2926 "asn1p_y.y"
                                                                  {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-4].a_constr), ct);
		ct = (yyval.a_constr);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5839 "asn1p_y.c"
    break;

  case 347: /* VSElementSetSpecs: "..." ',' VSElementSetSpec  */
#line 2935 "asn1p_y.y"
                                             {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		ct->type = ACT_EL_EXT;
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, ct, (yyvsp[0].a_constr));
	}
#line 5850 "asn1p_y.c"
    break;

  case 349: /* VSElementSetSpec: TOK_ALL TOK_EXCEPT VSElements  */
#line 2945 "asn1p_y.y"
                                        {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_AEX, (yyvsp[0].a_constr), 0);
	}
#line 5858 "asn1p_y.c"
    break;

  case 351: /* VSUnions: VSUnions UnionMark VSIntersections  */
#line 2952 "asn1p_y.y"
                                             {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_UNI, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5866 "asn1p_y.c"
    break;

  case 353: /* VSIntersections: VSIntersections IntersectionMark VSIntersectionElements  */
#line 2959 "asn1p_y.y"
                                                                  {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_INT, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5874 "asn1p_y.c"
    break;

  case 355: /* VSIntersectionElements: VSElements TOK_EXCEPT VSElements  */
#line 2966 "asn1p_y.y"
                                           {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_EXC, (yyvsp[-2].a_constr), (yyvsp[0].a_constr));
	}
#line 5882 "asn1p_y.c"
    break;

  case 357: /* VSElements: '(' VSElementSetSpec ')'  */
#line 2973 "asn1p_y.y"
                                   {
		int ret;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CA_SET;
		ret = asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
		checkmem(ret == 0);
	}
#line 5895 "asn1p_y.c"
    break;

  case 359: /* VSSubtypeElements: TOK_CONTAINING Value  */
#line 2985 "asn1p_y.y"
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
#line 5910 "asn1p_y.c"
    break;

  case 360: /* PermittedAlphabet: TOK_FROM Constraint  */
#line 2999 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_FROM, (yyvsp[0].a_constr), 0);
	}
#line 5918 "asn1p_y.c"
    break;

  case 361: /* SizeConstraint: TOK_SIZE Constraint  */
#line 3004 "asn1p_y.y"
                            {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_SIZE, (yyvsp[0].a_constr), 0);
	}
#line 5926 "asn1p_y.c"
    break;

  case 362: /* PatternConstraint: TOK_PATTERN TOK_cstring  */
#line 3009 "asn1p_y.y"
                                {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
	}
#line 5936 "asn1p_y.c"
    break;

  case 363: /* PatternConstraint: TOK_PATTERN Identifier  */
#line 3014 "asn1p_y.y"
                                 {
		asn1p_ref_t *ref;
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		(yyval.a_constr)->type = ACT_CT_PATTERN;
		ref = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component(ref, (yyvsp[0].tv_str), RLT_lowercase);
		(yyval.a_constr)->value = asn1p_value_fromref(ref, 0);
		free((yyvsp[0].tv_str));
	}
#line 5950 "asn1p_y.c"
    break;

  case 364: /* ValueRange: LowerEndValue ConstraintRangeSpec UpperEndValue  */
#line 3026 "asn1p_y.y"
                                                    {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = (yyvsp[-1].a_ctype);
		(yyval.a_constr)->range_start = (yyvsp[-2].a_value);
		(yyval.a_constr)->range_stop = (yyvsp[0].a_value);
    }
#line 5962 "asn1p_y.c"
    break;

  case 366: /* LowerEndValue: TOK_MIN  */
#line 3036 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(-123);
		(yyval.a_value)->type = ATV_MIN;
    }
#line 5971 "asn1p_y.c"
    break;

  case 368: /* UpperEndValue: TOK_MAX  */
#line 3043 "asn1p_y.y"
              {
		(yyval.a_value) = asn1p_value_fromint(321);
		(yyval.a_value)->type = ATV_MAX;
    }
#line 5980 "asn1p_y.c"
    break;

  case 371: /* TypedValue: DefinedUntaggedType ':' TypedValue  */
#line 3053 "asn1p_y.y"
                                             {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 5989 "asn1p_y.c"
    break;

  case 372: /* TypedValue: OpenTypeValueType ':' TypedValue  */
#line 3057 "asn1p_y.y"
                                           {
		(yyval.a_value) = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_value));
	}
#line 5998 "asn1p_y.c"
    break;

  case 373: /* OpenTypeValueType: BasicTypeIdNotNull optManyConstraints  */
#line 3065 "asn1p_y.y"
                                              {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = (yyvsp[-1].a_type);
		(yyval.a_expr)->meta_type = AMT_TYPE;
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6010 "asn1p_y.c"
    break;

  case 375: /* OpenTypeValueType: TOK_NULL  */
#line 3073 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = ASN_BASIC_NULL;
		(yyval.a_expr)->meta_type = AMT_TYPE;
	}
#line 6021 "asn1p_y.c"
    break;

  case 376: /* WrittenType: NamedBuiltinType optManyConstraints  */
#line 3086 "asn1p_y.y"
                                            {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6030 "asn1p_y.c"
    break;

  case 377: /* WrittenType: ConstructedType optManyConstraints  */
#line 3090 "asn1p_y.y"
                                             {
		(yyval.a_expr) = (yyvsp[-1].a_expr);
		if((yyval.a_expr)->constraints)
			asn1p_constraint_free((yyvsp[0].a_constr));
		else
			(yyval.a_expr)->constraints = (yyvsp[0].a_constr);
	}
#line 6042 "asn1p_y.c"
    break;

  case 378: /* WrittenType: Tag optTag UntaggedType  */
#line 3097 "asn1p_y.y"
                                  {
		if(tag_around(&(yyvsp[-1].a_prefix).tag, &(yyvsp[-2].a_tag))) YYABORT;
		(yyval.a_expr) = (yyvsp[0].a_expr);
		(yyval.a_expr)->tag = (yyvsp[-1].a_prefix).tag;
		(yyval.a_expr)->jer_base64 = (yyvsp[-1].a_prefix).base64;
		(yyval.a_expr)->jer_prefix = (yyvsp[-1].a_prefix).jer;
	}
#line 6054 "asn1p_y.c"
    break;

  case 379: /* BitStringValue: TOK_bstring  */
#line 3107 "asn1p_y.y"
                    {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'B');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 6064 "asn1p_y.c"
    break;

  case 380: /* BitStringValue: TOK_hstring  */
#line 3112 "asn1p_y.y"
                      {
		(yyval.a_value) = _convert_bitstring2binary((yyvsp[0].tv_str), 'H');
		checkmem((yyval.a_value));
		free((yyvsp[0].tv_str));
	}
#line 6074 "asn1p_y.c"
    break;

  case 381: /* ContainedSubtype: TOK_INCLUDES Type  */
#line 3120 "asn1p_y.y"
                      {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6084 "asn1p_y.c"
    break;

  case 382: /* ContainedSubtype: DefinedUntaggedType  */
#line 3126 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6094 "asn1p_y.c"
    break;

  case 383: /* ContainedSubtype: BasicTypeIdNotNull optManyConstraints  */
#line 3132 "asn1p_y.y"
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
#line 6109 "asn1p_y.c"
    break;

  case 384: /* ContainedSubtype: WrittenType  */
#line 3142 "asn1p_y.y"
                  {
		(yyval.a_value) = asn1p_value_fromtype((yyvsp[0].a_expr));
		checkmem((yyval.a_value));
		asn1p_expr_free((yyvsp[0].a_expr));
    }
#line 6119 "asn1p_y.c"
    break;

  case 385: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENT SingleTypeConstraint  */
#line 3154 "asn1p_y.y"
                                                    {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CT_WCOMP, (yyvsp[0].a_constr), 0);
	}
#line 6127 "asn1p_y.c"
    break;

  case 386: /* InnerTypeConstraints: TOK_WITH TOK_COMPONENTS MultipleTypeConstraints  */
#line 3157 "asn1p_y.y"
                                                          {
        assert((yyvsp[0].a_constr)->type == ACT_CA_CSV);
        (yyvsp[0].a_constr)->type = ACT_CT_WCOMPS;
        (yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6137 "asn1p_y.c"
    break;

  case 390: /* FullSpecification: '{' TypeConstraints '}'  */
#line 3165 "asn1p_y.y"
                                           { (yyval.a_constr) = (yyvsp[-1].a_constr); }
#line 6143 "asn1p_y.c"
    break;

  case 391: /* PartialSpecification: '{' "..." ',' TypeConstraints '}'  */
#line 3167 "asn1p_y.y"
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
#line 6160 "asn1p_y.c"
    break;

  case 392: /* TypeConstraints: NamedConstraint  */
#line 3180 "asn1p_y.y"
                    {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        (yyval.a_constr)->type = ACT_CA_CSV;
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
    }
#line 6170 "asn1p_y.c"
    break;

  case 393: /* TypeConstraints: TypeConstraints ',' NamedConstraint  */
#line 3185 "asn1p_y.y"
                                          {
        (yyval.a_constr) = (yyvsp[-2].a_constr);
        asn1p_constraint_insert((yyval.a_constr), (yyvsp[0].a_constr));
	}
#line 6179 "asn1p_y.c"
    break;

  case 394: /* NamedConstraint: IdentifierAsValue optConstraint optPresenceConstraint  */
#line 3191 "asn1p_y.y"
                                                              {
        (yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
        checkmem((yyval.a_constr));
        (yyval.a_constr)->type = ACT_EL_VALUE;
        (yyval.a_constr)->value = (yyvsp[-2].a_value);
        if((yyvsp[-1].a_constr)) asn1p_constraint_insert((yyval.a_constr), (yyvsp[-1].a_constr));
        (yyval.a_constr)->presence = (yyvsp[0].a_pres);
    }
#line 6192 "asn1p_y.c"
    break;

  case 395: /* optPresenceConstraint: %empty  */
#line 3205 "asn1p_y.y"
        { (yyval.a_pres) = ACPRES_DEFAULT; }
#line 6198 "asn1p_y.c"
    break;

  case 396: /* optPresenceConstraint: PresenceConstraint  */
#line 3206 "asn1p_y.y"
                             { (yyval.a_pres) = (yyvsp[0].a_pres); }
#line 6204 "asn1p_y.c"
    break;

  case 397: /* PresenceConstraint: TOK_PRESENT  */
#line 3210 "asn1p_y.y"
                    {
		(yyval.a_pres) = ACPRES_PRESENT;
	}
#line 6212 "asn1p_y.c"
    break;

  case 398: /* PresenceConstraint: TOK_ABSENT  */
#line 3213 "asn1p_y.y"
                     {
		(yyval.a_pres) = ACPRES_ABSENT;
	}
#line 6220 "asn1p_y.c"
    break;

  case 399: /* PresenceConstraint: TOK_OPTIONAL  */
#line 3216 "asn1p_y.y"
                       {
		(yyval.a_pres) = ACPRES_OPTIONAL;
	}
#line 6228 "asn1p_y.c"
    break;

  case 403: /* $@6: %empty  */
#line 3231 "asn1p_y.y"
                { asn1p_lexer_hack_push_opaque_state(); }
#line 6234 "asn1p_y.c"
    break;

  case 404: /* UserDefinedConstraint: TOK_CONSTRAINED TOK_BY '{' $@6 Opaque  */
#line 3231 "asn1p_y.y"
                                                                           {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTDBY;
		(yyval.a_constr)->value = asn1p_value_frombuf((yyvsp[0].tv_opaque).buf, (yyvsp[0].tv_opaque).len, 0);
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->value->type = ATV_UNPARSED;
	}
#line 6247 "asn1p_y.c"
    break;

  case 405: /* ContentsConstraint: TOK_CONTAINING Type  */
#line 3242 "asn1p_y.y"
                            {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[0].a_expr));
		asn1p_expr_free((yyvsp[0].a_expr));
		checkmem((yyval.a_constr)->value);
	}
#line 6260 "asn1p_y.c"
    break;

  case 406: /* ContentsConstraint: TOK_ENCODED TOK_BY Value  */
#line 3250 "asn1p_y.y"
                                   {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6271 "asn1p_y.c"
    break;

  case 407: /* ContentsConstraint: TOK_CONTAINING Type TOK_ENCODED TOK_BY Value  */
#line 3256 "asn1p_y.y"
                                                       {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_CT_CTNG;
		(yyval.a_constr)->value = asn1p_value_fromtype((yyvsp[-3].a_expr));
		asn1p_expr_free((yyvsp[-3].a_expr));
		checkmem((yyval.a_constr)->value);
		(yyval.a_constr)->encoding = (yyvsp[0].a_value);
	}
#line 6285 "asn1p_y.c"
    break;

  case 408: /* ConstraintRangeSpec: ".."  */
#line 3268 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RANGE; }
#line 6291 "asn1p_y.c"
    break;

  case 409: /* ConstraintRangeSpec: ".." '<'  */
#line 3269 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_RLRANGE; }
#line 6297 "asn1p_y.c"
    break;

  case 410: /* ConstraintRangeSpec: '<' ".."  */
#line 3270 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_LLRANGE; }
#line 6303 "asn1p_y.c"
    break;

  case 411: /* ConstraintRangeSpec: '<' ".." '<'  */
#line 3271 "asn1p_y.y"
                                { (yyval.a_ctype) = ACT_EL_ULRANGE; }
#line 6309 "asn1p_y.c"
    break;

  case 412: /* TableConstraint: SimpleTableConstraint  */
#line 3274 "asn1p_y.y"
                              {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6317 "asn1p_y.c"
    break;

  case 413: /* TableConstraint: ComponentRelationConstraint  */
#line 3277 "asn1p_y.y"
                                      {
		(yyval.a_constr) = (yyvsp[0].a_constr);
	}
#line 6325 "asn1p_y.c"
    break;

  case 414: /* SimpleTableConstraint: '{' TypeRefName '}'  */
#line 3286 "asn1p_y.y"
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
#line 6343 "asn1p_y.c"
    break;

  case 415: /* SimpleTableConstraint: '{' TypeRefName '.' TypeRefName '}'  */
#line 3300 "asn1p_y.y"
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
#line 6364 "asn1p_y.c"
    break;

  case 416: /* ComponentRelationConstraint: SimpleTableConstraint '{' AtNotationList '}'  */
#line 3319 "asn1p_y.y"
                                                     {
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CRC, (yyvsp[-3].a_constr), (yyvsp[-1].a_constr));
	}
#line 6372 "asn1p_y.c"
    break;

  case 417: /* ComponentRelationConstraint: UserDefinedConstraint '{' AtNotationList '}'  */
#line 3327 "asn1p_y.y"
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
#line 6399 "asn1p_y.c"
    break;

  case 418: /* AtNotationList: AtNotationElement  */
#line 3352 "asn1p_y.y"
                          {
		(yyval.a_constr) = asn1p_constraint_new(yylineno, currentModule);
		checkmem((yyval.a_constr));
		(yyval.a_constr)->type = ACT_EL_VALUE;
		(yyval.a_constr)->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
	}
#line 6410 "asn1p_y.c"
    break;

  case 419: /* AtNotationList: AtNotationList ',' AtNotationElement  */
#line 3358 "asn1p_y.y"
                                               {
		asn1p_constraint_t *ct;
		ct = asn1p_constraint_new(yylineno, currentModule);
		checkmem(ct);
		ct->type = ACT_EL_VALUE;
		ct->value = asn1p_value_fromref((yyvsp[0].a_ref), 0);
		CONSTRAINT_INSERT((yyval.a_constr), ACT_CA_CSV, (yyvsp[-2].a_constr), ct);
	}
#line 6423 "asn1p_y.c"
    break;

  case 420: /* AtNotationElement: '@' ComponentIdList  */
#line 3372 "asn1p_y.y"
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
#line 6439 "asn1p_y.c"
    break;

  case 421: /* AtNotationElement: '@' '.' ComponentIdList  */
#line 3383 "asn1p_y.y"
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
#line 6456 "asn1p_y.c"
    break;

  case 422: /* ComponentIdList: Identifier  */
#line 3399 "asn1p_y.y"
                   {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6464 "asn1p_y.c"
    break;

  case 423: /* ComponentIdList: ComponentIdList '.' Identifier  */
#line 3402 "asn1p_y.y"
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
#line 6480 "asn1p_y.c"
    break;

  case 424: /* optMarker: %empty  */
#line 3422 "asn1p_y.y"
        {
		(yyval.a_marker).flags = EM_NOMARK;
		(yyval.a_marker).default_value = 0;
	}
#line 6489 "asn1p_y.c"
    break;

  case 425: /* optMarker: Marker  */
#line 3426 "asn1p_y.y"
                 { (yyval.a_marker) = (yyvsp[0].a_marker); }
#line 6495 "asn1p_y.c"
    break;

  case 426: /* Marker: TOK_OPTIONAL  */
#line 3430 "asn1p_y.y"
                     {
		(yyval.a_marker).flags = EM_OPTIONAL | EM_INDIRECT;
		(yyval.a_marker).default_value = 0;
	}
#line 6504 "asn1p_y.c"
    break;

  case 427: /* Marker: TOK_DEFAULT Value  */
#line 3434 "asn1p_y.y"
                            {
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = (yyvsp[0].a_value);
	}
#line 6513 "asn1p_y.c"
    break;

  case 428: /* Marker: TOK_DEFAULT DefinedUntaggedType ':' TypedValue  */
#line 3442 "asn1p_y.y"
                                                         {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6524 "asn1p_y.c"
    break;

  case 429: /* Marker: TOK_DEFAULT OpenTypeValueType ':' TypedValue  */
#line 3448 "asn1p_y.y"
                                                       {
		memset(&(yyval.a_marker), 0, sizeof((yyval.a_marker)));
		(yyval.a_marker).flags = EM_DEFAULT;
		(yyval.a_marker).default_value = open_type_value((yyvsp[-2].a_expr), (yyvsp[0].a_value));
		checkmem((yyval.a_marker).default_value);
	}
#line 6535 "asn1p_y.c"
    break;

  case 430: /* IdentifierList: IdentifierElement  */
#line 3457 "asn1p_y.y"
                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6545 "asn1p_y.c"
    break;

  case 431: /* IdentifierList: IdentifierList ',' IdentifierElement  */
#line 3462 "asn1p_y.y"
                                           {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
    }
#line 6554 "asn1p_y.c"
    break;

  case 432: /* IdentifierElement: Identifier  */
#line 3468 "asn1p_y.y"
               {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
    }
#line 6566 "asn1p_y.c"
    break;

  case 433: /* NamedNumberList: NamedNumber  */
#line 3477 "asn1p_y.y"
                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6576 "asn1p_y.c"
    break;

  case 434: /* NamedNumberList: NamedNumberList ',' NamedNumber  */
#line 3482 "asn1p_y.y"
                                          {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6585 "asn1p_y.c"
    break;

  case 435: /* NamedNumber: Identifier '(' SignedNumber ')'  */
#line 3489 "asn1p_y.y"
                                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6598 "asn1p_y.c"
    break;

  case 436: /* NamedNumber: Identifier '(' DefinedValue ')'  */
#line 3497 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6611 "asn1p_y.c"
    break;

  case 437: /* NamedBitList: NamedBit  */
#line 3507 "asn1p_y.y"
                 {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6621 "asn1p_y.c"
    break;

  case 438: /* NamedBitList: NamedBitList ',' NamedBit  */
#line 3512 "asn1p_y.y"
                                    {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6630 "asn1p_y.c"
    break;

  case 439: /* NamedBit: Identifier '(' "number" ')'  */
#line 3519 "asn1p_y.y"
                                      {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = asn1p_value_fromint((yyvsp[-1].a_int));
	}
#line 6643 "asn1p_y.c"
    break;

  case 440: /* NamedBit: Identifier '(' DefinedValue ')'  */
#line 3527 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6656 "asn1p_y.c"
    break;

  case 441: /* Enumerations: UniverationList  */
#line 3537 "asn1p_y.y"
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
#line 6674 "asn1p_y.c"
    break;

  case 442: /* UniverationList: UniverationElement  */
#line 3552 "asn1p_y.y"
                           {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6684 "asn1p_y.c"
    break;

  case 443: /* UniverationList: UniverationList ',' UniverationElement  */
#line 3557 "asn1p_y.y"
                                                 {
		(yyval.a_expr) = (yyvsp[-2].a_expr);
		asn1p_expr_add((yyval.a_expr), (yyvsp[0].a_expr));
	}
#line 6693 "asn1p_y.c"
    break;

  case 444: /* UniverationElement: Identifier  */
#line 3564 "asn1p_y.y"
                   {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[0].tv_str);
	}
#line 6705 "asn1p_y.c"
    break;

  case 445: /* UniverationElement: Identifier '(' SignedNumber ')'  */
#line 3571 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6718 "asn1p_y.c"
    break;

  case 446: /* UniverationElement: Identifier '(' DefinedValue ')'  */
#line 3579 "asn1p_y.y"
                                          {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->Identifier = (yyvsp[-3].tv_str);
		(yyval.a_expr)->value = (yyvsp[-1].a_value);
	}
#line 6731 "asn1p_y.c"
    break;

  case 447: /* UniverationElement: SignedNumber  */
#line 3587 "asn1p_y.y"
                       {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->expr_type = A1TC_UNIVERVAL;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		(yyval.a_expr)->value = (yyvsp[0].a_value);
	}
#line 6743 "asn1p_y.c"
    break;

  case 448: /* UniverationElement: "..."  */
#line 3594 "asn1p_y.y"
                        {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
	}
#line 6756 "asn1p_y.c"
    break;

  case 449: /* UniverationElement: "..." '!' ExceptionIdentification  */
#line 3603 "asn1p_y.y"
                                                    {
		(yyval.a_expr) = NEW_EXPR();
		checkmem((yyval.a_expr));
		(yyval.a_expr)->Identifier = strdup("...");
		checkmem((yyval.a_expr)->Identifier);
		(yyval.a_expr)->expr_type = A1TC_EXTENSIBLE;
		(yyval.a_expr)->meta_type = AMT_VALUE;
		asn1p_value_free((yyvsp[0].a_value));
	}
#line 6770 "asn1p_y.c"
    break;

  case 450: /* SignedNumber: "number"  */
#line 3615 "asn1p_y.y"
                   {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6779 "asn1p_y.c"
    break;

  case 451: /* SignedNumber: "negative number"  */
#line 3619 "asn1p_y.y"
                              {
		(yyval.a_value) = asn1p_value_fromint((yyvsp[0].a_int));
		checkmem((yyval.a_value));
	}
#line 6788 "asn1p_y.c"
    break;

  case 452: /* RealValue: TOK_realnumber  */
#line 3626 "asn1p_y.y"
                       {
		(yyval.a_value) = asn1p_value_fromdouble((yyvsp[0].a_dbl));
		checkmem((yyval.a_value));
	}
#line 6797 "asn1p_y.c"
    break;

  case 453: /* optTag: %empty  */
#line 3657 "asn1p_y.y"
    { memset(&(yyval.a_prefix), 0, sizeof((yyval.a_prefix))); }
#line 6803 "asn1p_y.c"
    break;

  case 454: /* optTag: Tag optTag  */
#line 3658 "asn1p_y.y"
                 {
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        if(tag_around(&(yyval.a_prefix).tag, &(yyvsp[-1].a_tag))) YYABORT;
    }
#line 6812 "asn1p_y.c"
    break;

  case 455: /* optTag: TOK_jer_base64 optTag  */
#line 3662 "asn1p_y.y"
                            {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        (yyval.a_prefix).base64 = (yyvsp[-1].a_int);
    }
#line 6822 "asn1p_y.c"
    break;

  case 456: /* optTag: TOK_jer_instruction optTag  */
#line 3667 "asn1p_y.y"
                                 {
        currentModule->has_jer_prefix = 1;
        (yyval.a_prefix) = (yyvsp[0].a_prefix);
        asn1p_jer_set(&(yyval.a_prefix).jer, (yyvsp[-1].jer_instruction));
    }
#line 6832 "asn1p_y.c"
    break;

  case 457: /* Tag: TagTypeValue TagPlicit  */
#line 3675 "asn1p_y.y"
                               {
		(yyval.a_tag) = (yyvsp[-1].a_tag);
		(yyval.a_tag).tag_mode = (yyvsp[0].a_tag).tag_mode;
	}
#line 6841 "asn1p_y.c"
    break;

  case 458: /* TagTypeValue: '[' TagClass "number" ']'  */
#line 3682 "asn1p_y.y"
                                    {
		memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag)));
		(yyval.a_tag).tag_class = (yyvsp[-2].a_tag).tag_class;
		(yyval.a_tag).tag_value = (yyvsp[-1].a_int);
	}
#line 6851 "asn1p_y.c"
    break;

  case 459: /* TagTypeValue: '[' TagClass DefinedValue ']'  */
#line 3688 "asn1p_y.y"
                                        {
		memset(&(yyval.a_tag), 0, sizeof((yyval.a_tag)));
		(yyval.a_tag).tag_class = (yyvsp[-2].a_tag).tag_class;
		(yyval.a_tag).number_ref = (yyvsp[-1].a_value);
	}
#line 6861 "asn1p_y.c"
    break;

  case 460: /* TagClass: %empty  */
#line 3695 "asn1p_y.y"
        { (yyval.a_tag).tag_class = TC_CONTEXT_SPECIFIC; }
#line 6867 "asn1p_y.c"
    break;

  case 461: /* TagClass: TOK_UNIVERSAL  */
#line 3696 "asn1p_y.y"
                        { (yyval.a_tag).tag_class = TC_UNIVERSAL; }
#line 6873 "asn1p_y.c"
    break;

  case 462: /* TagClass: TOK_APPLICATION  */
#line 3697 "asn1p_y.y"
                          { (yyval.a_tag).tag_class = TC_APPLICATION; }
#line 6879 "asn1p_y.c"
    break;

  case 463: /* TagClass: TOK_PRIVATE  */
#line 3698 "asn1p_y.y"
                      { (yyval.a_tag).tag_class = TC_PRIVATE; }
#line 6885 "asn1p_y.c"
    break;

  case 464: /* TagPlicit: %empty  */
#line 3702 "asn1p_y.y"
        { (yyval.a_tag).tag_mode = TM_DEFAULT; }
#line 6891 "asn1p_y.c"
    break;

  case 465: /* TagPlicit: TOK_IMPLICIT  */
#line 3703 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_IMPLICIT; }
#line 6897 "asn1p_y.c"
    break;

  case 466: /* TagPlicit: TOK_EXPLICIT  */
#line 3704 "asn1p_y.y"
                       { (yyval.a_tag).tag_mode = TM_EXPLICIT; }
#line 6903 "asn1p_y.c"
    break;

  case 467: /* TypeRefName: TOK_typereference  */
#line 3708 "asn1p_y.y"
                          {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6912 "asn1p_y.c"
    break;

  case 468: /* TypeRefName: TOK_capitalreference  */
#line 3712 "asn1p_y.y"
                               {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6921 "asn1p_y.c"
    break;

  case 469: /* optIdentifier: %empty  */
#line 3720 "asn1p_y.y"
        { (yyval.tv_str) = 0; }
#line 6927 "asn1p_y.c"
    break;

  case 470: /* optIdentifier: Identifier  */
#line 3721 "asn1p_y.y"
                     {
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6935 "asn1p_y.c"
    break;

  case 471: /* Identifier: "identifier"  */
#line 3727 "asn1p_y.y"
                       {
		checkmem((yyvsp[0].tv_str));
		(yyval.tv_str) = (yyvsp[0].tv_str);
	}
#line 6944 "asn1p_y.c"
    break;

  case 472: /* IdentifierAsReference: Identifier  */
#line 3734 "asn1p_y.y"
               {
		(yyval.a_ref) = asn1p_ref_new(yylineno, currentModule);
		asn1p_ref_add_component((yyval.a_ref), (yyvsp[0].tv_str), RLT_lowercase);
		free((yyvsp[0].tv_str));
    }
#line 6954 "asn1p_y.c"
    break;

  case 473: /* IdentifierAsValue: IdentifierAsReference  */
#line 3741 "asn1p_y.y"
                          {
		(yyval.a_value) = asn1p_value_fromref((yyvsp[0].a_ref), 0);
    }
#line 6962 "asn1p_y.c"
    break;


#line 6966 "asn1p_y.c"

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

#line 3745 "asn1p_y.y"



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

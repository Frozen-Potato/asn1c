/* A Bison parser, made by GNU Bison 3.8.2.  */

/* Bison interface for Yacc-like parsers in C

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

/* DO NOT RELY ON FEATURES THAT ARE NOT DOCUMENTED in the manual,
   especially those whose name start with YY_ or yy_.  They are
   private implementation details that can be changed or removed.  */

#ifndef YY_ASN1P_ASN1P_Y_H_INCLUDED
# define YY_ASN1P_ASN1P_Y_H_INCLUDED
/* Debug traces.  */
#ifndef YYDEBUG
# define YYDEBUG 0
#endif
#if YYDEBUG
extern int asn1p_debug;
#endif

/* Token kinds.  */
#ifndef YYTOKENTYPE
# define YYTOKENTYPE
  enum yytokentype
  {
    YYEMPTY = -2,
    YYEOF = 0,                     /* "end of file"  */
    YYerror = 256,                 /* error  */
    YYUNDEF = 257,                 /* "invalid token"  */
    TOK_PPEQ = 258,                /* TOK_PPEQ  */
    TOK_VBracketLeft = 259,        /* TOK_VBracketLeft  */
    TOK_VBracketRight = 260,       /* TOK_VBracketRight  */
    TOK_whitespace = 261,          /* TOK_whitespace  */
    TOK_opaque = 262,              /* TOK_opaque  */
    TOK_bstring = 263,             /* TOK_bstring  */
    TOK_cstring = 264,             /* TOK_cstring  */
    TOK_hstring = 265,             /* TOK_hstring  */
    TOK_identifier = 266,          /* "identifier"  */
    TOK_typefromobject = 267,      /* TOK_typefromobject  */
    TOK_valuefromobject = 268,     /* TOK_valuefromobject  */
    TOK_number = 269,              /* "number"  */
    TOK_number_negative = 270,     /* "negative number"  */
    TOK_realnumber = 271,          /* TOK_realnumber  */
    TOK_tuple = 272,               /* TOK_tuple  */
    TOK_quadruple = 273,           /* TOK_quadruple  */
    TOK_typereference = 274,       /* TOK_typereference  */
    TOK_capitalreference = 275,    /* TOK_capitalreference  */
    TOK_typefieldreference = 276,  /* TOK_typefieldreference  */
    TOK_valuefieldreference = 277, /* TOK_valuefieldreference  */
    TOK_Literal = 278,             /* TOK_Literal  */
    TOK_ExtValue_BIT_STRING = 279, /* TOK_ExtValue_BIT_STRING  */
    TOK_ABSENT = 280,              /* TOK_ABSENT  */
    TOK_ABSTRACT_SYNTAX = 281,     /* TOK_ABSTRACT_SYNTAX  */
    TOK_ALL = 282,                 /* TOK_ALL  */
    TOK_ANY = 283,                 /* TOK_ANY  */
    TOK_APPLICATION = 284,         /* TOK_APPLICATION  */
    TOK_AUTOMATIC = 285,           /* TOK_AUTOMATIC  */
    TOK_BEGIN = 286,               /* TOK_BEGIN  */
    TOK_BIT = 287,                 /* TOK_BIT  */
    TOK_BMPString = 288,           /* TOK_BMPString  */
    TOK_BOOLEAN = 289,             /* TOK_BOOLEAN  */
    TOK_BY = 290,                  /* TOK_BY  */
    TOK_CHARACTER = 291,           /* TOK_CHARACTER  */
    TOK_CHOICE = 292,              /* TOK_CHOICE  */
    TOK_CLASS = 293,               /* TOK_CLASS  */
    TOK_COMPONENT = 294,           /* TOK_COMPONENT  */
    TOK_COMPONENTS = 295,          /* TOK_COMPONENTS  */
    TOK_CONSTRAINED = 296,         /* TOK_CONSTRAINED  */
    TOK_CONTAINING = 297,          /* TOK_CONTAINING  */
    TOK_DEFAULT = 298,             /* TOK_DEFAULT  */
    TOK_DEFINITIONS = 299,         /* TOK_DEFINITIONS  */
    TOK_DATE = 300,                /* TOK_DATE  */
    TOK_DATE_TIME = 301,           /* TOK_DATE_TIME  */
    TOK_DURATION = 302,            /* TOK_DURATION  */
    TOK_DEFINED = 303,             /* TOK_DEFINED  */
    TOK_EMBEDDED = 304,            /* TOK_EMBEDDED  */
    TOK_ENCODED = 305,             /* TOK_ENCODED  */
    TOK_ENCODING_CONTROL = 306,    /* TOK_ENCODING_CONTROL  */
    TOK_END = 307,                 /* TOK_END  */
    TOK_ENUMERATED = 308,          /* TOK_ENUMERATED  */
    TOK_EXPLICIT = 309,            /* TOK_EXPLICIT  */
    TOK_EXPORTS = 310,             /* TOK_EXPORTS  */
    TOK_EXTENSIBILITY = 311,       /* TOK_EXTENSIBILITY  */
    TOK_EXTERNAL = 312,            /* TOK_EXTERNAL  */
    TOK_FALSE = 313,               /* TOK_FALSE  */
    TOK_FROM = 314,                /* TOK_FROM  */
    TOK_GeneralizedTime = 315,     /* TOK_GeneralizedTime  */
    TOK_GeneralString = 316,       /* TOK_GeneralString  */
    TOK_GraphicString = 317,       /* TOK_GraphicString  */
    TOK_IA5String = 318,           /* TOK_IA5String  */
    TOK_IDENTIFIER = 319,          /* TOK_IDENTIFIER  */
    TOK_IMPLICIT = 320,            /* TOK_IMPLICIT  */
    TOK_IMPLIED = 321,             /* TOK_IMPLIED  */
    TOK_IMPORTS = 322,             /* TOK_IMPORTS  */
    TOK_INCLUDES = 323,            /* TOK_INCLUDES  */
    TOK_INSTANCE = 324,            /* TOK_INSTANCE  */
    TOK_INSTRUCTIONS = 325,        /* TOK_INSTRUCTIONS  */
    TOK_INTEGER = 326,             /* TOK_INTEGER  */
    TOK_ISO646String = 327,        /* TOK_ISO646String  */
    TOK_MAX = 328,                 /* TOK_MAX  */
    TOK_MIN = 329,                 /* TOK_MIN  */
    TOK_MINUS_INFINITY = 330,      /* TOK_MINUS_INFINITY  */
    TOK_NULL = 331,                /* TOK_NULL  */
    TOK_NumericString = 332,       /* TOK_NumericString  */
    TOK_OBJECT = 333,              /* TOK_OBJECT  */
    TOK_ObjectDescriptor = 334,    /* TOK_ObjectDescriptor  */
    TOK_OCTET = 335,               /* TOK_OCTET  */
    TOK_OF = 336,                  /* TOK_OF  */
    TOK_OPTIONAL = 337,            /* TOK_OPTIONAL  */
    TOK_PATTERN = 338,             /* TOK_PATTERN  */
    TOK_PDV = 339,                 /* TOK_PDV  */
    TOK_PLUS_INFINITY = 340,       /* TOK_PLUS_INFINITY  */
    TOK_PRESENT = 341,             /* TOK_PRESENT  */
    TOK_PrintableString = 342,     /* TOK_PrintableString  */
    TOK_PRIVATE = 343,             /* TOK_PRIVATE  */
    TOK_REAL = 344,                /* TOK_REAL  */
    TOK_RELATIVE_OID = 345,        /* TOK_RELATIVE_OID  */
    TOK_SEQUENCE = 346,            /* TOK_SEQUENCE  */
    TOK_SET = 347,                 /* TOK_SET  */
    TOK_SETTINGS = 348,            /* TOK_SETTINGS  */
    TOK_SIZE = 349,                /* TOK_SIZE  */
    TOK_STRING = 350,              /* TOK_STRING  */
    TOK_SYNTAX = 351,              /* TOK_SYNTAX  */
    TOK_T61String = 352,           /* TOK_T61String  */
    TOK_TAGS = 353,                /* TOK_TAGS  */
    TOK_TeletexString = 354,       /* TOK_TeletexString  */
    TOK_TIME = 355,                /* TOK_TIME  */
    TOK_TIME_OF_DAY = 356,         /* TOK_TIME_OF_DAY  */
    TOK_TRUE = 357,                /* TOK_TRUE  */
    TOK_TYPE_IDENTIFIER = 358,     /* TOK_TYPE_IDENTIFIER  */
    TOK_UNIQUE = 359,              /* TOK_UNIQUE  */
    TOK_UNIVERSAL = 360,           /* TOK_UNIVERSAL  */
    TOK_UniversalString = 361,     /* TOK_UniversalString  */
    TOK_UTCTime = 362,             /* TOK_UTCTime  */
    TOK_UTF8String = 363,          /* TOK_UTF8String  */
    TOK_VideotexString = 364,      /* TOK_VideotexString  */
    TOK_VisibleString = 365,       /* TOK_VisibleString  */
    TOK_WITH = 366,                /* TOK_WITH  */
    UTF8_BOM = 367,                /* "UTF-8 byte order mark"  */
    TOK_EXCEPT = 368,              /* TOK_EXCEPT  */
    TOK_INTERSECTION = 369,        /* TOK_INTERSECTION  */
    TOK_UNION = 370,               /* TOK_UNION  */
    TOK_TwoDots = 371,             /* ".."  */
    TOK_ThreeDots = 372,           /* "..."  */
    TOK_modulevaluereference = 373, /* TOK_modulevaluereference  */
    TOK_jer_base64 = 374,          /* TOK_jer_base64  */
    TOK_jer_instruction = 375,     /* TOK_jer_instruction  */
    TOK_jer_control = 376          /* TOK_jer_control  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 165 "asn1p_y.y"

	asn1p_t			*a_grammar;
	asn1p_module_flags_e	 a_module_flags;
	asn1p_module_t		*a_module;
	asn1p_expr_type_e	 a_type;	/* ASN.1 Type */
	asn1p_expr_t		*a_expr;	/* Constructed collection */
	asn1p_constraint_t	*a_constr;	/* Constraint */
	enum asn1p_constraint_type_e	a_ctype;/* Constraint type */
	asn1p_xports_t		*a_xports;	/* IMports/EXports */
	struct AssignedIdentifier a_aid;	/* Assigned Identifier */
	asn1p_oid_t		*a_oid;		/* Object Identifier */
	asn1p_oid_arc_t		 a_oid_arc;	/* Single OID's arc */
	struct asn1p_type_tag_s	 a_tag;		/* A tag */
    struct {
        struct asn1p_type_tag_s tag;
        enum asn1p_jer_base64 base64;
        struct asn1p_jer_prefix jer;
    } a_prefix;
    struct asn1p_jer_target *jer_targets;
    struct asn1p_jer_instruction *jer_instruction;
	asn1p_ref_t		*a_ref;		/* Reference to custom type */
	asn1p_wsyntx_t		*a_wsynt;	/* WITH SYNTAX contents */
	asn1p_wsyntx_chunk_t	*a_wchunk;	/* WITH SYNTAX chunk */
	struct asn1p_ref_component_s a_refcomp;	/* Component of a reference */
	asn1p_value_t		*a_value;	/* Number, DefinedValue, etc */
	struct asn1p_param_s	 a_parg;	/* A parameter argument */
	asn1p_paramlist_t	*a_plist;	/* A pargs list */
	struct asn1p_expr_marker_s a_marker;	/* OPTIONAL/DEFAULT */
	enum asn1p_constr_pres_e a_pres;	/* PRESENT/ABSENT/OPTIONAL */
	asn1c_integer_t		 a_int;
	double			 a_dbl;
	char	*tv_str;
	struct {
		char *buf;
		int len;
		size_t capacity;
		int folded;	/* a "cstring": it had an end of line */
	}	tv_opaque;
	struct {
		char *name;
		struct asn1p_type_tag_s tag;
	} tv_nametag;

#line 229 "asn1p_y.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE asn1p_lval;


int asn1p_parse (void **param);


#endif /* !YY_ASN1P_ASN1P_Y_H_INCLUDED  */

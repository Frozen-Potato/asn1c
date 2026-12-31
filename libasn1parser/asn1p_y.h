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
    TOK_parobject = 269,           /* TOK_parobject  */
    TOK_number = 270,              /* "number"  */
    TOK_number_negative = 271,     /* "negative number"  */
    TOK_realnumber = 272,          /* TOK_realnumber  */
    TOK_tuple = 273,               /* TOK_tuple  */
    TOK_quadruple = 274,           /* TOK_quadruple  */
    TOK_typereference = 275,       /* TOK_typereference  */
    TOK_capitalreference = 276,    /* TOK_capitalreference  */
    TOK_typefieldreference = 277,  /* TOK_typefieldreference  */
    TOK_valuefieldreference = 278, /* TOK_valuefieldreference  */
    TOK_Literal = 279,             /* TOK_Literal  */
    TOK_ExtValue_BIT_STRING = 280, /* TOK_ExtValue_BIT_STRING  */
    TOK_ABSENT = 281,              /* TOK_ABSENT  */
    TOK_ABSTRACT_SYNTAX = 282,     /* TOK_ABSTRACT_SYNTAX  */
    TOK_ALL = 283,                 /* TOK_ALL  */
    TOK_ANY = 284,                 /* TOK_ANY  */
    TOK_APPLICATION = 285,         /* TOK_APPLICATION  */
    TOK_AUTOMATIC = 286,           /* TOK_AUTOMATIC  */
    TOK_BEGIN = 287,               /* TOK_BEGIN  */
    TOK_BIT = 288,                 /* TOK_BIT  */
    TOK_BMPString = 289,           /* TOK_BMPString  */
    TOK_BOOLEAN = 290,             /* TOK_BOOLEAN  */
    TOK_BY = 291,                  /* TOK_BY  */
    TOK_CHARACTER = 292,           /* TOK_CHARACTER  */
    TOK_CHOICE = 293,              /* TOK_CHOICE  */
    TOK_CLASS = 294,               /* TOK_CLASS  */
    TOK_COMPONENT = 295,           /* TOK_COMPONENT  */
    TOK_COMPONENTS = 296,          /* TOK_COMPONENTS  */
    TOK_CONSTRAINED = 297,         /* TOK_CONSTRAINED  */
    TOK_CONTAINING = 298,          /* TOK_CONTAINING  */
    TOK_DEFAULT = 299,             /* TOK_DEFAULT  */
    TOK_DEFINITIONS = 300,         /* TOK_DEFINITIONS  */
    TOK_DATE = 301,                /* TOK_DATE  */
    TOK_DATE_TIME = 302,           /* TOK_DATE_TIME  */
    TOK_DURATION = 303,            /* TOK_DURATION  */
    TOK_DEFINED = 304,             /* TOK_DEFINED  */
    TOK_EMBEDDED = 305,            /* TOK_EMBEDDED  */
    TOK_ENCODED = 306,             /* TOK_ENCODED  */
    TOK_ENCODING_CONTROL = 307,    /* TOK_ENCODING_CONTROL  */
    TOK_END = 308,                 /* TOK_END  */
    TOK_ENUMERATED = 309,          /* TOK_ENUMERATED  */
    TOK_EXPLICIT = 310,            /* TOK_EXPLICIT  */
    TOK_EXPORTS = 311,             /* TOK_EXPORTS  */
    TOK_EXTENSIBILITY = 312,       /* TOK_EXTENSIBILITY  */
    TOK_EXTERNAL = 313,            /* TOK_EXTERNAL  */
    TOK_FALSE = 314,               /* TOK_FALSE  */
    TOK_FROM = 315,                /* TOK_FROM  */
    TOK_GeneralizedTime = 316,     /* TOK_GeneralizedTime  */
    TOK_GeneralString = 317,       /* TOK_GeneralString  */
    TOK_GraphicString = 318,       /* TOK_GraphicString  */
    TOK_IA5String = 319,           /* TOK_IA5String  */
    TOK_IDENTIFIER = 320,          /* TOK_IDENTIFIER  */
    TOK_IMPLICIT = 321,            /* TOK_IMPLICIT  */
    TOK_IMPLIED = 322,             /* TOK_IMPLIED  */
    TOK_IMPORTS = 323,             /* TOK_IMPORTS  */
    TOK_INCLUDES = 324,            /* TOK_INCLUDES  */
    TOK_INSTANCE = 325,            /* TOK_INSTANCE  */
    TOK_INSTRUCTIONS = 326,        /* TOK_INSTRUCTIONS  */
    TOK_INTEGER = 327,             /* TOK_INTEGER  */
    TOK_ISO646String = 328,        /* TOK_ISO646String  */
    TOK_MAX = 329,                 /* TOK_MAX  */
    TOK_MIN = 330,                 /* TOK_MIN  */
    TOK_MINUS_INFINITY = 331,      /* TOK_MINUS_INFINITY  */
    TOK_NULL = 332,                /* TOK_NULL  */
    TOK_NumericString = 333,       /* TOK_NumericString  */
    TOK_OBJECT = 334,              /* TOK_OBJECT  */
    TOK_ObjectDescriptor = 335,    /* TOK_ObjectDescriptor  */
    TOK_OCTET = 336,               /* TOK_OCTET  */
    TOK_OF = 337,                  /* TOK_OF  */
    TOK_OPTIONAL = 338,            /* TOK_OPTIONAL  */
    TOK_PATTERN = 339,             /* TOK_PATTERN  */
    TOK_PDV = 340,                 /* TOK_PDV  */
    TOK_PLUS_INFINITY = 341,       /* TOK_PLUS_INFINITY  */
    TOK_PRESENT = 342,             /* TOK_PRESENT  */
    TOK_PrintableString = 343,     /* TOK_PrintableString  */
    TOK_PRIVATE = 344,             /* TOK_PRIVATE  */
    TOK_REAL = 345,                /* TOK_REAL  */
    TOK_RELATIVE_OID = 346,        /* TOK_RELATIVE_OID  */
    TOK_SEQUENCE = 347,            /* TOK_SEQUENCE  */
    TOK_SET = 348,                 /* TOK_SET  */
    TOK_SETTINGS = 349,            /* TOK_SETTINGS  */
    TOK_SIZE = 350,                /* TOK_SIZE  */
    TOK_STRING = 351,              /* TOK_STRING  */
    TOK_SYNTAX = 352,              /* TOK_SYNTAX  */
    TOK_T61String = 353,           /* TOK_T61String  */
    TOK_TAGS = 354,                /* TOK_TAGS  */
    TOK_TeletexString = 355,       /* TOK_TeletexString  */
    TOK_TIME = 356,                /* TOK_TIME  */
    TOK_TIME_OF_DAY = 357,         /* TOK_TIME_OF_DAY  */
    TOK_TRUE = 358,                /* TOK_TRUE  */
    TOK_TYPE_IDENTIFIER = 359,     /* TOK_TYPE_IDENTIFIER  */
    TOK_UNIQUE = 360,              /* TOK_UNIQUE  */
    TOK_UNIVERSAL = 361,           /* TOK_UNIVERSAL  */
    TOK_UniversalString = 362,     /* TOK_UniversalString  */
    TOK_UTCTime = 363,             /* TOK_UTCTime  */
    TOK_UTF8String = 364,          /* TOK_UTF8String  */
    TOK_VideotexString = 365,      /* TOK_VideotexString  */
    TOK_VisibleString = 366,       /* TOK_VisibleString  */
    TOK_WITH = 367,                /* TOK_WITH  */
    UTF8_BOM = 368,                /* "UTF-8 byte order mark"  */
    TOK_EXCEPT = 369,              /* TOK_EXCEPT  */
    TOK_INTERSECTION = 370,        /* TOK_INTERSECTION  */
    TOK_UNION = 371,               /* TOK_UNION  */
    TOK_TwoDots = 372,             /* ".."  */
    TOK_ThreeDots = 373,           /* "..."  */
    TOK_modulevaluereference = 374, /* TOK_modulevaluereference  */
    TOK_jer_base64 = 375,          /* TOK_jer_base64  */
    TOK_jer_instruction = 376,     /* TOK_jer_instruction  */
    TOK_jer_control = 377          /* TOK_jer_control  */
  };
  typedef enum yytokentype yytoken_kind_t;
#endif

/* Value type.  */
#if ! defined YYSTYPE && ! defined YYSTYPE_IS_DECLARED
union YYSTYPE
{
#line 176 "asn1p_y.y"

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

#line 230 "asn1p_y.h"

};
typedef union YYSTYPE YYSTYPE;
# define YYSTYPE_IS_TRIVIAL 1
# define YYSTYPE_IS_DECLARED 1
#endif


extern YYSTYPE asn1p_lval;


int asn1p_parse (void **param);


#endif /* !YY_ASN1P_ASN1P_Y_H_INCLUDED  */

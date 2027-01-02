/*
 * CLASS-related stuff.
 */
#ifndef	ASN1_PARSER_CLASS_H
#define	ASN1_PARSER_CLASS_H

struct asn1p_expr_s;	/* Forward declaration */

typedef struct asn1p_ioc_row_s {
	/* the next object with the same values but other objects in its
	 * object or object set fields: another object (X.681 13.4). The
	 * tables hold the first, whose values are those of all. */
	struct asn1p_ioc_row_s *twin;
	struct asn1p_ioc_cell_s {
		struct asn1p_expr_s *field;	/* may never be NULL */
		struct asn1p_expr_s *value;	/* may be left uninitialized */
		int new_ref;
		int given;	/* A setting was written for a field of a kind
				 * whose value is not kept (value is NULL) */
		char *setting;	/* The text of the settings of a variable-type
				 * value field, '\1' between them, to be
				 * checked against the type (X.681 11.8) */
		char *canon;	/* The text of a type or of a text setting
				 * without comments and needless white space */
		/* The settings of an object or object set field, each with the
		 * module whose names it is written in (X.681 15) */
		struct asn1p_ioc_link_s {
			struct asn1p_module_s *module;
			char *text;
			struct asn1p_ioc_link_s *next;
		} *links;
		int key;	/* A UNIQUE field whose values repeat, each in
				 * several rows of a table with link fields */
		/* Behind a link: of an extensible set, so a value of another
		 * type may occur (X.681 12.5), and the linked class's UNIQUE
		 * field */
		int linked_open, link_unique;
	} *column;
	size_t columns;
	int open_row;	/* A row of an extensible linked set (X.681 12.5) */
} asn1p_ioc_row_t;

asn1p_ioc_row_t *asn1p_ioc_row_new(struct asn1p_expr_s *oclass);
asn1p_ioc_row_t *asn1p_ioc_row_clone(asn1p_ioc_row_t *src);
size_t asn1p_ioc_row_max_identifier_length(asn1p_ioc_row_t *);
void asn1p_ioc_row_delete(asn1p_ioc_row_t *);
/* Add a link setting, once */
void asn1p_ioc_cell_add_link(struct asn1p_ioc_cell_s *,
		struct asn1p_module_s *, const char *text);
/* Whether the two have the same link settings, as written */
int asn1p_ioc_row_same_links(const asn1p_ioc_row_t *,
		const asn1p_ioc_row_t *);
/* The objects of "from" join those of "to", a row with the same values */
void asn1p_ioc_row_add_objects(asn1p_ioc_row_t *to,
		const asn1p_ioc_row_t *from);

typedef struct asn1p_ioc_table_s {
    asn1p_ioc_row_t **row;
    size_t rows;
    int extensible; /* 0 if non-extensible (sealed). Otherwise, extensible. */
    size_t root_rows; /* The rows [0, root_rows) are the extension root
                         (only when extensible; otherwise all rows are) */
    int state; /* 0: not computed, 1: being computed, 2: complete */
} asn1p_ioc_table_t;

asn1p_ioc_table_t *asn1p_ioc_table_new(void);
void asn1p_ioc_table_add(asn1p_ioc_table_t *, asn1p_ioc_row_t *row);
void asn1p_ioc_table_append(asn1p_ioc_table_t *it, asn1p_ioc_table_t *src);
size_t asn1p_ioc_table_max_identifier_length(asn1p_ioc_table_t *);
void asn1p_ioc_table_free(asn1p_ioc_table_t *);

/*
 * Match is similar to a comparison,
 * but -1 means error and 1 means not equal. 0 is OK
 */
int asn1p_ioc_row_match(const asn1p_ioc_row_t *, const asn1p_ioc_row_t *);
/* The canonical texts of two cells are one, and so are the types but for it */
int asn1p_ioc_cell_same_text(const struct asn1p_ioc_cell_s *,
		const struct asn1p_ioc_cell_s *);
int asn1p_ioc_row_numbers_differ(const asn1p_ioc_row_t *,
		const asn1p_ioc_row_t *);

struct asn1p_ioc_cell_s *asn1p_ioc_row_cell_fetch(asn1p_ioc_row_t *,
		const char *fieldname);

/*
 * WITH SYNTAX free-form chunks.
 */
typedef struct asn1p_wsyntx_chunk_s {
	enum {
		WC_LITERAL,
		WC_WHITESPACE,
		WC_FIELD,
		WC_OPTIONALGROUP
	} type;
	/*
	 * WC_LITERAL -> {token}
	 * WC_WHITESPACE -> {token}
	 * WC_FIELD -> {token}
	 * WC_OPTIONALGROUP -> {syntax}
	 */
	union {
		char *token;
		struct asn1p_wsyntx_s *syntax;
	} content;

	TQ_ENTRY(struct asn1p_wsyntx_chunk_s) next;
} asn1p_wsyntx_chunk_t;

typedef struct asn1p_wsyntx_s {

	struct asn1p_wsyntx_chunk_s *parent;

	TQ_HEAD(struct asn1p_wsyntx_chunk_s) chunks;

} asn1p_wsyntx_t;


/*
 * Constructor, destructor and cloning function.
 */
asn1p_wsyntx_chunk_t *asn1p_wsyntx_chunk_new(void);
void asn1p_wsyntx_chunk_free(asn1p_wsyntx_chunk_t *);
asn1p_wsyntx_chunk_t *asn1p_wsyntx_chunk_clone(asn1p_wsyntx_chunk_t *);

asn1p_wsyntx_t *asn1p_wsyntx_new(void);
void asn1p_wsyntx_free(asn1p_wsyntx_t *);
asn1p_wsyntx_t *asn1p_wsyntx_clone(asn1p_wsyntx_t *);

/*
 * RETURN VALUES:
 * 	 0:	Component has been added
 * 	-1:	Failure to add component (refer to errno)
 */
asn1p_wsyntx_chunk_t *asn1p_wsyntx_chunk_fromstring(char *token, int _copy);
asn1p_wsyntx_chunk_t *asn1p_wsyntx_chunk_fromsyntax(asn1p_wsyntx_t *syntax);


#endif	/* ASN1_PARSER_CLASS_H */

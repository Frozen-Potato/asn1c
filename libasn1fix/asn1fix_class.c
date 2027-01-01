#include "asn1fix_internal.h"
#include "asn1fix_cws.h"

/*
 * A field written "&v P" is lexically an object field of the class P; when P
 * is a type it is a value field of that type (X.681 9.2, 14.3), and an object
 * set field "&Vs P" is a value set field. The field gets the type as its
 * member, as "&v P{INTEGER}" has it. Returns the type, NULL when the field is
 * a class field (or P is not found).
 */
asn1p_expr_t *
asn1f_class_field_as_type(arg_t *arg, asn1p_expr_t *ioclass,
                          asn1p_expr_t *classfield) {
	asn1p_expr_t *expr;
	asn1p_expr_t *t;
	int saved_errno = errno;

	if(classfield->expr_type != A1TC_CLASSFIELD_OFS
	   && classfield->expr_type != A1TC_CLASSFIELD_OSFS)
		return NULL;
	if(!classfield->reference)
		return NULL;
	if(classfield->reference->comp_count == 1) {
		/* a parameterized one needs its actual parameters: said later */
		t = asn1f_lookup_in_module(ioclass->module,
				classfield->reference->components[0].name);
		if(t && t->lhs_params)
			return NULL;
	}
	t = WITH_MODULE(ioclass->module,
			asn1f_lookup_symbol(arg, NULL, classfield->reference));
	errno = saved_errno;
	if(!t || t->expr_type == A1TC_CLASSDEF
	   || t->meta_type == AMT_OBJECTCLASS)
		return NULL;
	if(t->expr_type == A1TC_REFERENCE) {
		/* a name for a class: "CAL ::= CL" */
		asn1p_expr_t *target = asn1f_class_target(arg, t);
		errno = saved_errno;
		if(!target || target->expr_type == A1TC_CLASSDEF
		   || target->meta_type == AMT_OBJECTCLASS)
			return NULL;
	}
	expr = TQ_FIRST(&classfield->members);
	if(!expr) {
		expr = asn1p_expr_new(classfield->_lineno, ioclass->module);
		if(!expr) return NULL;
		expr->expr_type = A1TC_REFERENCE;
		expr->meta_type = AMT_TYPEREF;
		expr->reference = asn1p_ref_clone(classfield->reference);
		if(!expr->reference) {
			asn1p_expr_free(expr);
			return NULL;
		}
		asn1p_expr_add(classfield, expr);
	}
	classfield->expr_type = (classfield->expr_type == A1TC_CLASSFIELD_OFS)
		? A1TC_CLASSFIELD_FTVFS : A1TC_CLASSFIELD_FTVSFS;
	return expr;
}

/*
 * Make one component "&o.&x" of the field names of "CL.&o.&x", so that the
 * reference is that of a field of CL like any other: the name also names
 * the column of the associated table (X.681 13.2 b).
 */
static int
join_field_names(asn1p_ref_t *ref) {
	size_t len = 0;
	char *name, *p;

	for(size_t i = 1; i < ref->comp_count; i++)
		len += strlen(ref->components[i].name) + 1;
	p = name = malloc(len);
	if(!name) return -1;
	for(size_t i = 1; i < ref->comp_count; i++) {
		p += snprintf(p, name + len - p, "%s%s", i > 1 ? "." : "",
			      ref->components[i].name);
	}
	ref->components[1].lex_type =
		ref->components[ref->comp_count - 1].lex_type;
	for(size_t i = 1; i < ref->comp_count; i++)
		free(ref->components[i].name);
	ref->components[1].name = name;
	ref->comp_count = 2;
	return 0;
}

/*
 * "CL.&o.&x" in a type, with CL the name of a class: the field names are
 * made one before the other passes read the references.
 */
static void
join_type_paths(arg_t *arg, asn1p_expr_t *expr) {
	asn1p_ref_t *ref = expr->reference;
	asn1p_expr_t *m;

	if(expr->expr_type == A1TC_REFERENCE
	   && (expr->meta_type == AMT_TYPEREF || expr->meta_type == AMT_TYPE)
	   && ref && ref->comp_count > 2 && ref->components[1].name[0] == '&') {
		asn1p_ref_t first = *ref;
		first.comp_count = 1;
		m = asn1f_lookup_symbol(arg, expr->rhs_pspecs, &first);
		if(m && m->meta_type != AMT_VALUE && m->meta_type != AMT_VALUESET)
			m = asn1f_class_target(arg, m);
		else
			m = NULL;
		if(m && m->expr_type == A1TC_CLASSDEF)
			(void)join_field_names(ref);
	}
	TQ_FOR(m, &expr->members, next)
		join_type_paths(arg, m);
	if(expr->rhs_pspecs)
		TQ_FOR(m, &expr->rhs_pspecs->members, next)
			join_type_paths(arg, m);
}

/* Decide the fields "&v P" of the classes of the module (see above). */
int
asn1f_resolve_class_field_types(arg_t *arg) {
	asn1p_expr_t *cls, *fld;
	TQ_FOR(cls, &arg->mod->members, next) {
		arg->expr = cls;
		join_type_paths(arg, cls);
	}
	TQ_FOR(cls, &arg->mod->members, next) {
		if(cls->meta_type != AMT_OBJECTCLASS
		   || cls->expr_type != A1TC_CLASSDEF)
			continue;
		arg->expr = cls;
		TQ_FOR(fld, &cls->members, next) {
			if(fld->meta_type == AMT_OBJECTFIELD)
				(void)asn1f_class_field_as_type(arg, cls, fld);
		}
	}
	return 0;
}


/*
 * A type of a field of a field, "CL.&o.&x" (X.681 14.1). All but the last
 * of the field names are those of object or object set fields, which lead
 * to a class (9.14). The names are in one component, "&o.&x"; this finds
 * the class of the last one and gives its field.
 */
static asn1p_expr_t *
class_field_path(arg_t *arg, asn1p_expr_t **ioclass, const asn1p_ref_t *ref,
		 int quiet) {
	const char *name = ref->components[1].name;
	const char *dot;

	while((dot = strchr(name, '.'))) {
		asn1p_expr_t *field, *next = NULL;
		char *link = calloc(1, dot - name + 1);
		if(!link) return NULL;
		memcpy(link, name, dot - name);
		field = asn1f_lookup_child(*ioclass, link);
		if(!field
		   || (field->expr_type != A1TC_CLASSFIELD_OFS
		       && field->expr_type != A1TC_CLASSFIELD_OSFS)
		   || asn1f_class_field_as_type(arg, *ioclass, field)) {
			if(!quiet) FATAL("%s at line %d: the class %s has no object or "
			      "object set field %s for a further field name "
			      "to follow (X.681 9.14, 14.1)",
			      asn1f_printable_reference(ref), ref->_lineno,
			      (*ioclass)->Identifier, link);
			free(link);
			return NULL;
		}
		if(field->reference)
			next = WITH_MODULE((*ioclass)->module,
				asn1f_lookup_symbol(arg, NULL,
						    field->reference));
		if(next) next = asn1f_class_target(arg, next);
		/* a dummy governor of a parameterized class is not read */
		if(!next || next->expr_type != A1TC_CLASSDEF) {
			if(!quiet) FATAL("%s at line %d: a type taken through the link "
			      "field %s (X.681 14.1, 9.14) is not supported",
			      asn1f_printable_reference(ref), ref->_lineno,
			      link);
			free(link);
			return NULL;
		}
		free(link);
		*ioclass = next;
		name = dot + 1;
	}
	dot = name;
	name = asn1f_lookup_child(*ioclass, dot) ? NULL : dot;
	if(name) {
		if(!quiet) FATAL("%s at line %d: the class %s has no field %s "
		      "(X.681 14.1)", asn1f_printable_reference(ref),
		      ref->_lineno, (*ioclass)->Identifier, name);
		return NULL;
	}
	return asn1f_lookup_child(*ioclass, dot);
}

/*
 * The field of the class `ioclass` that `ref` ("CL.&x", "CL.&o.&x") names,
 * or NULL; asn1f_class_access() says what is wrong with a path.
 */
asn1p_expr_t *
asn1f_class_ref_field(arg_t *arg, asn1p_expr_t *ioclass,
		      const asn1p_ref_t *ref) {
	if(ref->comp_count > 2
	   && join_field_names((asn1p_ref_t *)(uintptr_t)ref))
		return NULL;
	if(ref->comp_count != 2 || ref->components[1].name[0] != '&')
		return NULL;
	return class_field_path(arg, &ioclass, ref, 1);
}

asn1p_expr_t *
asn1f_class_access(arg_t *arg, asn1p_expr_t *rhs_pspecs, const asn1p_ref_t *ref) {
	asn1p_expr_t *ioclass;
	asn1p_expr_t *classfield;
	asn1p_expr_t *expr;
	asn1p_ref_t tmpref;

	assert(ref->comp_count > 1);

    DEBUG("ClassAccess lookup (%s%s) for line %d",
          asn1f_printable_reference(ref), rhs_pspecs ? ", parameterized" : "",
          ref->_lineno);

    /*
	 * Fetch the first part of the reference (OBJECT or ObjectSet).
	 * OBJECT.&<something>...
	 * ObjectSet.&<something>...
	 */
	assert(isupper(ref->components[0].name[0]));

	tmpref = *ref;
	tmpref.comp_count = 1;
	ioclass = asn1f_lookup_symbol(arg, rhs_pspecs, &tmpref);
	if(ioclass == NULL) {
        DEBUG("ClassAccess lookup (%s) failed",
              asn1f_printable_reference(&tmpref));
        errno = ESRCH;
		return NULL;
	}
    asn1p_expr_t *assignment = ioclass;
    ioclass = asn1f_class_target(arg, assignment);
    if(!ioclass || ioclass->expr_type != A1TC_CLASSDEF) {
        if(ioclass && !(assignment->_mark & TM_BROKEN)) {
            FATAL("Class field %s lookup at line %d in something that is not a class: %s at line %d",
                  asn1f_printable_reference(ref), ref->_lineno,
                  ioclass->Identifier, ioclass->_lineno);
            assignment->_mark |= TM_BROKEN;
        }
        if(arg->expr && (assignment->_mark & TM_BROKEN))
            arg->expr->_mark |= TM_BROKEN;
        errno = ioclass ? EINVAL : ESRCH;
        return NULL;
    }

	/* "CL.&o.&x": a name of a class, then field names */
	if(ref->comp_count > 2 && ref->components[1].name[0] == '&'
	   && assignment->meta_type != AMT_VALUE
	   && assignment->meta_type != AMT_VALUESET
	   && join_field_names((asn1p_ref_t *)(uintptr_t)ref))
		return NULL;
	if(ref->components[1].name[0] == '&'
	   && strchr(ref->components[1].name, '.')) {
		classfield = class_field_path(arg, &ioclass, ref, 0);
		if(!classfield) {
			assignment->_mark |= TM_BROKEN;
			if(arg->expr) arg->expr->_mark |= TM_BROKEN;
			errno = EINVAL;
			return NULL;
		}
	} else {
		classfield = asn1f_lookup_child(ioclass,
						ref->components[1].name);
	}
	if(classfield == NULL) {
		DEBUG("CLASS %s does not contain field %s",
			ioclass->Identifier, ref->components[1].name);
		errno = ESRCH;
		return NULL;
	}

	assert(classfield->meta_type == AMT_OBJECTFIELD);

	DEBUG("CLASS %s -> %s (%d)", ioclass->Identifier,
		classfield->Identifier, classfield->expr_type);

	switch(classfield->expr_type) {
	case A1TC_CLASSFIELD_TFS:
		if(TQ_FIRST(&classfield->members)) {
			/* Already have something */
		} else {
			expr = asn1p_expr_new(classfield->_lineno, arg->mod);
			expr->expr_type = ASN_TYPE_ANY;
			expr->meta_type = AMT_TYPE;
			asn1p_expr_add(classfield, expr);
		}
		/* Fall through */
	case A1TC_CLASSFIELD_FTVSFS:
		expr = TQ_FIRST(&classfield->members);
		if(expr && expr->expr_type == A1TC_REFERENCE && expr->reference) {
			asn1p_expr_t *t = WITH_MODULE(
				ioclass->module,
				asn1f_lookup_symbol(arg, NULL, expr->reference));
			if(t && (t->expr_type == A1TC_CLASSDEF
				 || t->meta_type == AMT_OBJECTCLASS))
				break;
		}
		assert(expr);
		return expr;
	case A1TC_CLASSFIELD_FTVFS:
		expr = TQ_FIRST(&classfield->members);
		assert(expr);
		return expr;
		break;
	case A1TC_CLASSFIELD_OFS:
	case A1TC_CLASSFIELD_OSFS:
		/*
		 * An all-capitals type name (e.g. &val S) is lexically
		 * indistinguishable from a class name, so the parser tags it
		 * OFS/OSFS with classfield->reference = S. If S resolves to a
		 * type rather than a CLASS, X.681 14.3 applies.
		 */
		expr = asn1f_class_field_as_type(arg, ioclass, classfield);
		if(expr) return expr;
		FATAL("%s.%s: an object field or object set field is not "
			"permitted as a type (X.681 14.5)",
			ioclass->Identifier, classfield->Identifier);
		return NULL;
	case A1TC_CLASSFIELD_VTVFS:
	case A1TC_CLASSFIELD_VTVSFS:
		/* X.681 14.4: an open type; the type of a row's value is that
		 * of its type field, the value the object's (X.682 10.6 b) */
		FATAL("%s.%s: a component of a variable-type value or value "
			"set field (X.681 14.4) is not supported: it would be "
			"an open type whose value is checked against the "
			"object set",
			ioclass->Identifier, classfield->Identifier);
		return NULL;
	default:
		FATAL("%s.%s: field type not yet supported. "
			"Consider donation to the asn1c author.",
			ioclass->Identifier, classfield->Identifier);
		return NULL;
	}

	return NULL;
}


/*
 * The associated table with link fields (X.681 13.2 b, 13.4): a row with a
 * link field becomes one row for each row of the linked table. Only the
 * links which the names follow are read (13.4 NOTE), so this ends also for
 * a class which leads to itself.
 */
#define PATH_MAX_NAMES 32

struct path_link {	/* "&a.&b" on the way to a column */
	char *name;
	const char *field;	/* the last of the names */
	int parent;		/* the link before it, -1: the object itself */
	asn1p_expr_t *cls;	/* the class which the link leads to */
};

struct path_row {
	asn1p_ioc_row_t *base;
	asn1p_ioc_row_t *sub[PATH_MAX_NAMES];	/* NULL: the link is empty */
	unsigned open;	/* a bit for each link which led to an extensible set */
};

/* The index of the link "name[0..len)" in `links`, which gets it */
static int
path_link_add(arg_t *arg, struct path_link *links, int *count,
	      asn1p_expr_t *cls, const char *name, size_t len) {
	char *text = calloc(1, len + 1);
	char *last;
	int i, parent = -1;

	if(!text) return -1;
	memcpy(text, name, len);
	for(i = 0; i < *count; i++) {
		if(!strcmp(links[i].name, text)) {
			free(text);
			return i;
		}
	}
	last = strrchr(text, '.');
	if(last) {
		parent = path_link_add(arg, links, count, cls, name,
				       last - text);
		if(parent < 0) {
			free(text);
			return -1;
		}
		cls = links[parent].cls;
	}
	if(*count == PATH_MAX_NAMES) {
		FATAL("More than %d link fields are followed at %s",
		      PATH_MAX_NAMES, text);
		free(text);
		return -1;
	}
	links[*count].name = text;
	links[*count].field = last ? last + 1 : text;
	links[*count].parent = parent;
	links[*count].cls =
		asn1f_link_class(arg, cls, links[*count].field, NULL);
	if(!links[*count].cls) {
		FATAL("%s: not an object or object set field", text);
		free(text);
		return -1;
	}
	return (*count)++;
}

/* Replace each row by one row for each object of the link `at` */
static int
path_follow(arg_t *arg, asn1p_expr_t *set, asn1p_expr_t *cls,
	    const struct path_link *links, int at, struct path_row **rows,
	    size_t *count, asn1p_ioc_table_t ***kept, size_t *nkept) {
	const struct path_link *link = &links[at];
	struct path_row *out = NULL;
	size_t n = 0;

	if(link->parent >= 0) cls = links[link->parent].cls;
	for(size_t r = 0; r < *count; r++) {
		struct path_row *row = &(*rows)[r];
		asn1p_ioc_row_t *from =
			link->parent < 0 ? row->base : row->sub[link->parent];
		asn1p_ioc_table_t *t = NULL;
		struct path_row *more;
		size_t k = 1;

		if(from) {
			t = asn1f_row_link_table(arg, set, cls, from,
						 link->field, set->_lineno,
						 NULL);
			if(!t) goto fail;
			/* the rows point into it */
			*kept = realloc(*kept, (*nkept + 1) * sizeof(**kept));
			assert(*kept);
			(*kept)[(*nkept)++] = t;
			/* each object of a row, for all its links */
			for(size_t j = k = 0; j < t->rows; j++)
				for(asn1p_ioc_row_t *o = t->row[j]; o; o = o->twin)
					k++;
			if(!k) k = 1;
		}
		more = realloc(out, (n + k) * sizeof(*out));
		if(!more) goto fail;
		out = more;
		for(size_t j = 0; j < (t && t->rows ? t->rows : 1); j++) {
			asn1p_ioc_row_t *o = t && t->rows ? t->row[j] : NULL;
			do {
				out[n] = *row;
				out[n].sub[at] = o;
				if(t && t->extensible) out[n].open |= 1u << at;
				n++;
				o = o ? o->twin : NULL;
			} while(o);
		}
	}
	free(*rows);
	*rows = out;
	*count = n;
	return 0;
fail:
	free(out);
	return -1;
}

/* A UNIQUE value in two rows: the rows are told apart by the other columns */
static void
path_mark_repeated_keys(asn1p_expr_t *set, asn1p_ioc_table_t *table) {
	for(size_t c = 0; table->rows && c < table->row[0]->columns; c++) {
		asn1p_expr_t *field = table->row[0]->column[c].field;
		int repeated = 0;

		if(!field->unique) continue;
		for(size_t i = 0; i < table->rows && !repeated; i++) {
			asn1p_expr_t *a = table->row[i]->column[c].value;
			for(size_t j = i + 1; a && j < table->rows; j++) {
				asn1p_expr_t *b =
					table->row[j]->column[c].value;
				if(b && !asn1p_expr_compare(a, b)) {
					repeated = 1;
					break;
				}
			}
		}
		if(!repeated) continue;
		field = asn1p_expr_clone(field, 0);
		assert(field);
		field->unique = 0;
		field->module = table->row[0]->column[c].field->module;
		asn1p_expr_add(set, field);
		for(size_t i = 0; i < table->rows; i++) {
			table->row[i]->column[c].field = field;
			table->row[i]->column[c].key = 1;
		}
	}
}

asn1p_expr_t *
asn1f_path_set(arg_t *arg, asn1p_expr_t *set, const asn1p_ref_t *ref,
	       const char **names, size_t count) {
	static int serial;
	struct path_link links[PATH_MAX_NAMES];
	asn1p_expr_t *field[PATH_MAX_NAMES];
	int owner[PATH_MAX_NAMES];
	int unique[PATH_MAX_NAMES];
	struct path_row *rows = NULL;
	asn1p_ioc_table_t *table = NULL, **subs = NULL;
	size_t nsubs = 0;
	asn1p_expr_t *cls, *res = NULL;
	asn1p_ref_t first = *ref;
	int nlinks = 0;
	size_t nrows = 0;
	char *name;
	size_t len;

	if(count > PATH_MAX_NAMES) {
		FATAL("More than %d names through link fields with %s",
		      PATH_MAX_NAMES, set->Identifier);
		return NULL;
	}
	first.comp_count = 1;
	cls = asn1f_lookup_symbol(arg, NULL, &first);
	if(cls) cls = asn1f_class_target(arg, cls);
	if(!cls || !set->ioc_table) return NULL;

	for(size_t i = 0; i < count; i++) {
		const char *dot = strrchr(names[i], '.');
		asn1p_expr_t *last;
		owner[i] = path_link_add(arg, links, &nlinks, cls, names[i],
					 dot - names[i]);
		if(owner[i] < 0) goto done;
		last = asn1f_lookup_child(links[owner[i]].cls, dot + 1);
		if(!last) goto done;
		/* the column: never UNIQUE behind a link */
		field[i] = asn1p_expr_clone(last, 0);
		assert(field[i]);
		free(field[i]->Identifier);
		field[i]->Identifier = strdup(names[i]);
		unique[i] = last->unique;
		field[i]->unique = 0;
		field[i]->module = links[owner[i]].cls->module;
	}

	nrows = set->ioc_table->rows;
	rows = calloc(nrows + 1, sizeof(*rows));
	if(!rows) goto done;
	nrows = 0;
	for(size_t r = 0; r < set->ioc_table->rows; r++)
		for(asn1p_ioc_row_t *o = set->ioc_table->row[r]; o; o = o->twin) {
			rows = realloc(rows, (nrows + 1) * sizeof(*rows));
			assert(rows);
			memset(&rows[nrows], 0, sizeof(*rows));
			rows[nrows++].base = o;
		}
	/* a link is after the one it follows */
	for(int l = 0; l < nlinks; l++)
		if(path_follow(arg, set, cls, links, l, &rows, &nrows,
			       &subs, &nsubs))
			goto done;

	table = asn1p_ioc_table_new();
	assert(table);
	table->extensible = set->ioc_table->extensible;
	for(size_t r = 0; r < nrows; r++) {
		asn1p_ioc_row_t *row = asn1p_ioc_row_clone(rows[r].base);
		size_t seen;
		assert(row);
		/* one object in each row of this table */
		asn1p_ioc_row_delete(row->twin);
		row->twin = NULL;
		row->column = realloc(row->column, (row->columns + count)
						   * sizeof(*row->column));
		assert(row->column);
		memset(row->column + row->columns, 0,
		       count * sizeof(*row->column));
		for(size_t i = 0; i < count; i++) {
			struct asn1p_ioc_cell_s *to =
				&row->column[row->columns++];
			struct asn1p_ioc_cell_s *from = NULL;
			if(rows[r].sub[owner[i]])
				from = asn1p_ioc_row_cell_fetch(
					rows[r].sub[owner[i]],
					strrchr(names[i], '.') + 1);
			to->field = field[i];
			to->new_ref = 1;
			to->link_unique = unique[i];
			for(int l = owner[i]; l >= 0; l = links[l].parent)
				to->linked_open |= (rows[r].open >> l) & 1;
			/* behind an empty link the column of the row is
			 * empty, as that of an OPTIONAL field */
			if(!rows[r].sub[owner[i]])
				field[i]->marker.flags =
					(field[i]->marker.flags & ~EM_DEFAULT)
					| EM_OPTIONAL;
			if(!from) continue;
			/* a value set may be given by its text only */
			if(from->value)
				to->value = asn1p_expr_clone_with_actuals(
					from->value, 0);
			to->given = from->given;
			if(from->setting) to->setting = strdup(from->setting);
		}
		row->open_row = rows[r].open != 0;
		if(row->open_row) table->extensible = 1;
		/* an object reached twice gives one row */
		for(seen = 0; seen < table->rows; seen++)
			if(table->row[seen]->open_row == row->open_row
			   && !asn1p_ioc_row_match(table->row[seen], row))
				break;
		if(seen < table->rows) {
			asn1p_ioc_row_t *kept = table->row[seen];
			for(size_t c = 0; c < row->columns; c++)
				kept->column[c].linked_open |= row->column[c].linked_open;
			asn1p_ioc_row_delete(row);
		} else {
			asn1p_ioc_table_add(table, row);
		}
	}
	table->root_rows = table->rows;
	table->state = 2;

	res = asn1p_expr_new(set->_lineno, set->module);
	assert(res);
	len = strlen(set->Identifier) + sizeof("_path") + 3 * sizeof(serial);
	name = malloc(len);
	assert(name);
	snprintf(name, len, "%s_path%d", set->Identifier, ++serial);
	res->Identifier = name;
	res->meta_type = set->meta_type;
	res->expr_type = set->expr_type;
	res->ioc_table = table;
	res->path_of = set;
	for(size_t i = 0; i < count; i++)
		asn1p_expr_add(res, field[i]);
	path_mark_repeated_keys(res, table);
done:
	for(size_t i = 0; i < nsubs; i++)
		asn1p_ioc_table_free(subs[i]);
	for(int l = 0; l < nlinks; l++)
		free(links[l].name);
	free(subs);
	free(rows);
	return res;
}

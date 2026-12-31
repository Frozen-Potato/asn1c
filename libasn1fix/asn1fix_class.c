#include "asn1fix_internal.h"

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

/* Decide the fields "&v P" of the classes of the module (see above). */
int
asn1f_resolve_class_field_types(arg_t *arg) {
	asn1p_expr_t *cls, *fld;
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
 * A type of a field of a field. X.681 9.14: all but the last of the field
 * names are those of object or object set fields, which lead to a class;
 * 14.1 takes such a FieldName, but asn1c does not follow it.
 */
static void
refuse_field_path(arg_t *arg, asn1p_expr_t *ioclass, const asn1p_ref_t *ref) {
	for(int i = 1; i + 1 < (int)ref->comp_count; i++) {
		asn1p_expr_t *field =
			asn1f_lookup_child(ioclass, ref->components[i].name);
		asn1p_expr_t *next = NULL;
		if(!field
		   || (field->expr_type != A1TC_CLASSFIELD_OFS
		       && field->expr_type != A1TC_CLASSFIELD_OSFS)
		   || asn1f_class_field_as_type(arg, ioclass, field)) {
			FATAL("%s at line %d: the class %s has no object or "
			      "object set field %s for a further field name "
			      "to follow (X.681 9.14, 14.1)",
			      asn1f_printable_reference(ref), ref->_lineno,
			      ioclass->Identifier, ref->components[i].name);
			return;
		}
		if(field->reference)
			next = WITH_MODULE(ioclass->module,
				asn1f_lookup_symbol(arg, NULL,
						    field->reference));
		if(next) next = asn1f_class_target(arg, next);
		/* a dummy governor of a parameterized class is not read */
		if(!next || next->expr_type != A1TC_CLASSDEF) goto unsupported;
		ioclass = next;
	}
	if(!asn1f_lookup_child(ioclass,
			ref->components[ref->comp_count - 1].name)) {
		FATAL("%s at line %d: the class %s has no field %s "
		      "(X.681 14.1)", asn1f_printable_reference(ref),
		      ref->_lineno, ioclass->Identifier,
		      ref->components[ref->comp_count - 1].name);
		return;
	}
unsupported:
	FATAL("%s at line %d: a type taken through the link field %s "
	      "(X.681 14.1, 9.14) is not supported",
	      asn1f_printable_reference(ref), ref->_lineno,
	      ref->components[1].name);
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

	classfield = asn1f_lookup_child(ioclass, ref->components[1].name);
	if(classfield == NULL) {
		DEBUG("CLASS %s does not contain field %s",
			ioclass->Identifier, ref->components[1].name);
		errno = ESRCH;
		return NULL;
	}

	assert(classfield->meta_type == AMT_OBJECTFIELD);

	DEBUG("CLASS %s -> %s (%d)", ioclass->Identifier,
		classfield->Identifier, classfield->expr_type);

	/* "CL.&o.&x": a name of a class, then field names */
	if(ref->comp_count > 2 && ref->components[1].name[0] == '&'
	   && assignment->meta_type != AMT_VALUE
	   && assignment->meta_type != AMT_VALUESET) {
		refuse_field_path(arg, ioclass, ref);
		assignment->_mark |= TM_BROKEN;
		if(arg->expr) arg->expr->_mark |= TM_BROKEN;
		errno = EINVAL;
		return NULL;
	}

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


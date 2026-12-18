#include "asn1fix_internal.h"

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
		if(classfield->reference) {
			asn1p_expr_t *t = WITH_MODULE(
				ioclass->module,
				asn1f_lookup_symbol(arg, NULL,
						    classfield->reference));
			if(t && t->expr_type != A1TC_CLASSDEF
			   && t->meta_type != AMT_OBJECTCLASS) {
				expr = TQ_FIRST(&classfield->members);
				if(!expr) {
					expr = asn1p_expr_new(
						classfield->_lineno,
						ioclass->module);
					if(!expr) return NULL;
					expr->expr_type = A1TC_REFERENCE;
					expr->meta_type = AMT_TYPEREF;
					expr->reference = asn1p_ref_clone(
						classfield->reference);
					if(!expr->reference) {
						asn1p_expr_free(expr);
						return NULL;
					}
					asn1p_expr_add(classfield, expr);
				}
				classfield->expr_type =
					(classfield->expr_type == A1TC_CLASSFIELD_OFS)
					? A1TC_CLASSFIELD_FTVFS
					: A1TC_CLASSFIELD_FTVSFS;
				return expr;
			}
		}
		/* Fall through */
	default:
		FATAL("%s.%s: field type not yet supported. "
			"Consider donation to the asn1c author.",
			ioclass->Identifier, classfield->Identifier);
		return NULL;
	}

	return NULL;
}


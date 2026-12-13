#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <assert.h>

#include "asn1parser.h"

/*
 * Construct a new empty parameters list.
 */
asn1p_paramlist_t *
asn1p_paramlist_new(int _lineno) {
	asn1p_paramlist_t *pl;

	pl = calloc(1, sizeof *pl);
	if(pl) {
		pl->_lineno = _lineno;
	}

	return pl;
}

void
asn1p_paramlist_free(asn1p_paramlist_t *pl) {
	if(pl) {
		if(pl->params) {
			int i = pl->params_count;
			while(i--) {
				asn1p_ref_free(pl->params[i].governor);
				asn1p_expr_free(pl->params[i].governor_expr);
				free(pl->params[i].argument);
				pl->params[i].governor = 0;
				pl->params[i].governor_expr = 0;
				pl->params[i].argument = 0;
			}
			free(pl->params);
			pl->params = 0;
		}

		free(pl);
	}
}

int
asn1p_paramlist_add_param(asn1p_paramlist_t *pl, asn1p_ref_t *gov, char *arg) {
	return asn1p_paramlist_add_param_expr(pl, gov, NULL, arg);
}

int
asn1p_paramlist_add_param_expr(asn1p_paramlist_t *pl, asn1p_ref_t *gov,
		asn1p_expr_t *gov_expr, char *arg) {

	if(!pl || !arg) {
		errno = EINVAL;
		return -1;
	}

	/*
	 * Make sure there's enough space to insert a new element.
	 */
	if(pl->params_count == pl->params_size) {
		int newsize = pl->params_size?pl->params_size<<2:4;
		void *p;
		p = realloc(pl->params,
			newsize * sizeof(pl->params[0]));
		if(p) {
			pl->params = p;
			pl->params_size = newsize;
		} else {
			return -1;
		}

	}

	if(!gov && gov_expr && gov_expr->expr_type == A1TC_REFERENCE
	   && !gov_expr->constraints && !gov_expr->rhs_pspecs
	   && gov_expr->tag.tag_class == TC_NOCLASS && gov_expr->reference) {
		gov = gov_expr->reference;
	}

	if(gov) {
		pl->params[pl->params_count].governor = asn1p_ref_clone(gov);
		if(pl->params[pl->params_count].governor == NULL)
			return -1;
	} else if(gov_expr && gov_expr->meta_type == AMT_TYPE
	          && !gov_expr->constraints && !gov_expr->rhs_pspecs
	          && gov_expr->tag.tag_class == TC_NOCLASS
	          && TQ_FIRST(&gov_expr->members) == NULL
	          && ASN_EXPR_TYPE2STR(gov_expr->expr_type)) {
		asn1p_ref_t *ref = asn1p_ref_new(gov_expr->_lineno, gov_expr->module);
		if(!ref || asn1p_ref_add_component(ref,
				ASN_EXPR_TYPE2STR(gov_expr->expr_type),
				RLT_UNKNOWN)) {
			asn1p_ref_free(ref);
			return -1;
		}
		pl->params[pl->params_count].governor = ref;
	} else {
		pl->params[pl->params_count].governor = 0;
	}

	if(gov_expr) {
		pl->params[pl->params_count].governor_expr = asn1p_expr_clone(gov_expr, 0);
		if(pl->params[pl->params_count].governor_expr == NULL) {
			asn1p_ref_free(pl->params[pl->params_count].governor);
			pl->params[pl->params_count].governor = 0;
			return -1;
		}
	} else {
		pl->params[pl->params_count].governor_expr = 0;
	}

	pl->params[pl->params_count].argument = strdup(arg);
	if(pl->params[pl->params_count].argument) {
		pl->params_count++;
		return 0;
	} else {
		asn1p_ref_free(pl->params[pl->params_count].governor);
		asn1p_expr_free(pl->params[pl->params_count].governor_expr);
		return -1;
	}
}

asn1p_paramlist_t *
asn1p_paramlist_clone(asn1p_paramlist_t *pl) {
	asn1p_paramlist_t *newpl;

	newpl = asn1p_paramlist_new(pl->_lineno);
	if(newpl) {
		int i;
		for(i = 0; i < pl->params_count; i++) {
			if(asn1p_paramlist_add_param_expr(newpl,
				pl->params[i].governor,
				pl->params[i].governor_expr,
				pl->params[i].argument
			)) {
				asn1p_paramlist_free(newpl);
				newpl = NULL;
				break;
			}
		}
	}

	return newpl;
}


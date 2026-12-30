#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "asn1parser.h"

asn1p_oid_t *
asn1p_oid_construct(asn1p_oid_arc_t *arc, int narcs) {
	asn1p_oid_t *oid;

	if(narcs <= 0)
		return NULL;

	oid = asn1p_oid_new();
	if(oid) {
		for(; narcs--; arc++) {
			if(asn1p_oid_add_arc(oid, arc)) {
				asn1p_oid_free(oid);
				return NULL;
			}
		}
	}

	return oid;
}

asn1p_oid_t *
asn1p_oid_new() {
	return calloc(1, sizeof(asn1p_oid_t));
}

int
asn1p_oid_add_arc(asn1p_oid_t *oid, asn1p_oid_arc_t *template) {
	void *p;
	p = realloc(oid->arcs, (oid->arcs_count + 1) * sizeof(oid->arcs[0]));
	if(p) {
		oid->arcs = p;
		oid->arcs[oid->arcs_count].name
				= template->name?strdup(template->name):0;
		oid->arcs[oid->arcs_count].number = template->number;
		oid->arcs_count++;
		return 0;
	} else {
		return -1;
	}
}

void
asn1p_oid_free(asn1p_oid_t *oid) {
	if(oid) {
		if(oid->arcs) {
			while(oid->arcs_count--) {
				free(oid->arcs[oid->arcs_count].name);
			}
			free(oid->arcs);
		}
		free(oid);
	}
}

asn1p_oid_arc_t *
asn1p_oid_arc_new(const char *optName, asn1c_integer_t optNumber /* = -1 */) {
	asn1p_oid_arc_t *arc;

	arc = calloc(1, sizeof *arc);
	if(arc) {
		if(optName)
			arc->name = strdup(optName);
		arc->number = optNumber;
	}

	return arc;
}

void
asn1p_oid_arc_free(asn1p_oid_arc_t *arc) {
	if(arc) {
		free(arc->name);
		free(arc);
	}
}

int
asn1p_oid_compare(const asn1p_oid_t *a, const asn1p_oid_t *b) {
	int i;

	for(i = 0; ; i++) {
		asn1c_integer_t cmp;

		if(b->arcs_count > i) {
			if(a->arcs_count <= i)
				return -1;
		} else if(a->arcs_count > i) {
			if(b->arcs_count <= i)
				return 1;
		} else if(b->arcs_count <= i && a->arcs_count <= i) {
			cmp = b->arcs_count - a->arcs_count;
			if(cmp < 0)
				return -1;
			else if(cmp > 0)
				return 1;
			return 0;
		}

		cmp = b->arcs[i].number - a->arcs[i].number;
		if(cmp < 0)
			return -1;
		else if(cmp > 0)
			return 1;
	}

}



/*
 * The names which may stand alone in an OBJECT IDENTIFIER value (X.680 32.7,
 * 32.8), each under the arcs where it is registered: Rec. ITU-T X.660 |
 * ISO/IEC 9834-1, Annex A.  Below { itu-t recommendation } the letters a to z
 * are the numbers 1 to 26.
 */
long
asn1p_oid_registered_arc(size_t count, unsigned long long first,
		unsigned long long second, const char *name, size_t len) {
	static const struct {
		unsigned char count, first;
		unsigned char number;
		const char *name;
	} arcs[] = {
		{ 0, 0, 0, "itu-t" }, { 0, 0, 0, "ccitt" }, { 0, 0, 1, "iso" },
		{ 0, 0, 2, "joint-iso-itu-t" }, { 0, 0, 2, "joint-iso-ccitt" },
		{ 1, 0, 0, "recommendation" }, { 1, 0, 1, "question" },
		{ 1, 0, 2, "administration" }, { 1, 0, 3, "network-operator" },
		{ 1, 0, 4, "identified-organization" },
		{ 1, 1, 0, "standard" }, { 1, 1, 1, "registration-authority" },
		{ 1, 1, 2, "member-body" }, { 1, 1, 3, "identified-organization" },
	};
	size_t i;

	if(count == 2 && first == 0 && second == 0)
		return len == 1 && *name >= 'a' && *name <= 'z'
			? *name - 'a' + 1 : -1;
	for(i = 0; i < sizeof(arcs) / sizeof(arcs[0]); i++) {
		if(arcs[i].count == count
		   && (!count || arcs[i].first == first)
		   && strlen(arcs[i].name) == len
		   && !memcmp(arcs[i].name, name, len))
			return arcs[i].number;
	}
	return -1;
}

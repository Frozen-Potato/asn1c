#include "asn1fix_internal.h"

/*
 * The scanner folds every "cstring" it reads (X.680 12.14.1), so the value
 * of a string is already folded; this is for the text of a string written
 * in a braced value, which the scanner has kept as it was written.
 */
size_t
asn1f_cstring_strip_lines(char *buf, size_t len) {
	return asn1p_cstring_fold(buf, len);
}

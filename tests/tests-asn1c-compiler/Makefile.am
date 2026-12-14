
dist_check_SCRIPTS = check-parsing.sh check-name-clash.sh check-named-bit.sh check-oid-default.sh check-brace-tuple.sh check-default-constructed.sh check-long-guard.sh
dist_check_SCRIPTS += check-oer-width.sh
dist_check_SCRIPTS += check-big-range.sh
dist_check_SCRIPTS += check-per-range-limit.sh
TESTS_ENVIRONMENT= CC="${CC}" top_srcdir=${top_srcdir} top_builddir=${top_builddir}
TESTS = $(dist_check_SCRIPTS)
CLEANFILES = .check-parsing.*.tmp
dist_check_SCRIPTS += check-int64-literals.sh
dist_check_SCRIPTS += check-int-wide-bounds.sh
dist_check_SCRIPTS += check-int-ext-check.sh
dist_check_SCRIPTS += check-int-literals-portable.sh
dist_check_SCRIPTS += check-killed-run.sh
dist_check_SCRIPTS += check-ioc-wide-id.sh
dist_check_SCRIPTS += check-default-u64.sh
dist_check_SCRIPTS += check-named-values.sh
dist_check_SCRIPTS += check-empty-oid-id.sh
dist_check_SCRIPTS += check-same-unused.sh

EXTRA_DIST = README $(srcdir)/*asn1*
dist_check_SCRIPTS += check-at-outermost.sh
dist_check_SCRIPTS += check-seqof-fatal.sh
dist_check_SCRIPTS += check-setof-open.sh
dist_check_SCRIPTS += check-at-late.sh
dist_check_SCRIPTS += check-at-choice.sh
dist_check_SCRIPTS += check-object-set-arithmetic.sh
dist_check_SCRIPTS += check-cast-qual.sh
dist_check_SCRIPTS += check-real-literal.sh
dist_check_SCRIPTS += check-default-wrong.sh
dist_check_SCRIPTS += check-default-subtype.sh
dist_check_SCRIPTS += check-composite-ids.sh
dist_check_SCRIPTS += check-relation-sets.sh
dist_check_SCRIPTS += check-default-card.sh
dist_check_SCRIPTS += check-param-names.sh
dist_check_SCRIPTS += check-param-actual.sh
dist_check_SCRIPTS += check-param-warning.sh
dist_check_SCRIPTS += check-param-gov-diag.sh

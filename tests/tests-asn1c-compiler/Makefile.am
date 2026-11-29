
dist_check_SCRIPTS = check-parsing.sh check-name-clash.sh check-named-bit.sh check-oid-default.sh check-brace-tuple.sh check-default-constructed.sh check-long-guard.sh
dist_check_SCRIPTS += check-oer-width.sh
TESTS_ENVIRONMENT= top_srcdir=${top_srcdir} top_builddir=${top_builddir}
TESTS = $(dist_check_SCRIPTS)
CLEANFILES = .check-parsing.*.tmp

EXTRA_DIST = README $(srcdir)/*asn1*

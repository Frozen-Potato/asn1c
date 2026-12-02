
dist_check_SCRIPTS = check-wire-golden.sh

# CC and CFLAGS (with the sanitizer flags, if any) are passed like in
# tests-c-compiler: the converter is built with the same compiler settings.
TESTS_ENVIRONMENT = MAKE="${MAKE}"                      \
                    CC="${CC}"                          \
                    CFLAGS="${TESTSUITE_CFLAGS} ${CFLAGS}" \
                    LDFLAGS="${LDFLAGS}"                \
                    srcdir=${srcdir}                    \
                    abs_top_srcdir=${abs_top_srcdir}    \
                    abs_top_builddir=${abs_top_builddir}
TESTS = $(dist_check_SCRIPTS)

EXTRA_DIST = README.md time-specs.txt specs values golden

@CODE_COVERAGE_RULES@

SUBDIRS = check-src

dist_check_SCRIPTS = check-assembly.sh

#Filter out the coverage options from CFLAGS as we don't need
#code coverage data for the tests executables
CFLAGS = $(filter-out $(CODE_COVERAGE_CFLAGS), @CFLAGS@)

TESTS_ENVIRONMENT= \
				   CC="${CC}" \
				   CXX="${CXX}" \
				   CFLAGS="${TESTSUITE_CFLAGS} ${CFLAGS}" \
				   CXXFLAGS="${CXXFLAGS}" \
				   LDFLAGS="${LDFLAGS}" \
				   LIBFUZZER_CFLAGS="${LIBFUZZER_CFLAGS}" \
				   ASAN_ENV_FLAGS="@ASAN_ENV_FLAGS@"       \
				   srcdir=${srcdir} \
				   abs_top_srcdir=${abs_top_srcdir} \
				   abs_top_builddir=${abs_top_builddir} \
				   ${srcdir}/check-assembly.sh

TESTS = 
TESTS += check-src/check-03.-fwide-types.c
TESTS += check-src/check-119.-fwide-types.-gen-PER.c
TESTS += check-src/check-119.-gen-PER.c
TESTS += check-src/check-126.-gen-PER.c
TESTS += check-src/check-127.-gen-PER.c
TESTS += check-src/check-131.-gen-PER.c
TESTS += check-src/check-132.-gen-PER.c
TESTS += check-src/check-133.-gen-PER.c
TESTS += check-src/check-135.-gen-OER.c
TESTS += check-src/check-148.c
TESTS += check-src/check-19.c
TESTS += check-src/check-22.-fwide-types.c
TESTS += check-src/check-24.-fwide-types.c
TESTS += check-src/check-25.-fwide-types.c
TESTS += check-src/check-30.-fwide-types.c
TESTS += check-src/check-31.-fwide-types.c
TESTS += check-src/check-32.c
TESTS += check-src/check-33.c
TESTS += check-src/check-35.c
TESTS += check-src/check-39.c
TESTS += check-src/check-41.-fwide-types.c
TESTS += check-src/check-41.c
TESTS += check-src/check-42.c
TESTS += check-src/check-43.c
TESTS += check-src/check-44.c
TESTS += check-src/check-46.c
TESTS += check-src/check-48.c
TESTS += check-src/check-50.c
TESTS += check-src/check-59.c
TESTS += check-src/check-60.c
TESTS += check-src/check-62.c
TESTS += check-src/check-65.c
TESTS += check-src/check-70.-fwide-types.c
TESTS += check-src/check-70.c
TESTS += check-src/check-72.-fcompound-names.c
TESTS += check-src/check-73.c
TESTS += check-src/check-92.-findirect-choice.c
TESTS += check-src/check-92.c
TESTS += check-src/check-158.-fcompound-names.c
TESTS += check-src/check-165.-fcompound-names.c
TESTS += check-src/check-167.-gen-PER.c
TESTS += check-src/check-168.-fcompound-names.-gen-PER.c
TESTS += check-src/check-169.-findirect-choice.c
TESTS += check-src/check-170.-gen-PER.c
TESTS += check-src/check-171.-gen-PER.c
TESTS += check-src/check-172.-gen-PER.c
TESTS += check-src/check-173.-gen-PER.c
TESTS += check-src/check-175.-gen-PER.c
TESTS += check-src/check-176.-gen-PER.c
TESTS += check-src/check-177.-fcompound-names.-gen-PER.c
TESTS += check-src/check-177.-fcompound-names.-fwide-types.-gen-PER.c
TESTS += check-src/check-177.-fcompound-names.-gen-OER.c
TESTS += check-src/check-177.-fcompound-names.-fwide-types.-gen-OER.c
TESTS += check-src/check-178.-gen-JER.c
TESTS += check-src/check-179.-fcompound-names.-gen-JER.c
TESTS += check-src/check-180.-fcompound-names.-gen-JER.-gen-PER.c
TESTS += check-src/check-181.-fcompound-names.-gen-PER.c
TESTS += check-src/check-182.-gen-PER.c
TESTS += check-src/check-183.-fcompound-names.-gen-OER.-gen-PER.c
TESTS += check-src/check-184.-fcompound-names.-gen-PER.c
TESTS += check-src/check-185.-fcompound-names.-fall-defs-global.-gen-PER.c
TESTS += check-src/check-186.-gen-OER.c
TESTS += check-src/check-191.-fcompound-names.-gen-PER.c
TESTS += check-src/check-192.-fcompound-names.c
TESTS += check-src/check-193.-fcompound-names.-fopen-type-unknown.-gen-JER.-gen-OER.-gen-PER.c
TESTS += check-src/check-194.-fcompound-names.c
TESTS += check-src/check-195.-fcompound-names.c
TESTS += check-src/check-199.-gen-OER.-gen-PER.c
TESTS += check-src/check-202.-fcompound-names.c
TESTS += check-src/check-203.-gen-PER.c
TESTS += check-src/check-204.-fcompound-names.-gen-OER.-gen-PER.c
TESTS += check-src/check-205.-gen-OER.-gen-PER.c
TESTS += check-src/check-206.-gen-OER.-gen-PER.c
TESTS += check-src/check-207.-gen-OER.c
TESTS += check-src/check-208.-gen-OER.-gen-PER.c
TESTS += check-src/check-209.-gen-OER.-gen-PER.c
TESTS += check-src/check-210.-gen-OER.-gen-PER.c
TESTS += check-src/check-211.-gen-OER.-gen-PER.c
TESTS += check-src/check-212.-gen-OER.-gen-PER.c
TESTS += check-src/check-213.-gen-OER.-gen-PER.c
TESTS += check-src/check-214.-gen-OER.-gen-PER.c
TESTS += check-src/check-215.-gen-OER.-gen-PER.c
TESTS += check-src/check-215.-gen-JER.c
TESTS += check-src/check-216.-gen-OER.-gen-PER.c
TESTS += check-src/check-217.-gen-JER.-gen-OER.-gen-PER.c
TESTS += check-src/check-218.-gen-OER.-gen-PER.c
TESTS += check-src/check-219.-gen-OER.-gen-PER.c
TESTS += check-src/check-220.-fopen-type-unknown.c
TESTS += check-src/check-220.-gen-OER.c
TESTS += check-src/check-221.-gen-JER.c
TESTS += check-src/check-222.-gen-JER.c
TESTS += check-src/check-223.-gen-JER.c
TESTS += check-src/check-225.-gen-JER.c
TESTS += check-src/check-226.-gen-JER.-gen-OER.-gen-PER.c
TESTS += check-src/check-224.c
TESTS += check-src/check-227.-gen-JER.c
TESTS += check-src/check-228.-gen-JER.-gen-OER.-gen-PER.c
TESTS += check-src/check-229.-fcompound-names.-gen-JER.-gen-OER.-gen-PER.c
TESTS += check-src/check-230.c
TESTS += check-src/check-231.c
TESTS += check-src/check-232.-fcompound-names.-gen-JER.c
TESTS += check-src/check-233.c
TESTS += check-src/check-234.-fwide-types.c
TESTS += check-src/check-235.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-236.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-237.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-238.c
TESTS += check-src/check-239.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-243.-fcompound-names.-gen-PER.-gen-OER.c
TESTS += check-src/check-244.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-245.c
TESTS += check-src/check-246.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-247.-gen-JER.c
TESTS += check-src/check-249.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-250.c
TESTS += check-src/check-251.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-252.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-253.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-254.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-255.-fcompound-names.-findirect-choice.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-256.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-256.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-257.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-258.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-259.c
TESTS += check-src/check-262.c
TESTS += check-src/check-263.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-263.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-264.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-265.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-266.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-267.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-268.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-269.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-270.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-271.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-272.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-273.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-273.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-274.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-274.-fcompound-names.-findirect-choice.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-275.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-275.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-275.-fcompound-names.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-276.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-277.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-278.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-279.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-282.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-282.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-284.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-284.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-285.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-286.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-286.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-286.-fcompound-names.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-286.-fcompound-names.-fno-constraints.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-287.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-287.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-287.-fno-constraints.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-288.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-288.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-288.-fcompound-names.-fopen-type-unknown.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-289.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-289.-fcompound-names.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-290.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-292.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-293.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-293.-fcompound-names.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-293.-fcompound-names.-findirect-choice.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-295.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-296.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-297.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-298.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-299.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-300.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-301.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-302.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-302.-fcompound-names.-fwide-types.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-303.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c
TESTS += check-src/check-305.-fcompound-names.-gen-PER.-gen-OER.-gen-JER.c

if TEST_64BIT
TESTS += check-src/check64-134.-gen-PER.c
TESTS += check-src/check-161.-gen-PER.c
TESTS += check-src/check-162.-gen-PER.c
TESTS += check-src/check-163.-gen-PER.c
TESTS += check-src/check-163.-fwide-types.-gen-PER.c
TESTS += check-src/check-164.-gen-PER.c
TESTS += check-src/check-197.-gen-OER.-gen-PER.c
TESTS += check-src/check-200.-gen-PER.c
TESTS += check-src/check64-136.-gen-OER.c
endif

EXTRA_DIST =    \
    data-62     \
    data-70     \
    data-119    \
    data-126    \
    check-src/check64-134.-gen-PER.c    \
    check-src/check64-136.-gen-OER.c

clean-local:
	rm -rf test-* skel-cache

# Shared skeleton objects for the test suites that compile generated code.
#
# Every such test would compile the same C runtime (the skeleton sources that
# asn1c links or copies into the test directory) with the same flags. The
# objects depend only on
#   - the compiler command line: CC and the C flags (SKEL_BASE_CFLAGS),
#   - ASN_MODULE_CFLAGS: the -DASN_DISABLE_OER_SUPPORT, -DASN_DISABLE_PER_SUPPORT
#     and -DASN_ENABLE_JER_SUPPORT that asn1c derives from -gen-/-no-gen-
#     flags; they are the only per-module defines the skeletons see,
#   - the skeleton sources: the .c file and, as one unit, every skeleton header,
# so each object is compiled once per such key under SKEL_CACHE_DIR and is
# copied into the test directories. Tests that must exercise the self-contained
# Makefile of a generated project do not include this file.
#
# The includer sets SKEL_SRC_DIR (the skeletons directory given to asn1c -S),
# SKEL_CACHE_DIR (already keyed by CC, C flags and SKEL_SRC_DIR) and
# SKEL_BASE_CFLAGS, then includes converter-example.mk, then this file.
# Nothing happens while ASN_MODULE_SRCS is empty (asn1c has not run yet).
#
# Parallel make: any number of tests may build the same cached object at once.
# Each compiles to a name of its own and renames it into place, so a reader
# never sees a partial file (identical content, whoever wins). A finisher that
# finds the object already in place and newer than every prerequisite discards
# its own and leaves the file alone: replacing it would race with the tests
# that are copying it (GNU cp fails with "replaced while being copied"). The
# copy goes to a name of its own in the test directory too and is retried.

SKEL_NAMES := $(notdir $(wildcard $(SKEL_SRC_DIR)/*.c))
SKEL_USED := $(filter $(SKEL_NAMES),$(ASN_MODULE_SRCS))
SKEL_SPACE := $(subst ,, )
SKEL_KEY := $(subst $(SKEL_SPACE),_,$(strip $(subst -D,,$(ASN_MODULE_CFLAGS))))
SKEL_OBJ_DIR = $(SKEL_CACHE_DIR)/$(if $(SKEL_KEY),$(SKEL_KEY),base)
SKEL_HDRS := $(wildcard $(SKEL_SRC_DIR)/*.h)
SKEL_CFLAGS = $(SKEL_BASE_CFLAGS) $(ASN_MODULE_CFLAGS) -I$(SKEL_SRC_DIR)

ifneq ($(SKEL_USED),)

$(SKEL_OBJ_DIR)/%.o: $(SKEL_SRC_DIR)/%.c $(SKEL_HDRS)
	@mkdir -p "$(SKEL_OBJ_DIR)"
	t="$@.$$$$.tmp"; \
	$(CC) $(SKEL_CFLAGS) -o "$$t" -c $< || { rm -f "$$t"; exit 1; }; \
	if test -f "$@" && test -z "`find $^ -newer "$@" 2>/dev/null`"; then \
		rm -f "$$t"; \
	else \
		mv -f "$$t" "$@" || { rm -f "$$t"; test -f "$@"; }; \
	fi

define SKEL_COPY_RULE
$(patsubst %.c,%.o,$(1)): $(SKEL_OBJ_DIR)/$(patsubst %.c,%.o,$(1))
	t="$$@.$$$$$$$$.tmp"; n=0; \
	until cp "$$<" "$$$$t" && mv -f "$$$$t" "$$@"; do \
		rm -f "$$$$t"; n=`expr $$$$n + 1`; \
		test $$$$n -lt 5 || exit 1; \
	done
endef
$(foreach s,$(SKEL_USED),$(eval $(call SKEL_COPY_RULE,$(s))))

endif

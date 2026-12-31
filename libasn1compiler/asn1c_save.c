#include "asn1c_internal.h"
#include "asn1c_compat.h"
#include "asn1c_fdeps.h"
#include "asn1c_lang.h"
#include "asn1c_misc.h"
#include "asn1c_save.h"
#include <asn1fix_export.h>
#include <genhash.h>
#include "asn1c_out.h"
#include "asn1c_ioc.h"
#include "asn1c_C.h"
#include <asn1_portable.h>	/* Windows: rename() that replaces */

#ifndef HAVE_SYMLINK
#define symlink(a,b) (errno=ENOSYS, -1)
#endif

/* Pedantically check fprintf's return value. */
static int safe_fprintf(FILE *fp, const char *fmt, ...) {
    va_list ap;
    va_start(ap, fmt);
    int ret = vfprintf(fp, fmt, ap);
    va_end(ap);
    assert(ret >= 0);
    return ret;
}

/* Pedantically check fwrite's return value. */
static size_t safe_fwrite(const void *ptr, size_t size, size_t nitems, FILE *stream) {
    size_t ret = fwrite(ptr, 1, size * nitems, stream);
    assert(ret == size * nitems);
    return ret;
}

#define	HINCLUDE(s)						\
	((arg->flags & A1C_INCLUDES_QUOTED)			\
		? safe_fprintf(fp_h, "#include \"%s\"\n", s)		\
		: safe_fprintf(fp_h, "#include <%s>\n", s))		\

enum include_type_result {
    TI_NOT_INCLUDED,
    TI_INCLUDED_FROM_BULK,
    TI_INCLUDED_FROM_CMDLINE
};

/*
 * The files written or copied into the output directory, each with the type
 * it is of (NULL: a support file).
 */
static struct written_file {
    char *name;
    const asn1p_expr_t *type;
} *written_files;
static size_t written_count, written_size;

static void
written_add(const char *base, const char *ext, const asn1p_expr_t *type) {
    size_t len = strlen(base) + strlen(ext) + 1;
    char *name = malloc(len);
    size_t i;

    assert(name);
    snprintf(name, len, "%s%s", base, ext);
    for(i = 0; i < written_count; i++) {
        if(strcmp(written_files[i].name, name) == 0) {
            free(name);
            return;
        }
    }
    if(written_count == written_size) {
        written_size = written_size ? 2 * written_size : 128;
        written_files = realloc(written_files,
                                written_size * sizeof(written_files[0]));
        assert(written_files);
    }
    written_files[written_count].name = name;
    written_files[written_count].type = type;
    written_count++;
}

/* Equal but for the case of ASCII letters, whatever the locale is */
static int
differ_in_case_only(const char *a, const char *b) {
    int differ = 0;
    for(; *a && *b; a++, b++) {
        int x = *a, y = *b;
        if(x != y) differ = 1;
        if(x >= 'A' && x <= 'Z') x += 'a' - 'A';
        if(y >= 'A' && y <= 'Z') y += 'a' - 'A';
        if(x != y) return 0;
    }
    return differ && !*a && !*b;
}

static void
written_describe(const struct written_file *f, char *buf, size_t size) {
    if(f->type) {
        snprintf(buf, size, "%s (type %s at line %d of module %s)", f->name,
                 f->type->Identifier, f->type->_lineno,
                 f->type->module->ModuleName);
    } else {
        snprintf(buf, size, "%s (support file)", f->name);
    }
}

/*
 * One warning for each two files which a file system that does not keep the
 * case apart (Windows, macOS) takes for one. Frees the list.
 */
static void
written_report(arg_t *arg) {
    size_t i, j;
    for(i = 0; i < written_count; i++) {
        for(j = i + 1; j < written_count; j++) {
            char x[1024], y[1024];
            if(!differ_in_case_only(written_files[i].name,
                                    written_files[j].name))
                continue;
            written_describe(&written_files[i], x, sizeof(x));
            written_describe(&written_files[j], y, sizeof(y));
            WARNING("The files %s and %s differ only in case: one overwrites "
                    "the other on Windows and macOS", x, y);
        }
    }
    for(i = 0; i < written_count; i++) free(written_files[i].name);
    free(written_files);
    written_files = NULL;
    written_count = written_size = 0;
}

static int asn1c_dump_streams(arg_t *arg, asn1c_dep_chainset *, const char *, int, char **);
static int asn1c_print_streams(arg_t *arg);
static int asn1c_save_streams(arg_t *arg, asn1c_dep_chainset *, const char *,
                              int, char **);
static int asn1c_copy_over(arg_t *arg, const char *destdir, const char *path,
                           const char *msg);
static int identical_files(const char *fname1, const char *fname2);
static int need_to_generate_pdu_collection(arg_t *arg);
static abuf *generate_pdu_collection(arg_t *arg);
static int generate_pdu_collection_file(arg_t *arg, const char *destdir);
static int generate_preamble(arg_t *, FILE *, int optc, char **argv);
static enum include_type_result include_type_to_pdu_collection(arg_t *arg);
static int pdu_collection_has_unused_types(arg_t *arg);
static const char *generate_pdu_C_definition(void);
static void asn1c__cleanup_pdu_type(void);
static int asn1c__pdu_type_lookup(const char *typename);
static int generate_constant_file(arg_t *arg, const asn1c_dep_chainset *deps,
                                  const char *datadir, const char *destdir);
static void hdr_graph_build(arg_t *arg);
static void hdr_graph_free(void);

static int
has_type_output(const asn1p_expr_t *expr) {
    return asn1_lang_map[expr->meta_type][expr->expr_type].type_cb
        && !(expr->_mark & TM_STD_UNUSED)
        && expr->meta_type != AMT_VALUE
        && !asn1f_is_class_assignment(expr)
        && (!(expr->_mark & TM_VALUESET_TEMPLATE)
            || expr->specializations.pspecs_count != 0)
        /* An unused parameterized template is an incomplete definition
         * (X.683 3.4.2): it has no code of its own. */
        && (!expr->lhs_params || expr->specializations.pspecs_count != 0);
}

static int
asn1c__save_library_makefile(arg_t *arg, const asn1c_dep_chainset *deps,
                             const char *datadir, const char *destdir,
                             const char *makefile_name) {
    asn1p_module_t *mod;
    FILE *mkf;

	mkf = asn1c_open_file(destdir, makefile_name, "", 0);
	if(mkf == NULL) {
		perror(makefile_name);
		return -1;
	}

	safe_fprintf(mkf, "ASN_MODULE_SRCS=");
	TQ_FOR(mod, &(arg->asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			if(has_type_output(arg->expr)) {
				safe_fprintf(mkf, "\t\\\n\t%s%s.c", destdir,
				asn1c_make_identifier(AMI_MASK_ONLY_SPACES | AMI_USE_PREFIX, arg->expr, 0));
			}
		}
	}
	safe_fprintf(mkf, "\n\nASN_MODULE_HDRS=");
	TQ_FOR(mod, &(arg->asn->modules), mod_next) {
		TQ_FOR(arg->expr, &(mod->members), next) {
			if(has_type_output(arg->expr)) {
                safe_fprintf(
                    mkf, "\t\\\n\t%s%s.h", destdir,
                    asn1c_make_identifier(AMI_MASK_ONLY_SPACES | AMI_USE_PREFIX, arg->expr, 0));
            }
		}
	}
	safe_fprintf(mkf, "\n\n");

	/*
	 * Move necessary skeleton files and add them to Makefile.am.targets.
	 */
    asn1c_dep_chain *dlist = asn1c_deps_flatten(deps, ~FDEP_CONVERTER);
    if(dlist) {
		char dstpath[PATH_MAX];
		char *dir_end;
		size_t dlen = strlen(datadir);

		if(dlen >= (sizeof(dstpath) / 2 - 2)) {
			safe_fprintf(stderr, "%s: skeletons directory path too long\n",
				datadir);
			safe_fprintf(mkf, ">>>ABORTED<<<");
			fclose(mkf);
			return -1;
		}
		memcpy(dstpath, datadir, dlen);
		dir_end = dstpath + dlen;
		*dir_end++ = '/';

		for(size_t i = 0; i < dlist->deps_count; i++) {
			char where[32]; /* Location of the */
			char *what_kind;	/* HDRS or SRCS */
			const asn1c_dep_filename *dep_file = dlist->deps[i];
			char *fname = dep_file->filename;
			char *dotH;

			assert(strlen(fname) < (sizeof(dstpath) / 2));
			strcpy(dir_end, fname);

			if(arg->flags & A1C_DEBUG) {
				snprintf(where, sizeof(where), "(line %d col %d)",
				dep_file->lineno, dep_file->column);
			} else {
				where[0] = '\0';
			}

            if(asn1c_copy_over(arg, destdir, dstpath, where) == -1) {
                safe_fprintf(mkf, ">>>ABORTED<<<");
				fclose(mkf);
				return -1;
			}

			/* HDRS versus SRCS */
			dotH = strrchr(fname, 'h');
			if(dotH && fname < dotH && dotH[-1] == '.' && !dotH[1]) {
				what_kind = "HDRS";
			} else {
				what_kind = "SRCS";
			}
            safe_fprintf(mkf, "ASN_MODULE_%s+=%s%s\n", what_kind, destdir,
                         fname);
        }

		asn1c_dep_chain_free(dlist);
	}

	safe_fprintf(
		mkf,
		"\n"
		"ASN_MODULE_CFLAGS=%s%s%s",
		(arg->flags & A1C_GEN_OER) ? "" : "-DASN_DISABLE_OER_SUPPORT ",
		(arg->flags & A1C_GEN_PER) ? "" : "-DASN_DISABLE_PER_SUPPORT ",
		(arg->flags & A1C_GEN_JER) ? "-DASN_ENABLE_JER_SUPPORT " : "");

	safe_fprintf(
		mkf,
		"\n\n"
		"lib_LTLIBRARIES+=libasncodec.la\n"
		"libasncodec_la_SOURCES="
		"$(ASN_MODULE_SRCS) $(ASN_MODULE_HDRS)\n"
		"libasncodec_la_CPPFLAGS=-I$(top_srcdir)/%s\n"
		"libasncodec_la_CFLAGS=$(ASN_MODULE_CFLAGS)\n"
		"libasncodec_la_LDFLAGS=-lm\n", destdir);
	fclose(mkf);
    safe_fprintf(stderr, "Generated %s%s\n", destdir, makefile_name);

    return 0;
}

static int
asn1c__save_example_mk_makefile(arg_t *arg, const asn1c_dep_chainset *deps,
                                const char *datadir, const char *destdir,
                                const char *makefile_name,
                                const char *library_makefile_name, int argc,
                                char **argv) {
    FILE *mkf;
    asn1c_dep_chain *dlist = asn1c_deps_flatten(deps, FDEP_CONVERTER);

    /* Generate converter-example.mk snippet */
    mkf = asn1c_open_file(destdir, makefile_name, "", 0);
    if(mkf == NULL) {
        perror(makefile_name);
        return -1;
    }
    safe_fprintf(
        mkf,
        "include %s%s\n\n"
        "LIBS += -lm\n"
        "CFLAGS += $(ASN_MODULE_CFLAGS) %s%s-I.\n"
        "ASN_LIBRARY ?= libasncodec.a\n"
        "ASN_PROGRAM ?= converter-example\n"
        "ASN_PROGRAM_SRCS ?= ",
        destdir, library_makefile_name,
        (arg->flags & A1C_PDU_TYPE) ? generate_pdu_C_definition() : "",
        need_to_generate_pdu_collection(arg) ? "-DASN_PDU_COLLECTION " : "");

    if(dlist) {
        for(size_t i = 0; i < dlist->deps_count; i++) {
            char dstpath[PATH_MAX];
            int ret = snprintf(dstpath, sizeof(dstpath), "%s/%s", datadir,
                               dlist->deps[i]->filename);
            if(ret <= 0 || (size_t)ret >= sizeof(dstpath)) {
                safe_fprintf(stderr, "%s/%s: file name too long\n", datadir,
                             dlist->deps[i]->filename);
                safe_fprintf(mkf, ">>>ABORTED<<<");
                fclose(mkf);
                return -1;
            }
            if(asn1c_copy_over(arg, destdir, dstpath, "implicit") == -1) {
                safe_fprintf(mkf, ">>>ABORTED<<<");
                fclose(mkf);
                return -1;
			}
            safe_fprintf(mkf, "\\\n\t%s%s", destdir, dlist->deps[i]->filename);
        }
        asn1c_dep_chain_free(dlist);
    }

    if(need_to_generate_pdu_collection(arg)) {
        safe_fprintf(mkf, "\\\n\t%spdu_collection.c", destdir);
        if(generate_pdu_collection_file(arg, destdir)) {
            return -1;
        }
    }

    safe_fprintf(
        mkf,
        "\n\nall: $(ASN_PROGRAM)\n"
        "\n$(ASN_PROGRAM): $(ASN_LIBRARY) $(ASN_PROGRAM_SRCS:.c=.o)"
        "\n\t$(CC) $(CFLAGS) $(CPPFLAGS) -o $(ASN_PROGRAM) "
        "$(ASN_PROGRAM_SRCS:.c=.o) $(LDFLAGS) $(ASN_LIBRARY) $(LIBS)\n"
        "\n$(ASN_LIBRARY): $(ASN_MODULE_SRCS:.c=.o)"
        "\n\t$(AR) rcs $@ $(ASN_MODULE_SRCS:.c=.o)\n"
        "\n.SUFFIXES:"
        "\n.SUFFIXES: .c .o\n"
        "\n.c.o:"
        "\n\t$(CC) $(CFLAGS) -o $@ -c $<\n"
        "\nclean:"
        "\n\trm -f $(ASN_PROGRAM) $(ASN_LIBRARY)"
        "\n\trm -f $(ASN_MODULE_SRCS:.c=.o) $(ASN_PROGRAM_SRCS:.c=.o)\n"
        "\nregen: regenerate-from-asn1-source\n"
        "\nregenerate-from-asn1-source:\n\t");

    for(int i = 0; i < argc; i++) {
        safe_fprintf(mkf, "%s%s", i ? " " : "", argv[i]);
    }
    safe_fprintf(mkf, "\n\n");

    fclose(mkf);
    safe_fprintf(stderr, "Generated %s%s\n", destdir, makefile_name);

	return 0;
}

static int
asn1c__save_example_am_makefile(arg_t *arg, const asn1c_dep_chainset *deps, const char *datadir,
                                const char *destdir, const char *makefile_name,
                                const char *library_makefile_name, int argc,
                                char **argv) {
	FILE *mkf;
	asn1c_dep_chain *dlist = asn1c_deps_flatten(deps, FDEP_CONVERTER);

	/* Generate example.am snippet */
	mkf = asn1c_open_file(destdir, makefile_name, "", 0);
	if(mkf == NULL) {
		return -1;
	}
	safe_fprintf(mkf,
	             "include %s%s\n\n"
	             "bin_PROGRAMS += asn1convert\n"
	             "asn1convert_CFLAGS = $(ASN_MODULE_CFLAGS) %s%s\n"
	             "asn1convert_CPPFLAGS = -I$(top_srcdir)/%s\n"
	             "asn1convert_LDADD = libasncodec.la\n"
	             "asn1convert_SOURCES = ",
	             destdir, library_makefile_name,
	             (arg->flags & A1C_PDU_TYPE) ? generate_pdu_C_definition() : "",
	             need_to_generate_pdu_collection(arg) ? "-DASN_PDU_COLLECTION " : "", destdir);

	if(dlist) {
		for(size_t i = 0; i < dlist->deps_count; i++) {
			char dstpath[PATH_MAX];
			int ret = snprintf(dstpath, sizeof(dstpath), "%s/%s", datadir,
			                   dlist->deps[i]->filename);
			if(ret <= 0 || (size_t)ret >= sizeof(dstpath)) {
				safe_fprintf(stderr, "%s/%s: file name too long\n", datadir,
				             dlist->deps[i]->filename);
				safe_fprintf(mkf, ">>>ABORTED<<<");
				fclose(mkf);
				return -1;
			}
			if(asn1c_copy_over(arg, destdir, dstpath, "implicit") == -1) {
				safe_fprintf(mkf, ">>>ABORTED<<<");
				fclose(mkf);
				return -1;
			}
			safe_fprintf(mkf, "\\\n\t%s%s", destdir, dlist->deps[i]->filename);
		}
		asn1c_dep_chain_free(dlist);
	}

	if(need_to_generate_pdu_collection(arg)) {
		safe_fprintf(mkf, "\\\n\t%spdu_collection.c", destdir);
		if(generate_pdu_collection_file(arg, destdir))
			return -1;
	}

	safe_fprintf(mkf,
	             "\nregen: regenerate-from-asn1-source\n"
	             "\nregenerate-from-asn1-source:\n\t");

	for(int i = 0; i < argc; i++)
		safe_fprintf(mkf, "%s%s", i ? " " : "", argv[i]);
	safe_fprintf(mkf, "\n\n");

	fclose(mkf);
	safe_fprintf(stderr, "Generated %s%s\n", destdir, makefile_name);

	return 0;
}

static int
asn1c__save_autotools_example(const char *destdir,
                              const char *program_makefile_name) {
	FILE *fd;
	const char* confac = "configure.ac";
	const char* makeam = "Makefile.am";

	if ((access(confac, F_OK) != -1)
	    || (access(makeam, F_OK) != -1))
	{
		safe_fprintf(stderr, "Refusing to overwrite existing '%s' or '%s'\n", confac, makeam);
		return -1;
	}

	fd = asn1c_open_file("", confac, "", 0);
	if(fd == NULL) {
		perror(confac);
		return -1;
	}

	safe_fprintf(fd,
	             "AC_INIT([asn1convert],[0.1])\n"
	             "AM_INIT_AUTOMAKE([-Werror foreign subdir-objects])\n"
	             "AC_PREREQ([2.62])\n"
	             "AC_PROG_CC\n"
	             "LT_INIT\n"
	             "AM_SILENT_RULES([yes])\n"
	             "AC_CONFIG_FILES([Makefile])\n"
	             "AC_OUTPUT\n");
	fclose(fd);
	safe_fprintf(stderr, "Generated minimal example %s\n", confac);

	fd = asn1c_open_file("", makeam, "", 0);
	if(fd == NULL) {
		perror(makeam);
		return -1;
	}

	safe_fprintf(fd,
	             "bin_PROGRAMS =\n"
	             "lib_LTLIBRARIES =\n"
	             "include %s%s\n\n",
	             destdir, program_makefile_name);

	fclose(fd);
	safe_fprintf(stderr, "Generated minimal example %s\n", makeam);
	safe_fprintf(stderr, "\nRun the following to generate a configure script:\n");
	safe_fprintf(stderr, "$ autoreconf --force --install\n");
	return 0;
}

static int
can_generate_pdu_collection(arg_t *arg) {
    abuf *buf = generate_pdu_collection(arg);
    if(!buf) {
        return -1;
    }
    abuf_free(buf);
    return 0;
}

int
asn1c_save_compiled_output(arg_t *arg, const char *datadir, const char *destdir,
                           int argc, int optc, char **argv) {
    int ret = 0;
    int have_types = 0;
    int have_concrete_types = 0;

    const char* example_am_makefile = "Makefile.am.asn1convert";
    const char* program_makefile = "converter-example.mk";
    const char* library_makefile = "Makefile.am.libasncodec";

    /*
     * Early check that we can properly generate PDU collection.
     */
    if(can_generate_pdu_collection(arg) == -1) {
        return -1;
    }

    asn1c_dep_chainset *deps;
    int constants_failed;
    do {
        asn1p_module_t *mod;

        deps = asn1c_read_file_dependencies(arg, datadir);
        if(!deps && datadir) {
            WARNING(
                "Cannot read file-dependencies information "
                "from %s\n",
                datadir);
        }

        hdr_graph_build(arg);
        TQ_FOR(mod, &(arg->asn->modules), mod_next) {
            TQ_FOR(arg->expr, &(mod->members), next) {
                if(has_type_output(arg->expr)) {
                    have_types = 1;
                    if(!arg->expr->lhs_params
                       || arg->expr->specializations.pspecs_count)
                        have_concrete_types = 1;
                    ret = asn1c_dump_streams(arg, deps, destdir, optc, argv);
                    if(ret) break;
                }
            }
            if(ret) break;
        }
        if(ret) break;

        if(!have_concrete_types) {
            safe_fprintf(stderr, "No types found to generate code for\n");
        }
        if(!have_types) break;

        /*
         * Dump out the Makefile template and the rest of the support code.
         */
        if((arg->flags & A1C_PRINT_COMPILED)
           || (arg->flags & A1C_OMIT_SUPPORT_CODE)) {
            ret = 0;    /* Success */
            break;
        }

        ret = asn1c__save_library_makefile(arg, deps, datadir, destdir,
                                           library_makefile);
        if(ret) break;

        if(arg->flags & A1C_GEN_EXAMPLE) {
            ret = asn1c__save_example_mk_makefile(arg, deps, datadir, destdir,
                                                  program_makefile,
                                                  library_makefile, argc, argv);
            if(ret) break;
            ret = asn1c__save_example_am_makefile(arg, deps, datadir, destdir,
                                                  example_am_makefile,
                                                  library_makefile, argc, argv);
            if(ret) break;

            if(arg->flags & A1C_GEN_AUTOTOOLS_EXAMPLE) {
                ret = asn1c__save_autotools_example(destdir, example_am_makefile);
                if(ret) break;
            }
        }
    } while(0);

    hdr_graph_free();
    asn1c__cleanup_pdu_type();

    constants_failed = generate_constant_file(arg, have_types ? deps : NULL,
                                              datadir, destdir);
    asn1c_dep_chainset_free(deps);
    written_report(arg);
    if(constants_failed && !have_types && !ret)
        ret = -1;

    return ret;
}

/*
 * Dump the streams.
 */
static int
asn1c_dump_streams(arg_t *arg, asn1c_dep_chainset *deps, const char *destdir,
                   int optc, char **argv) {
    if(asn1c_ioc_resolve_tables(arg->expr->data)) {
        safe_fprintf(stderr, "Out of memory\n");
        return -1;
    }
    if(arg->flags & A1C_PRINT_COMPILED) {
		return asn1c_print_streams(arg);
	} else {
		return asn1c_save_streams(arg, deps, destdir, optc, argv);
	}
}

static int
asn1c_print_streams(arg_t *arg)  {
	compiler_streams_t *cs = arg->expr->data;
	asn1p_expr_t *expr = arg->expr;
	int i;

	for(i = 1; i < OT_MAX; i++) {
		out_chunk_t *ot;
		if(TQ_FIRST(&cs->destination[i].chunks) == NULL)
			continue;

		printf("\n/*** <<< %s [%s] >>> ***/\n\n",
			_compiler_stream2str[i],
			expr->Identifier);

		TQ_FOR(ot, &(cs->destination[i].chunks), next) {
			safe_fwrite(ot->buf, ot->len, 1, stdout);
		}
	}

	return 0;
}

/*
 * Headers that need each other.
 *
 * The C types of all instances of a parameterized type are in the header of
 * its template, so two headers may need each other although no type contains
 * itself: with Pair{P} ::= SEQUENCE { p P }, Wrap{P} ::= SEQUENCE { w Pair{P} }
 * the types of Pair{Wrap{T}} come in the order Pair_P1, Wrap_P0, Pair_P0.
 * No order of #include lines gives that. The declarations of such a set of
 * headers are written into one of them (the leader), the types in the order
 * of their use, and the other headers of the set include it.
 *
 * Only a set that has no other way is changed: its headers include each other
 * before their types, and a type of one uses a type name of another.
 */
typedef struct hdr {
	asn1p_expr_t *expr;
	char *name;		/* The file name without ".h" */
	struct hdr *leader;	/* Of the set it belongs to, or NULL */
	abuf *types;		/* Leader only: the types of the set */
	int index, low, on_stack;
} hdr_t;

static struct {
	hdr_t *hdrs;		/* Sorted by name */
	hdr_t **stack;
	size_t count, stack_count;
	int counter;
} hdr_graph;

typedef struct hdr_set {
	struct hdr_unit {	/* A plain type or an instance */
		const hdr_t *hdr;
		const void *unit;	/* out_chunk_t.unit */
		abuf *text;	/* Its C types */
		int state;	/* 0 new, 1 being ordered, 2 done */
	} *units;
	struct hdr_name {	/* A typedef name in the text of a unit */
		const char *id;
		size_t len, unit;
	} *names;
	size_t units_count, names_count;
	abuf *types;
	int needed;		/* A header needs a type of another one */
} hdr_set_t;

#define	HDR_GROW(ptr, count)	do {					\
		(ptr) = realloc((ptr), ((count) + 1) * sizeof(*(ptr)));	\
		assert(ptr);						\
	} while(0)

#define	HDR_CHUNKS(ot, h, idx)						\
	TQ_FOR(ot, &(((compiler_streams_t *)(h)->expr->data)		\
			->destination[idx].chunks), next)

static int
hdr_compar(const void *a, const void *b) {
	return strcmp(((const hdr_t *)a)->name, ((const hdr_t *)b)->name);
}

/* The generated header that this #include line names, or NULL */
static hdr_t *
hdr_included(const out_chunk_t *ot) {
	hdr_t key, *h;
	char *end;

	if(strncmp(ot->buf, "#include \"", 10)) return NULL;
	key.name = strdup(ot->buf + 10);
	assert(key.name);
	end = strstr(key.name, ".h\"");
	if(end) *end = '\0';
	h = bsearch(&key, hdr_graph.hdrs, hdr_graph.count, sizeof(key),
		hdr_compar);
	free(key.name);
	return h;
}

/*
 * The next C identifier from p on, or NULL. *depth follows the braces, and
 * *semicolon tells whether there is a ";" before the identifier.
 */
static const char *
hdr_next_identifier(const char *p, size_t *len, int *depth, int *semicolon) {
	for(*semicolon = 0; *p; p++) {
		if(p[0] == '/' && p[1] == '*') {
			p = strstr(p + 2, "*/");
			assert(p);
			p++;
		} else if(p[0] == '/' && p[1] == '/') {
			p += strcspn(p, "\n") - 1;
		} else if(*p == '_' || isalnum((unsigned char)*p)) {
			for(*len = 1; p[*len] == '_'
				|| isalnum((unsigned char)p[*len]); ++*len);
			if(!isdigit((unsigned char)*p)) return p;
			p += *len - 1;
		} else {
			*depth += (*p == '{') - (*p == '}');
			if(*p == ';') *semicolon = 1;
		}
	}
	return NULL;
}

/* Add the typedef names that unit u defines: the last word before the ";" */
static void
hdr_add_names(hdr_set_t *set, size_t u) {
	const char *p = set->units[u].text->buffer, *id = NULL;
	size_t len = 0, next_len = 0;
	int depth = 0, semicolon, in_typedef = 0;

	for(; p; p = id + len) {
		int outer = (depth == 0);
		p = hdr_next_identifier(p, &next_len, &depth, &semicolon);
		if(in_typedef && outer && semicolon) {
			HDR_GROW(set->names, set->names_count);
			set->names[set->names_count].id = id;
			set->names[set->names_count].len = len;
			set->names[set->names_count++].unit = u;
			in_typedef = 0;
		}
		if(!p) break;
		id = p;
		len = next_len;
		if(!depth && len == 7 && !strncmp(id, "typedef", 7))
			in_typedef = 1;
	}
}

/* Write unit u after the units it uses; -1 if the types contain each other */
static int
hdr_order_unit(hdr_set_t *set, size_t u) {
	struct hdr_unit *unit = &set->units[u];
	const char *p = unit->text->buffer;
	int depth = 0, semicolon;
	size_t len = 0, n;

	if(unit->state) return unit->state == 1 ? -1 : 0;
	unit->state = 1;
	while((p = hdr_next_identifier(p, &len, &depth, &semicolon))) {
		for(n = 0; n < set->names_count; n++) {
			const struct hdr_name *name = &set->names[n];
			if(name->unit == u || name->len != len
			|| strncmp(name->id, p, len)) continue;
			if(set->units[name->unit].hdr != unit->hdr)
				set->needed = 1;
			if(hdr_order_unit(set, name->unit)) return -1;
		}
		p += len;
	}
	unit->state = 2;
	abuf_buf(set->types, unit->text);
	return 0;
}

/* Give the set of headers a leader if they cannot be compiled as they are */
static void
hdr_resolve_set(hdr_t **hdrs, size_t count) {
	static const int streams[] = { OT_DEPS, OT_FWD_DEFS, OT_TYPE_DECLS };
	hdr_set_t set = { NULL, NULL, 0, 0, abuf_new(), 0 };
	hdr_t *leader = hdrs[0];
	size_t i, u, k;
	int ret = 0;

	for(i = 0; i < count; i++) {
		size_t first = set.units_count;
		if(hdrs[i] < leader) leader = hdrs[i];
		for(k = 0; k < sizeof(streams) / sizeof(streams[0]); k++) {
			out_chunk_t *ot;
			HDR_CHUNKS(ot, hdrs[i], streams[k]) {
				for(u = first; u < set.units_count; u++)
					if(set.units[u].unit == ot->unit) break;
				if(u == set.units_count) {
					HDR_GROW(set.units, u);
					set.units[u].hdr = hdrs[i];
					set.units[u].unit = ot->unit;
					set.units[u].text = abuf_new();
					set.units[u].state = 0;
					set.units_count++;
				}
				abuf_add_bytes(set.units[u].text, ot->buf,
					ot->len);
			}
		}
	}
	for(u = 0; u < set.units_count; u++) hdr_add_names(&set, u);
	for(u = 0; u < set.units_count && !ret; u++)
		ret = hdr_order_unit(&set, u);
	if(!ret && set.needed) {
		for(i = 0; i < count; i++) hdrs[i]->leader = leader;
		leader->types = set.types;
	} else {
		abuf_free(set.types);
	}
	for(u = 0; u < set.units_count; u++) abuf_free(set.units[u].text);
	free(set.units);
	free(set.names);
}

/* Find the sets of headers that include each other (Tarjan) */
static void
hdr_visit(hdr_t *h) {
	size_t first = hdr_graph.stack_count, i;
	out_chunk_t *ot;

	h->index = h->low = ++hdr_graph.counter;
	h->on_stack = 1;
	hdr_graph.stack[hdr_graph.stack_count++] = h;
	HDR_CHUNKS(ot, h, OT_INCLUDES) {
		hdr_t *to = hdr_included(ot);
		if(!to) continue;
		if(!to->index) hdr_visit(to);
		if(to->on_stack && to->low < h->low) h->low = to->low;
	}
	if(h->low != h->index) return;
	for(i = first; i < hdr_graph.stack_count; i++)
		hdr_graph.stack[i]->on_stack = 0;
	if(hdr_graph.stack_count - first > 1)
		hdr_resolve_set(&hdr_graph.stack[first],
			hdr_graph.stack_count - first);
	hdr_graph.stack_count = first;
}

static void
hdr_graph_free(void) {
	for(size_t i = 0; i < hdr_graph.count; i++) {
		free(hdr_graph.hdrs[i].name);
		if(hdr_graph.hdrs[i].types) abuf_free(hdr_graph.hdrs[i].types);
	}
	free(hdr_graph.hdrs);
	free(hdr_graph.stack);
	memset(&hdr_graph, 0, sizeof(hdr_graph));
}

static void
hdr_graph_build(arg_t *arg) {
	asn1p_module_t *mod;
	asn1p_expr_t *expr;

	TQ_FOR(mod, &(arg->asn->modules), mod_next)
		TQ_FOR(expr, &(mod->members), next) {
			hdr_t h = { expr, NULL, NULL, NULL, 0, 0, 0 };
			if(!has_type_output(expr) || !expr->data) continue;
			h.name = strdup(asn1c_make_identifier(
				AMI_MASK_ONLY_SPACES | AMI_USE_PREFIX,
				expr, (char *)0));
			assert(h.name);
			HDR_GROW(hdr_graph.hdrs, hdr_graph.count);
			hdr_graph.hdrs[hdr_graph.count++] = h;
		}
	if(!hdr_graph.count) return;
	qsort(hdr_graph.hdrs, hdr_graph.count, sizeof(hdr_t), hdr_compar);
	HDR_GROW(hdr_graph.stack, hdr_graph.count);
	for(size_t i = 0; i < hdr_graph.count; i++)
		if(!hdr_graph.hdrs[i].index) hdr_visit(&hdr_graph.hdrs[i]);
}

/* Add the lines of the stream that are not there yet */
static void
hdr_add_stream(abuf *ab, const hdr_t *h, int stream) {
	out_chunk_t *ot;
	HDR_CHUNKS(ot, h, stream) {
		const hdr_t *to = hdr_included(ot);
		if(to && to->leader == h->leader) continue;
		if(!strstr(ab->buffer, ot->buf)) abuf_str(ab, ot->buf);
	}
}

/*
 * Write the declarations of the header if it belongs to a set with a leader.
 * Returns 0 if it does not.
 */
static int
hdr_save_in_set(const asn1p_expr_t *expr, FILE *fp_h, asn1c_dep_chainset *deps,
		const char *header_id) {
	const hdr_t *h = NULL, *end = hdr_graph.hdrs + hdr_graph.count, *m;
	abuf *inc, *names, *fwd, *funcs;
	out_chunk_t *ot;

	for(m = hdr_graph.hdrs; m < end; m++)
		if(m->expr == expr) h = m;
	if(!h || !h->leader) return 0;

	inc = abuf_new();
	names = abuf_new();
	fwd = abuf_new();
	funcs = abuf_new();
	if(h != h->leader)
		abuf_printf(inc, "#include \"%s.h\"\t/* Has the types */\n",
			h->leader->name);
	for(m = hdr_graph.hdrs; m < end; m++) {
		if(m != h && (h != h->leader || m->leader != h)) continue;
		HDR_CHUNKS(ot, m, OT_INCLUDES)
			asn1c_activate_dependency(deps, ot->buf, header_id);
		hdr_add_stream(inc, m, OT_INCLUDES);
		abuf_printf(names, " *\t%s.h\n", m->name);
		hdr_add_stream(fwd, m, OT_FWD_DECLS);
		HDR_CHUNKS(ot, m, OT_FUNC_DECLS) abuf_str(funcs, ot->buf);
	}
	safe_fprintf(fp_h, "\n/* Including external dependencies */\n%s",
		inc->buffer);
	if(h == h->leader) {
		safe_fprintf(fp_h,
			"\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n");
		if(fwd->length) safe_fprintf(fp_h,
			"\n/* Forward declarations */\n%s", fwd->buffer);
		safe_fprintf(fp_h, "\n/*\n * The types of these headers use "
			"each other:\n%s */\n%s\n/* Implementation */\n%s"
			"\n#ifdef __cplusplus\n}\n#endif\n",
			names->buffer, h->types->buffer, funcs->buffer);
	}
	abuf_free(inc);
	abuf_free(names);
	abuf_free(fwd);
	abuf_free(funcs);
	return 1;
}

static int
asn1c_save_streams(arg_t *arg, asn1c_dep_chainset *deps, const char *destdir,
                   int optc, char **argv) {
    asn1p_expr_t *expr = arg->expr;
	compiler_streams_t *cs = expr->data;
	out_chunk_t *ot;
	FILE *fp_c, *fp_h;
	char *tmpname_c, *tmpname_h;
	char name_buf[FILENAME_MAX];
	const char *header_id;
	const char *c_retained = "";
	const char *h_retained = "";
	char *filename;

	if(cs == NULL) {
		safe_fprintf(stderr, "Cannot compile %s at line %d\n",
			expr->Identifier, expr->_lineno);
		return -1;
	}

	
	filename = strdup(asn1c_make_identifier(AMI_MASK_ONLY_SPACES | AMI_USE_PREFIX,
						expr, (char*)0));
	
	fp_c = asn1c_open_file(destdir, filename, ".c", &tmpname_c);
    if(fp_c == NULL) {
        return -1;
    }
    fp_h = asn1c_open_file(destdir, filename, ".h", &tmpname_h);
    if(fp_h == NULL) {
        unlink(tmpname_c);
        free(tmpname_c);
        fclose(fp_c);
        return -1;
    }

	generate_preamble(arg, fp_c, optc, argv);
	generate_preamble(arg, fp_h, optc, argv);

	header_id = asn1c_make_identifier(AMI_USE_PREFIX, expr, NULL);
	safe_fprintf(fp_h,
		"#ifndef\t_%s_H_\n"
		"#define\t_%s_H_\n"
		"\n", header_id, header_id);

	safe_fprintf(fp_h, "\n");
	HINCLUDE("asn_application.h");

#define	SAVE_STREAM(fp, idx, msg, actdep)	do {			\
	if(TQ_FIRST(&(cs->destination[idx].chunks)) && *msg)		\
		safe_fprintf(fp, "\n/* %s */\n", msg);			\
	TQ_FOR(ot, &(cs->destination[idx].chunks), next) {		\
		if(actdep) asn1c_activate_dependency(deps, ot->buf, header_id);	\
		safe_fwrite(ot->buf, ot->len, 1, fp);			\
	}								\
} while(0)

	if(!hdr_save_in_set(expr, fp_h, deps, header_id)) {
	SAVE_STREAM(fp_h, OT_INCLUDES,	"Including external dependencies", 1);

	safe_fprintf(fp_h, "\n#ifdef __cplusplus\nextern \"C\" {\n#endif\n");
	SAVE_STREAM(fp_h, OT_DEPS,	"Dependencies", 0);
	SAVE_STREAM(fp_h, OT_FWD_DECLS,	"Forward declarations", 0);
	SAVE_STREAM(fp_h, OT_FWD_DEFS,	"Forward definitions", 0);
	SAVE_STREAM(fp_h, OT_TYPE_DECLS, filename, 0);
	SAVE_STREAM(fp_h, OT_FUNC_DECLS,"Implementation", 0);
	safe_fprintf(fp_h, "\n#ifdef __cplusplus\n}\n#endif\n");
	}

	if(!(arg->flags & A1C_NO_INCLUDE_DEPS))
	SAVE_STREAM(fp_h, OT_POST_INCLUDE, "Referred external types", 1);

	safe_fprintf(fp_h, "\n#endif\t/* _%s_H_ */\n", header_id);

	HINCLUDE("asn_internal.h");
	safe_fprintf(fp_c, "#include \"%s.h\"\n\n", filename);
	if(arg->flags & A1C_NO_INCLUDE_DEPS)
		SAVE_STREAM(fp_c, OT_POST_INCLUDE, "", 1);
	TQ_FOR(ot, &(cs->destination[OT_IOC_TABLES].chunks), next)
		safe_fwrite(ot->buf, ot->len, 1, fp_c);
	TQ_FOR(ot, &(cs->destination[OT_CTABLES].chunks), next)
		safe_fwrite(ot->buf, ot->len, 1, fp_c);
	TQ_FOR(ot, &(cs->destination[OT_CODE].chunks), next)
		safe_fwrite(ot->buf, ot->len, 1, fp_c);
	TQ_FOR(ot, &(cs->destination[OT_CTDEFS].chunks), next)
		safe_fwrite(ot->buf, ot->len, 1, fp_c);
	TQ_FOR(ot, &(cs->destination[OT_STAT_DEFS].chunks), next)
		safe_fwrite(ot->buf, ot->len, 1, fp_c);

	assert(OT_MAX == 13);	/* Protection from reckless changes */

	fclose(fp_c);
	fclose(fp_h);

    int ret = snprintf(name_buf, sizeof(name_buf), "%s%s.c", destdir, filename);
    assert(ret > 0 && ret < (ssize_t)sizeof(name_buf));

	if(identical_files(name_buf, tmpname_c)) {
		c_retained = " (contents unchanged)";
		unlink(tmpname_c);
	} else {
		if(asn1c_txn_before_write(name_buf)
		|| rename(tmpname_c, name_buf)) {
			unlink(tmpname_c);
			unlink(tmpname_h);
			perror(tmpname_c);
			free(tmpname_c);
			free(tmpname_h);
			return -1;
		}
	}

	sprintf(name_buf, "%s%s.h", destdir, filename);
	if(identical_files(name_buf, tmpname_h)) {
		h_retained = " (contents unchanged)";
		unlink(tmpname_h);
	} else {
		if(asn1c_txn_before_write(name_buf)
		|| rename(tmpname_h, name_buf)) {
			unlink(tmpname_h);
			perror(tmpname_h);
			free(tmpname_c);
			free(tmpname_h);
			return -1;
		}
	}

	free(tmpname_c);
	free(tmpname_h);

	written_add(filename, ".c", expr);
	written_add(filename, ".h", expr);

	safe_fprintf(stderr, "Compiled %s%s.c%s\n",
		destdir, filename, c_retained);
	safe_fprintf(stderr, "Compiled %s%s.h%s\n",
		destdir, filename, h_retained);
	free(filename);
	return 0;
}

static int
generate_preamble(arg_t *arg, FILE *fp, int optc, char **argv) {
	safe_fprintf(fp,
	"/*\n"
	" * Generated by asn1c-" VERSION " (http://lionet.info/asn1c)\n"
	" * From ASN.1 module \"%s\"\n"
	" * \tfound in \"%s\"\n",
		arg->expr->module->ModuleName,
		arg->expr->module->source_file_name);
	if(optc > 1) {
		int i;
		safe_fprintf(fp, " * \t`asn1c ");
		for(i = 1; i < optc; i++)
			safe_fprintf(fp, "%s%s", i>1?" ":"", argv[i]);
		safe_fprintf(fp, "`\n");
	}
	safe_fprintf(fp, " */\n\n");
	return 0;
}

static int
identical_files(const char *fname1, const char *fname2) {
	char buf[2][4096];
	FILE *fp1, *fp2;
	size_t olen, nlen;
	int retval = 1;	/* Files are identical */

#ifndef	_WIN32
	struct stat sb;

	if(lstat(fname1, &sb) || !S_ISREG(sb.st_mode)
	|| lstat(fname2, &sb) || !S_ISREG(sb.st_mode)) {
		return 0;	/* Files are not identical */
	}
#endif

	fp1 = fopen(fname1, "rb");
	if(!fp1) { return 0; }
	fp2 = fopen(fname2, "rb");
	if(!fp2) { fclose(fp1); return 0; }

	while((olen = fread(buf[0], 1, sizeof(buf[0]), fp1))) {
		nlen = fread(buf[1], 1, olen, fp2);
		if(nlen != olen || memcmp(buf[0], buf[1], nlen)) {
			retval = 0;
			break;
		}
	}
	nlen = fread(buf[1], 1, 1, fp2);
	if(nlen) retval = 0;

	fclose(fp1);
	fclose(fp2);
	return retval;
}

/*
 * Copy file for real.
 */
static int
real_copy(const char *src, const char *dst) {
	unsigned char buf[4096];
	char *tmpname;
	FILE *fpsrc, *fpdst;
	size_t len;
	int retval = 0;

	if(identical_files(src, dst))
		return retval;	/* Success, no need to copy for real. */

	fpsrc = fopen(src, "rb");
	if(!fpsrc) { errno = EIO; return -1; }
	fpdst = asn1c_open_file(NULL, dst, "", &tmpname);
	if(!fpdst) { fclose(fpsrc); errno = EIO; return -1; }

	while(!feof(fpsrc)) {
		len = fread(buf, 1, sizeof(buf), fpsrc);
		if(safe_fwrite(buf, 1, len, fpdst) != len) {
			perror(tmpname);
			errno = EIO;
			retval = -1;
			break;
		}
	}
	fclose(fpsrc);
	fclose(fpdst);

	/* Check if copied correctly, and rename into a permanent name */
	if(retval) {
		unlink(tmpname);
	} else if(asn1c_txn_before_write(dst) || rename(tmpname, dst)) {
		unlink(tmpname);
		perror(tmpname);
		retval = -1;
	}
	free(tmpname);
	return retval;
}

/* symlink(2), recorded in the undo journal when it created the link. */
static int
txn_symlink(const char *target, const char *linkpath) {
	if(symlink(target, linkpath) != 0)
		return -1;
	asn1c_txn_created(linkpath);
	return 0;
}

static int
asn1c_copy_over(arg_t *arg, const char *destdir, const char *path,
                const char *msg) {
#ifdef	_WIN32
	int use_real_copy = 1;
#else
	int use_real_copy = !(arg->flags & A1C_LINK_SKELETONS);
#endif

	const char *fname = a1c_basename(path, destdir);
	int failed = !fname;
	if(fname) {
		failed = use_real_copy ? real_copy(path, fname)
				       : txn_symlink(path, fname);
		if(failed && !use_real_copy && errno != EEXIST
		   && errno != ENOENT) {
			/* No symbolic links here (no support, or no privilege
			 * to make them): copy the skeleton instead. */
			use_real_copy = 1;
			failed = real_copy(path, fname);
		}
	}
	if(fname && (!failed || errno == EEXIST)) {
		const char *slash = strrchr(fname, '/');
		int saved_errno = errno;	/* for the report below */
		written_add(slash ? slash + 1 : fname, "", NULL);
		errno = saved_errno;
	}
	if(failed) {
		if(errno == EEXIST) {
			struct stat sb1, sb2;
			if(stat(path, &sb1) == 0
			&& stat(fname, &sb2) == 0
			&& sb1.st_dev == sb2.st_dev
			&& sb1.st_ino == sb2.st_ino) {
				/*
				 * Nothing to do.
				 */
				safe_fprintf(stderr,
					"File %s is already here as %s\n",
					path, fname);
				return 1;
			} else {
				safe_fprintf(stderr,
					"Retaining local %s (%s suggested)\n",
					fname, path);
				return 1;
			}
		} else if(errno == ENOENT) {
			/* Ignore this */
			return 0;
		} else {
			safe_fprintf(stderr, "%s %s -> %s failed: %s\n",
				use_real_copy ? "Copy" : "Symlink",
				path, fname, strerror(errno));
			return -1;
		}
	}

    const int has_msg = msg && *msg;
    safe_fprintf(stderr, "%s %s\t-> %s%s%s\n",
                 use_real_copy ? "Copied" : "Symlinked", path, fname,
                 has_msg ? " " : "", has_msg ? msg : "");

    return 1;
}


static int
generate_pdu_collection_file(arg_t *arg, const char *destdir) {
    abuf *buf = generate_pdu_collection(arg);
    assert(buf);

    FILE *fp = asn1c_open_file(destdir, "pdu_collection", ".c", 0);
	if(fp == NULL) {
		perror("pdu_collection.c");
		return -1;
	}
    safe_fwrite(buf->buffer, buf->length, 1, fp);
    fclose(fp);
    written_add("pdu_collection", ".c", NULL);

	safe_fprintf(stderr, "Generated pdu_collection.c\n");
    return 0;
}

static abuf *
generate_pdu_collection(arg_t *arg) {
	asn1p_module_t *mod;
    abuf *buf = abuf_new();

    abuf_printf(buf, "/*\n * Generated by asn1c-" VERSION
                     " (http://lionet.info/asn1c)\n */\n\n");
    abuf_printf(buf,
                "struct asn_TYPE_descriptor_s;\t"
                "/* Forward declaration */\n\n");


    TQ_FOR(mod, &(arg->asn->modules), mod_next) {
        TQ_FOR(arg->expr, &(mod->members), next) {
            if(include_type_to_pdu_collection(arg) == TI_NOT_INCLUDED) continue;
            abuf_printf(buf,
                        "extern struct asn_TYPE_descriptor_s "
                        "asn_DEF_%s;\n",
                        asn1c_make_identifier(AMI_USE_PREFIX, arg->expr, NULL));
        }
    }

    abuf_printf(buf, "\n\n");
	abuf_printf(buf, "struct asn_TYPE_descriptor_s *asn_pdu_collection[] = {\n");
    TQ_FOR(mod, &(arg->asn->modules), mod_next) {
        int mod_printed = 0;
        TQ_FOR(arg->expr, &(mod->members), next) {
            switch(include_type_to_pdu_collection(arg)) {
            case TI_NOT_INCLUDED:
                continue;
            case TI_INCLUDED_FROM_BULK:
                /* Increment */
                asn1c__pdu_type_lookup(arg->expr->Identifier);
                break;
            case TI_INCLUDED_FROM_CMDLINE:
                break;
            }
            if(!mod_printed++) {
                abuf_printf(buf, "\t/* From module %s in %s */\n",
                             arg->expr->module->ModuleName,
                             arg->expr->module->source_file_name);
            }
            abuf_printf(buf, "\t&asn_DEF_%s,\t\n",
                         asn1c_make_identifier(AMI_USE_PREFIX, arg->expr, NULL));
        }
    }

    abuf_printf(buf, "\t0\n};\n\n");

    if(pdu_collection_has_unused_types(arg)) {
        abuf_free(buf);
        return NULL;
    }

	return buf;
}

static struct PDUType {
	char *typename;
	int used;
} *pduType;
static size_t pduTypes;

static const char *
generate_pdu_C_definition(void) {
    const char *src;
    char *def;
	char *dst;
    if(pduTypes == 0) return "";
    def = malloc(strlen(pduType[0].typename) + 20);
    assert(def);
    strcpy(def, "-DPDU=");
	for(src = pduType[0].typename, dst = def + 6; *src; src++, dst++) {
        if((*dst = *src) == '-') {
            *dst = '_';
        }
    }
    *dst++ = ' ';
    *dst = 0;
    return def;
}

void
asn1c__add_pdu_type(const char *ctypename) {
	char *typename = strdup(ctypename);
	assert(typename && *typename);

	pduType = realloc(pduType, sizeof(pduType[0]) * (pduTypes + 1));
	assert(pduType);
	pduType[pduTypes].used = 0;
	pduType[pduTypes].typename = typename;
	pduTypes++;
}

static void
asn1c__cleanup_pdu_type() {
    for(size_t i = 0; i < pduTypes; i++) {
        free(pduType[i].typename);
    }
    free(pduType);
	pduType = NULL;
    pduTypes = 0;
}

static int
asn1c__pdu_type_lookup(const char *typename) {
    for(size_t i = 0; i < pduTypes; i++) {
        struct PDUType *pt = &pduType[i];
        if(strcmp(pt->typename, typename) == 0) {
            pt->used++;
            return 1;
        }
    }
    return 0;
}

static int
need_to_generate_pdu_collection(arg_t *arg) {
    /* If -pdu=all or -pdu=auto are given, we need to generate one. */
	if(arg->flags & (A1C_PDU_ALL|A1C_PDU_AUTO))
		return 1;

    /*
     * If no -pdu=... flags were given, need to do it, too,
     * effectively producing -pdu=auto.
     */
    if(!(arg->flags & (A1C_PDU_ALL | A1C_PDU_AUTO | A1C_PDU_TYPE))) return 1;

    if(arg->flags & A1C_PDU_TYPE) {
        return (pduTypes > 1) ? 1 : 0;
    }
	return 0;
}

static int
pdu_collection_has_unused_types(arg_t *arg) {
    int ret = 0;

    for(size_t i = 0; i < pduTypes; i++) {
        struct PDUType *pt = &pduType[i];
        if(!pt->used) {
            FATAL("Unknown ASN.1 type specified in -pdu=%s", pt->typename);
            ret = -1;
        }
    }

    return ret;
}

static enum include_type_result
include_type_to_pdu_collection(arg_t *arg) {
    if(!asn1_lang_map[arg->expr->meta_type][arg->expr->expr_type].type_cb ||
        (arg->expr->meta_type == AMT_VALUE)
        || (arg->expr->_mark & TM_STD_UNUSED)
        || asn1f_is_class_assignment(arg->expr))
        return 0;

    /* Parameterized types can't serve as PDU's without instantiation. */
    if(arg->expr->lhs_params) {
        return 0;
    }

    if((arg->flags & A1C_PDU_ALL)
       /* -pdu=auto */
       || ((arg->flags & A1C_PDU_AUTO) && !arg->expr->_type_referenced)
       /* No -pdu=... whatsoever, act as if -pdu=auto */
       || (!(arg->flags & (A1C_PDU_ALL | A1C_PDU_AUTO | A1C_PDU_TYPE))
           && !arg->expr->_type_referenced)
       || asn1c__pdu_type_lookup(arg->expr->Identifier)) {
        return 1;
    }

    return 0;
}

/*
 * asn_constant.h makes a macro of the name of every INTEGER value. A macro
 * takes the place of every identifier of that spelling in the headers which
 * a file includes after it (a member `m`, a parameter `n` of a function of
 * the runtime). A value of such a name is an enumeration constant, which
 * leaves members, tags and labels alone and is shadowed by a parameter or a
 * local; `static const` if it does not fit an int. Only where a declaration
 * cannot have the name it gets another one.
 */

/* What a name is in the headers */
#define NAME_INNER 1    /* a member, parameter, local, tag or label only */
#define NAME_TAKEN 2    /* a keyword, a macro or a name of file scope */

/* C and C++ keywords; macros of the standard headers the runtime includes */
static const char *const taken_names[] = {
    "auto", "break", "case", "char", "const", "continue", "default",
    "defined", "do", "double", "else", "enum", "extern", "float", "for",
    "goto", "if", "inline", "int", "long", "register", "restrict", "return",
    "short", "signed", "sizeof", "static", "struct", "switch", "typedef",
    "union", "unsigned", "void", "volatile", "while",
    "alloca", "assert", "errno", "fpclassify", "htonl", "htons", "isfinite",
    "isgreater", "isgreaterequal", "isinf", "isless", "islessequal",
    "islessgreater", "isnan", "isnormal", "isunordered", "math_errhandling",
    "ntohl", "ntohs", "offsetof", "setjmp", "signbit", "stderr", "stdin",
    "stdout", "va_arg", "va_copy", "va_end", "va_start",
    /* predefined by GNU compilers */
    "i386", "linux", "unix",
    /* C++ keywords which C does not have */
    "alignas", "alignof", "and", "and_eq", "asm", "bitand", "bitor", "bool",
    "catch", "char16_t", "char32_t", "char8_t", "class", "co_await",
    "co_return", "co_yield", "compl", "concept", "const_cast", "consteval",
    "constexpr", "constinit", "decltype", "delete", "dynamic_cast",
    "explicit", "export", "false", "friend", "mutable", "namespace", "new",
    "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq",
    "private", "protected", "public", "reinterpret_cast", "requires",
    "static_assert", "static_cast", "template", "this", "thread_local",
    "throw", "true", "try", "typeid", "typename", "using", "virtual",
    "wchar_t", "xor", "xor_eq", 0
};

/*
 * Functions and objects of the C library which those headers declare: no
 * constant can be declared under such a name, a macro can have it.
 */
static const char *const library_names =
    " abort abs acos acosh asctime asin asinh atan atan2 atanh atexit atof"
    " atoi atol atoll bsearch bcmp bcopy bzero calloc cbrt ceil clearerr"
    " clock copysign cos cosh ctermid ctime daylight difftime div dprintf"
    " erf erfc exit exp exp2 expm1 fabs fclose fdim fdopen feof ferror"
    " fflush ffs fgetc fgetpos fgets fileno finite floor fma fmax fmemopen"
    " fmin fmod fopen fprintf fputc fputs fread free freopen frexp fscanf"
    " fseek fseeko fsetpos ftell ftello fwrite gamma getc getchar getdelim"
    " getenv getline getsubopt gets gmtime hypot ilogb imaxabs imaxdiv"
    " index isinff j0 j1 jn labs ldexp ldiv lgamma llabs lldiv llrint"
    " llround localeconv localtime log log10 log1p log2 logb longjmp lrint"
    " lround malloc mblen mbstowcs mbtowc memccpy memchr memcmp memcpy"
    " memmove memset mkdtemp mkstemp mktemp mktime modf nan nanosleep"
    " nearbyint nextafter nexttoward open_memstream pclose perror popen pow"
    " printf putc putchar putenv puts qsort raise rand random realloc"
    " realpath remainder remove remquo rename rewind rindex rint round"
    " scalbln scalbn scanf select setbuf setenv setvbuf signal signgam sin"
    " sinh snprintf sprintf sqrt srand srandom sscanf stpcpy stpncpy"
    " strcasecmp strcat strchr strcmp strcoll strcpy strcspn strdup"
    " strerror strftime strlen strncasecmp strncat strncmp strncpy strndup"
    " strnlen strpbrk strrchr strsep strsignal strspn strstr strtod strtof"
    " strtoimax strtok strtol strtold strtoll strtoul strtoull strtoumax"
    " strxfrm swab system tan tanh tempnam tgamma time timegm timelocal"
    " timezone tmpfile tmpnam trunc tzname tzset ungetc unsetenv valloc"
    " vdprintf vfprintf vfscanf vprintf vscanf vsnprintf vsprintf vsscanf"
    " wcstombs wctomb y0 y1 yn ";

static void
name_add(genhash_t *names, const char *p, size_t len, int what) {
    char *name = malloc(len + 1);
    int *flags;
    assert(name);
    memcpy(name, p, len);
    name[len] = '\0';
    flags = genhash_get(names, name);
    if(flags) {
        *flags |= what;
        free(name);
        return;
    }
    flags = malloc(sizeof(*flags));
    assert(flags);
    *flags = what;
    if(genhash_add(names, name, flags) != 0) assert(0);
}

#define IS_WORD(c) ((c) == '_' || isalnum((unsigned char)(c)))

/* The next character which is not of white space or of a comment */
static const char *
skip_space(const char *p) {
    for(;;) {
        if(isspace((unsigned char)*p) || (p[0] == '\\' && p[1] == '\n')) {
            p++;
        } else if(p[0] == '/' && p[1] == '*') {
            const char *end = strstr(p + 2, "*/");
            if(!end) return p + strlen(p);
            p = end + 2;
        } else if(p[0] == '/' && p[1] == '/') {
            p += strcspn(p, "\n");
        } else {
            return p;
        }
    }
}

/* The end of the literal which starts at p */
static const char *
skip_literal(const char *p) {
    char quote = *p++;
    while(*p && *p != quote && *p != '\n')
        p += (*p == '\\' && p[1]) ? 2 : 1;
    return *p == quote ? p + 1 : p;
}

static int
word_is(const char *word, size_t len, const char *what) {
    return strlen(what) == len && !strncmp(word, what, len);
}

/*
 * The names of one preprocessor line (continuation lines are joined, the
 * comments are gone): macros and what conditions ask for are taken; the
 * parameters of a macro are not names; what a body calls is taken.
 */
static void
names_of_directive(genhash_t *names, const char *p) {
    const char *word, *params = NULL, *params_end = NULL;
    size_t len;
    int define, condition;

    while(*p == ' ' || *p == '\t') p++;
    for(word = p; IS_WORD(*p); p++);
    len = p - word;
    define = word_is(word, len, "define");
    condition = word_is(word, len, "if") || word_is(word, len, "ifdef")
                || word_is(word, len, "ifndef") || word_is(word, len, "elif")
                || word_is(word, len, "undef");
    if(!define && !condition) return;
    if(define) {
        while(*p == ' ' || *p == '\t') p++;
        for(word = p; IS_WORD(*p); p++);
        name_add(names, word, p - word, NAME_TAKEN);
        if(*p == '(') {
            params = p;
            p += strcspn(p, ")");
            params_end = p;
        }
    }
    while(*p) {
        if(*p == '"' || *p == '\'') {
            p = skip_literal(p);
        } else if(IS_WORD(*p)) {
            for(word = p; IS_WORD(*p); p++);
            len = p - word;
            if(isdigit((unsigned char)*word)) continue;
            if(params) {
                const char *q;
                for(q = params; q < params_end; q++)
                    if(!IS_WORD(q[0]) && !strncmp(q + 1, word, len)
                       && !IS_WORD(q[1 + len]))
                        break;
                if(q < params_end) continue;
            }
            name_add(names, word, len,
                     (condition || *skip_space(p) == '(')
                         ? NAME_TAKEN : NAME_INNER);
        } else {
            p++;
        }
    }
}

/* The preprocessor line at p as one line without comments; returns its end */
static const char *
directive(genhash_t *names, const char *p) {
    abuf *line = abuf_new();

    while(*p && *p != '\n') {
        if(p[0] == '\\' && p[1] == '\n') {
            p += 2;
            abuf_add_bytes(line, " ", 1);
        } else if(p[0] == '/' && p[1] == '*') {
            const char *end = strstr(p + 2, "*/");
            p = end ? end + 2 : p + strlen(p);
            abuf_add_bytes(line, " ", 1);
        } else if(p[0] == '/' && p[1] == '/') {
            p += strcspn(p, "\n");
        } else if(*p == '"' || *p == '\'') {
            const char *end = skip_literal(p);
            abuf_add_bytes(line, p, end - p);
            p = end;
        } else {
            abuf_add_bytes(line, p++, 1);
        }
    }
    if(line->length) names_of_directive(names, line->buffer);
    abuf_free(line);
    return p;
}

/*
 * The identifiers of C text, each with what it is. File scope is where no
 * brace but those of `enum` and of extern "C", and no parenthesis, is open.
 */
static void
names_of_text(genhash_t *names, const char *p) {
    char stack[256];        /* 'e' enum, 'x' extern "C", 'b' any other */
    size_t open = 0;
    int braces = 0, parens = 0;
    int line_start = 1;
    int enum_head = 0, tag_next = 0, linkage = 0;
    char last = 0, before_last = 0;     /* the punctuation before a word */

    for(;;) {
        if(*p == '\n') {
            line_start = 1;
            p++;
        } else if(isspace((unsigned char)*p)) {
            p++;
        } else if(p[0] == '/' && (p[1] == '*' || p[1] == '/')) {
            p = skip_space(p);
        } else if(!*p) {
            return;
        } else if(*p == '#' && line_start) {
            p = directive(names, p + 1);
        } else if(*p == '"' || *p == '\'') {
            p = skip_literal(p);
            linkage = (linkage == 1) ? 2 : 0;
            line_start = 0;
        } else if(IS_WORD(*p)) {
            const char *word = p;
            size_t len;
            int what = NAME_INNER;
            char next;
            while(IS_WORD(*p)) p++;
            len = p - word;
            line_start = 0;
            if(isdigit((unsigned char)*word)) {
                before_last = last;
                last = '0';
                continue;
            }
            next = *skip_space(p);
            if(next == '('
               || (open && stack[open - 1] == 'e')
               || (!braces && !parens && !tag_next)
               || (!braces && parens == 1 && next == ')'
                   && (last == '(' || (last == '*' && before_last == '('))))
                what = NAME_TAKEN;
            /* a type, also of a header of the C library */
            if(len > 2 && !strncmp(word + len - 2, "_t", 2))
                what = NAME_TAKEN;
            name_add(names, word, len, what);
            tag_next = word_is(word, len, "struct")
                       || word_is(word, len, "union")
                       || word_is(word, len, "enum");
            if(word_is(word, len, "enum")) enum_head = 1;
            linkage = word_is(word, len, "extern") ? 1 : 0;
            before_last = last;
            last = 'a';
        } else {
            if(*p == '{') {
                char kind = linkage == 2 ? 'x' : enum_head ? 'e' : 'b';
                if(open < sizeof(stack)) stack[open++] = kind;
                if(kind == 'b') braces++;
                enum_head = 0;
            } else if(*p == '}') {
                if(open && stack[--open] == 'b') braces--;
            } else if(*p == '(') {
                parens++;
                enum_head = 0;
            } else if(*p == ')') {
                if(parens) parens--;
                enum_head = 0;
            } else if(*p == ';' || *p == '*' || *p == '=' || *p == ',') {
                enum_head = 0;
            }
            tag_next = 0;
            linkage = 0;
            before_last = last;
            last = *p++;
            line_start = 0;
        }
    }
}

static void
names_of_file(genhash_t *names, const char *datadir, const char *file) {
    size_t size = strlen(datadir) + strlen(file) + 2;
    char *path = malloc(size);
    abuf *text = abuf_new();
    char chunk[4096];
    size_t n;
    FILE *fp;

    assert(path);
    snprintf(path, size, "%s/%s", datadir, file);
    fp = fopen(path, "rb");
    if(fp) {
        while((n = fread(chunk, 1, sizeof(chunk), fp)) > 0)
            abuf_add_bytes(text, chunk, n);
        fclose(fp);
        names_of_text(names, text->buffer);
    }
    abuf_free(text);
    free(path);
}

/*
 * The identifiers of the generated headers and of the headers of the runtime
 * which they use. `deps` is NULL when no code is generated.
 */
static genhash_t *
names_of_headers(arg_t *arg, const asn1c_dep_chainset *deps,
                 const char *datadir) {
    static const int streams[] = {OT_INCLUDES, OT_DEPS, OT_FWD_DECLS,
                                  OT_FWD_DEFS, OT_TYPE_DECLS,
                                  OT_FUNC_DECLS, OT_POST_INCLUDE};
    genhash_t *names = genhash_new(cmpf_string, hashf_string, free, free);
    asn1p_module_t *mod;
    asn1p_expr_t *expr;
    size_t i;

    assert(names);
    for(i = 0; taken_names[i]; i++)
        name_add(names, taken_names[i], strlen(taken_names[i]), NAME_TAKEN);
    if(!deps) return names;

    TQ_FOR(mod, &(arg->asn->modules), mod_next)
    TQ_FOR(expr, &(mod->members), next) {
        compiler_streams_t *cs = expr->data;
        if(!has_type_output(expr) || !cs) continue;
        for(i = 0; i < sizeof(streams) / sizeof(streams[0]); i++) {
            out_chunk_t *ot;
            /* a comment or a declaration may be split between chunks */
            abuf *text = abuf_new();
            TQ_FOR(ot, &(cs->destination[streams[i]].chunks), next) {
                if(streams[i] == OT_INCLUDES || streams[i] == OT_POST_INCLUDE)
                    asn1c_activate_dependency(
                        (asn1c_dep_chainset *)(uintptr_t)deps, ot->buf,
                        "asn_constant");
                abuf_add_bytes(text, ot->buf, ot->len);
            }
            if(text->length) names_of_text(names, text->buffer);
            abuf_free(text);
        }
    }

    {
        asn1c_dep_chain *list = asn1c_deps_flatten(deps, ~FDEP_CONVERTER);
        if(list && datadir) {
            for(i = 0; i < list->deps_count; i++) {
                const char *file = list->deps[i]->filename;
                size_t len = strlen(file);
                if(len > 2 && !strcmp(file + len - 2, ".h"))
                    names_of_file(names, datadir, file);
            }
        }
        if(list) asn1c_dep_chain_free(list);
    }

    return names;
}

/*
 * Whether there is a number to write: the body of a parameterized value
 * assignment may be a reference (X.683 8.1), which is none.
 */
static int
is_integer_constant(const asn1p_expr_t *expr) {
    return expr->meta_type == AMT_VALUE
           && expr->expr_type == ASN_BASIC_INTEGER
           && expr->value && expr->value->type == ATV_INTEGER;
}

/* How the constant of a value is written */
enum constant_kind { CK_MACRO, CK_ENUM, CK_SIGNED, CK_UNSIGNED };

static int
is_library_name(const char *name) {
    size_t size = strlen(name) + 3;
    char *word = malloc(size);
    int found;
    assert(word);
    snprintf(word, size, " %s ", name);
    found = strstr(library_names, word) != NULL;
    free(word);
    return found;
}

/*
 * The name (to be freed) and the kind of the constant of the value
 * arg->expr. A name which the headers do not use stays a macro.
 */
static char *
constant_name_quiet(arg_t *arg, genhash_t *names, enum constant_kind *kind) {
    asn1c_integer_t v = arg->expr->value->value.v_integer;
    char *name = strdup(asn1c_make_identifier(AMI_USE_PREFIX, arg->expr, 0));
    size_t len;
    int *flags;

    assert(name);
    len = strlen(name);
    *kind = CK_MACRO;
    flags = genhash_get(names, name);
    if(!flags) return name;

    if(!(*flags & NAME_TAKEN) && !is_library_name(name)) {
        if(v >= -2147483647 - 1 && v <= 2147483647) {
            *kind = CK_ENUM;
            return name;
        }
        if(v >= (asn1c_integer_t)(-9223372036854775807LL - 1)
           && v <= (asn1c_integer_t)9223372036854775807LL) {
            *kind = CK_SIGNED;
            return name;
        }
        if(v >= 0 && v <= (asn1c_integer_t)18446744073709551615ULL) {
            *kind = CK_UNSIGNED;
            return name;
        }
    }

    do {
        char *longer = realloc(name, len + 2);
        assert(longer);
        name = longer;
        name[len++] = '_';
        name[len] = '\0';
    } while(genhash_get(names, name));
    return name;
}

/* The same, with a WARNING where the value gets another name */
static char *
constant_name(arg_t *arg, genhash_t *names, enum constant_kind *kind) {
    char *name = constant_name_quiet(arg, names, kind);

    if(strcmp(name, asn1c_make_identifier(AMI_USE_PREFIX, arg->expr, 0)))
        WARNING("Value \"%s\" at line %d of module %s: its constant in "
                "asn_constant.h is %s, no constant can have the name it had "
                "(a keyword, a macro or a name declared at file scope)",
                arg->expr->Identifier, arg->expr->_lineno,
                arg->expr->module->ModuleName, name);
    return name;
}

/* Is v beyond the 64 bits of every C integer constant? */
static int
beyond_c_constant(asn1c_integer_t v) {
    return v < (asn1c_integer_t)(-9223372036854775807LL - 1)
           || v > (asn1c_integer_t)18446744073709551615ULL;
}

static abuf *
generate_constant_collection(arg_t *arg, const asn1c_dep_chainset *deps,
                             const char *datadir) {
    genhash_t *names = NULL;
    asn1p_module_t *mod;
    abuf *buf = abuf_new();
    int empty_file = 1;

    abuf_printf(buf, "/*\n * Generated by asn1c-" VERSION
                     " (http://lionet.info/asn1c)\n */\n\n");
    abuf_printf(buf, "#ifndef _%sASN_CONSTANT_H\n#define _%sASN_CONSTANT_H\n\n", asn1c_prefix(), asn1c_prefix());

    /* A value beyond 32 bits is written with INT64_C()/UINT64_C(). */
    {
        int need_stdint = 0;
        TQ_FOR(mod, &(arg->asn->modules), mod_next) {
            TQ_FOR(arg->expr, &(mod->members), next) {
                if(is_integer_constant(arg->expr)) {
                    const char *lit = asn1p_c_literal(
                        arg->expr->value->value.v_integer);
                    asn1c_integer_t v = arg->expr->value->value.v_integer;
                    if(beyond_c_constant(v))
                        continue; /* written as a string */
                    if(lit && strstr(lit, "INT64_C("))
                        need_stdint = 1;
                    /* int64_t and uint64_t of a `static const` */
                    if(v < -2147483647 - 1 || v > 2147483647) {
                        enum constant_kind kind;
                        char *name;
                        if(!names)
                            names = names_of_headers(arg, deps, datadir);
                        name = constant_name_quiet(arg, names, &kind);
                        if(kind == CK_SIGNED || kind == CK_UNSIGNED)
                            need_stdint = 1;
                        free(name);
                    }
                }
            }
        }
        if(need_stdint)
            abuf_printf(buf, "#include <stdint.h>\t/* For INT64_C */\n\n");
    }

    abuf_printf(buf, "#ifdef __cplusplus\nextern \"C\" {\n#endif\n\n");

    TQ_FOR(mod, &(arg->asn->modules), mod_next) {
        TQ_FOR(arg->expr, &(mod->members), next) {
            if(arg->expr->meta_type != AMT_VALUE)
                continue;

            if(is_integer_constant(arg->expr)) {
                char *name;
                enum constant_kind kind;
                asn1c_integer_t v = arg->expr->value->value.v_integer;
                const char *lit = asn1p_c_literal(v);
                if(!names) names = names_of_headers(arg, deps, datadir);
                name = constant_name(arg, names, &kind);
                if(beyond_c_constant(v)) {
                    /* a plain INTEGER is asn_int_t without -fwide-types;
                     * the kind of such a value is always CK_MACRO */
                    char text[256];
                    asn1c_value_string_literal(
                        arg, arg->expr,
                        (arg->flags & A1C_USE_WIDE_TYPES) ? NULL : "asn_int_t",
                        text, sizeof(text));
                    abuf_printf(buf, "#define %s %s\n", name, text);
                } else switch(kind) {
                case CK_MACRO:
                    abuf_printf(buf, "#define %s (%s)\n", name, lit);
                    break;
                case CK_ENUM:
                    if(v == -2147483647 - 1)
                        lit = "-2147483647 - 1";
                    abuf_printf(buf, "enum { %s = %s };\n", name, lit);
                    break;
                case CK_SIGNED:
                case CK_UNSIGNED:
                    abuf_printf(buf, "static const %s %s = %s;\n",
                                kind == CK_SIGNED ? "int64_t" : "uint64_t",
                                name, lit);
                    break;
                }
                free(name);
                empty_file = 0;
            }
        }
    }

    abuf_printf(buf, "\n\n#ifdef __cplusplus\n}\n#endif\n\n#endif /* _%sASN_CONSTANT_H */\n", asn1c_prefix());
    if(names) genhash_destroy(names);

    if(empty_file) {
        abuf_free(buf);
        return 0;
    }
    return buf;
}

static int
generate_constant_file(arg_t *arg, const asn1c_dep_chainset *deps,
                       const char *datadir, const char *destdir) {
    abuf *buf = generate_constant_collection(arg, deps, datadir);
    char *filename;
    int filename_len;

    if(!buf) return 0;

    filename_len = strlen(asn1c_prefix()) + strlen("asn_constant");
    filename = calloc(filename_len + 1, 1);
    snprintf(filename, filename_len + 1, "%sasn_constant", asn1c_prefix());

    if(arg->flags & A1C_PRINT_COMPILED) {
        printf("\n/*** <<< asn_constant.h >>> ***/\n\n");
        safe_fwrite(buf->buffer, buf->length, 1, stdout);
    } else {

        FILE *fp = asn1c_open_file(destdir, filename, ".h", 0);
        if(fp == NULL) {
            perror("asn_constant.h");
            return -1;
        }
        safe_fwrite(buf->buffer, buf->length, 1, fp);
        fclose(fp);
        written_add(filename, ".h", NULL);
    }
    safe_fprintf(stderr, "Generated %s.h\n", filename);
    free(filename);
    abuf_free(buf);
    return 0;
}

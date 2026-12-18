#include "asn1c_internal.h"
#include "asn1c_compat.h"
#ifndef	_WIN32
#include <dirent.h>	/* opendir(3) */
#include <sys/file.h>	/* flock(2) */
#include <signal.h>	/* kill(2) */
#else
#include <dirent.h>	/* mingw-w64 */
#include <windows.h>	/* LockFileEx */
#endif
#include <asn1_portable.h>	/* Windows stand-ins: mkstemp, rename, ... */

/* Normally file permissions are (DEFFILEMODE & ~umask(2)) */
#ifndef	DEFFILEMODE	/* Normally in <sys/stat.h> */

#ifdef	_WIN32
#define	DEFFILEMODE	(S_IREAD|S_IWRITE)
#define REASONABLE_FILE_MODE    DEFFILEMODE
#else
#define	DEFFILEMODE	(S_IRUSR|S_IWUSR|S_IRGRP|S_IWGRP|S_IROTH|S_IWOTH)
#define REASONABLE_FILE_MODE    (S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH)
#endif
#else   /* !DEFFILEMODE */
#ifdef	_WIN32
#define REASONABLE_FILE_MODE    DEFFILEMODE
#else
#define REASONABLE_FILE_MODE    (S_IRUSR|S_IWUSR|S_IRGRP|S_IROTH)
#endif
#endif

#ifdef _WIN32
/* mkstemp() is asn1_portable.h's */
#undef HAVE_MKSTEMPS
#endif

#ifdef	HAVE_MKSTEMPS
#undef	mkstemp
#define	mkstemp(foo)	mkstemps(foo, 0)
#endif

FILE *
asn1c_open_file(const char *destdir, const char *name, const char *ext,
                char **opt_tmpname) {
    char fname[PATH_MAX];
	int created = 1;
#ifndef	_WIN32
	struct stat sb;
#endif
	FILE *fp;
	int ret;
	int fd;

	/*
	 * Compute filenames.
	 */
    ret = snprintf(fname, sizeof(fname), "%s%s%s%s", destdir ? destdir : "",
                   name, ext, opt_tmpname ? ".XXXXXX" : "");
    if(ret <= 0 || ret >= (int)sizeof(fname)) {
        /* Not an assert: a long type name or -D directory is input */
        fprintf(stderr,
                "%s%s%s: file name too long: the path is longer than "
                "%d bytes, the limit of this system (shorten the type "
                "name or the -D directory)\n",
                destdir ? destdir : "", name, ext, (int)sizeof(fname) - 1);
        return NULL;
    }

    if(opt_tmpname) {
		/*
		 * Create temporary file.
		 */
		fd = mkstemp(fname);
#ifndef	_WIN32
        if(fd != -1) {
            /* fchmod() does not respect umask */
            (void)fchmod(fd, REASONABLE_FILE_MODE);
        }
#endif
	} else {
		/*
		 * Create specified file, or open the old one.
		 */
		if(asn1c_txn_before_write(fname))
			return NULL;
		fd = open(fname, O_CREAT | O_EXCL | O_WRONLY, DEFFILEMODE);
		if(fd == -1 && errno == EEXIST) {
			fd = open(fname, O_WRONLY, DEFFILEMODE);
			created = 0;
		}
	}
	if(fd == -1) {
        struct stat st;
        if(destdir && stat(destdir, &st) == -1) {
            fprintf(stderr, "%s: No such directory\n", destdir);
            return NULL;
        } else {
            perror(fname);
            return NULL;
        }
	}

#ifndef	_WIN32
	/*
	 * Check sanity.
	 */
	if(fstat(fd, &sb) || !S_ISREG(sb.st_mode)) {
		fprintf(stderr, "%s: Not a regular file\n", fname);
		if(created) unlink(fname);
		close(fd);
		return NULL;
	}

	if(ftruncate(fd, 0) == -1) {
		fprintf(stderr, "%s: ftruncate failed: %s\n",
                        fname, strerror(errno));
		if(created) unlink(fname);
        return NULL;
    }
#else
	_chsize(fd, 0);
#endif	/* _WIN32 */

	/*
	 * Convert file descriptor into file pointer.
	 */
	fp = fdopen(fd, "w");
	if(fp == NULL) {
		if(created) unlink(fname);
		close(fd);
		return NULL;
	}

	/* Return the temporary file name */
	if(opt_tmpname) {
		*opt_tmpname = strdup(fname);
		if(*opt_tmpname) {
			/* Successfull */
		} else {
			if(created) unlink(fname);
			fclose(fp);
			return NULL;
		}
	}

	return fp;
}

/*
 * Undo journal (see asn1c_compat.h).
 */
#ifdef	_WIN32
#define	lstat	stat
#endif

struct txn_ent {
	char *path;
	char *backup;	/* NULL: the file did not exist before this run */
};
static struct txn_ent *txn_ents;
static size_t txn_count;
static size_t txn_size;
static int txn_active;

void
asn1c_txn_begin(void) {
	txn_active = 1;
}

static int
txn_known(const char *path) {
	size_t i;
	for(i = 0; i < txn_count; i++)
		if(strcmp(txn_ents[i].path, path) == 0) return 1;
	return 0;
}

static int
txn_add(const char *path, char *backup) {
	if(txn_count == txn_size) {
		size_t nsize = txn_size ? 2 * txn_size : 64;
		struct txn_ent *n = realloc(txn_ents, nsize * sizeof(*n));
		if(!n) return -1;
		txn_ents = n;
		txn_size = nsize;
	}
	txn_ents[txn_count].path = strdup(path);
	if(!txn_ents[txn_count].path) return -1;
	txn_ents[txn_count].backup = backup;
	txn_count++;
	return 0;
}

/* ".<name>.asn1c-bak.<pid>.<n>" next to path (never ends in .c/.h). */
static char *
txn_backup_name(const char *path) {
	static unsigned long serial;
	const char *base = NULL;
	const char *c;
	size_t dlen;
	for(c = path; *c; c++)
		if(ASN1_IS_SEP(*c)) base = c;
	dlen = base ? (size_t)(base - path) + 1 : 0;
	size_t len = strlen(path) + 64;
	char *b = malloc(len);
	if(!b) return NULL;
	snprintf(b, len, "%.*s.%s.asn1c-bak.%ld.%lu", (int)dlen, path,
			 path + dlen, (long)getpid(), serial++);
	return b;
}

int
asn1c_txn_before_write(const char *path) {
	struct stat sb;
	char *backup;

	if(!txn_active || txn_known(path))
		return 0;
	if(lstat(path, &sb) != 0) {
		if(errno != ENOENT) {
			perror(path);
			return -1;
		}
		if(txn_add(path, NULL) == 0) return 0;
		fprintf(stderr, "%s: out of memory\n", path);
		return -1;
	}
	if(!S_ISREG(sb.st_mode)
#ifndef	_WIN32
	&& !S_ISLNK(sb.st_mode)
#endif
	)
		return 0;	/* not ours to move: the write itself fails */
	backup = txn_backup_name(path);
	if(!backup) {
		fprintf(stderr, "%s: out of memory\n", path);
		return -1;
	}
	if(rename(path, backup) != 0) {
		fprintf(stderr, "%s: cannot move aside to %s: %s\n", path, backup,
				strerror(errno));
		free(backup);
		return -1;
	}
	if(txn_add(path, backup) != 0) {
		(void)rename(backup, path);
		free(backup);
		fprintf(stderr, "%s: out of memory\n", path);
		return -1;
	}
	return 0;
}

void
asn1c_txn_created(const char *path) {
	if(txn_active && !txn_known(path) && txn_add(path, NULL) != 0)
		fprintf(stderr, "%s: out of memory (not recorded for undo)\n", path);
}

static void
txn_end(void) {
	size_t i;
	for(i = 0; i < txn_count; i++) {
		free(txn_ents[i].path);
		free(txn_ents[i].backup);
	}
	free(txn_ents);
	txn_ents = NULL;
	txn_count = txn_size = 0;
	txn_active = 0;
}

int
asn1c_txn_rollback(void) {
	int rc = 0;
	size_t i;
	for(i = txn_count; i-- > 0;) {
		struct txn_ent *e = &txn_ents[i];
		if(e->backup) {
			if(rename(e->backup, e->path) != 0) {
				fprintf(stderr, "%s: cannot restore from %s: %s\n", e->path,
						e->backup, strerror(errno));
				rc = -1;
			}
		} else if(unlink(e->path) != 0 && errno != ENOENT) {
			fprintf(stderr, "%s: cannot remove: %s\n", e->path,
					strerror(errno));
			rc = -1;
		}
	}
	txn_end();
	return rc;
}

int
asn1c_txn_commit(void) {
	int rc = 0;
	size_t i;
	for(i = 0; i < txn_count; i++) {
		struct txn_ent *e = &txn_ents[i];
		if(e->backup && unlink(e->backup) != 0) {
			fprintf(stderr, "%s: cannot remove: %s\n", e->backup,
					strerror(errno));
			rc = -1;
		}
	}
	txn_end();
	return rc;
}

/*
 * Output-directory helpers (see asn1c_compat.h).
 */
#ifdef	_WIN32
static HANDLE outdir_lock_handle = INVALID_HANDLE_VALUE;
static char *outdir_lock_path;

/*
 * At exit: drop the lock, then remove the lock file so that -Fgo leaves
 * nothing but the C output in -D. The file is deleted after its handle is
 * closed (an open file cannot be deleted here); if another run has it open
 * (waiting for or holding the lock) the deletion fails and that run, which
 * reaches this function too, removes the file.
 */
static void
outdir_lock_release(void) {
	if(outdir_lock_handle != INVALID_HANDLE_VALUE) {
		CloseHandle(outdir_lock_handle);
		outdir_lock_handle = INVALID_HANDLE_VALUE;
	}
	if(outdir_lock_path) {
		(void)DeleteFileA(outdir_lock_path);
		free(outdir_lock_path);
		outdir_lock_path = NULL;
	}
}
#endif

int
asn1c_outdir_lock(const char *destdir) {
#ifdef	_WIN32
	/*
	 * A directory cannot be locked here, so lock a small hidden file in it
	 * (LockFileEx, byte 0, exclusive). A file in -D is the same object for
	 * every process that can write -D: unlike a named mutex ("Local\" is
	 * per logon session, "Global\" is per machine, per container and open
	 * to any local user) it excludes runs of other users, services and
	 * scheduled tasks, and it does not depend on how the path is spelled.
	 * The lock is dropped when the process ends, even if killed. The file
	 * is removed at a normal exit (outdir_lock_release); after a kill it is
	 * left behind (empty; the existence of the file means nothing).
	 */
	const char *dir = destdir && *destdir ? destdir : ".";
	size_t n = strlen(dir);
	char *lk = malloc(n + 32);
	HANDLE h;
	OVERLAPPED ov;
	DWORD err = 0;

	if(!lk) {
		fprintf(stderr, "asn1c: out of memory\n");
		return -1;
	}
	snprintf(lk, n + 32, "%s%s.asn1c-outdir.lock", dir,
			 (dir[n - 1] == '/' || dir[n - 1] == '\\') ? "" : "/");
	/* not inheritable, no FILE_SHARE_DELETE: nobody removes it under us */
	h = CreateFileA(lk, GENERIC_READ | GENERIC_WRITE,
					FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_ALWAYS,
					FILE_ATTRIBUTE_HIDDEN, NULL);
	if(h == INVALID_HANDLE_VALUE) {
		fprintf(stderr, "asn1c: cannot open %s: error %lu\n", lk,
				(unsigned long)GetLastError());
		free(lk);
		return -1;
	}
	memset(&ov, 0, sizeof(ov));
	if(!LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK | LOCKFILE_FAIL_IMMEDIATELY,
				   0, 1, 0, &ov)) {
		err = GetLastError();
		if(err == ERROR_LOCK_VIOLATION) {
			fprintf(stderr, "asn1c: waiting for another asn1c run that "
					"writes %s\n", dir);
			memset(&ov, 0, sizeof(ov));
			if(LockFileEx(h, LOCKFILE_EXCLUSIVE_LOCK, 0, 1, 0, &ov))
				err = 0;
			else
				err = GetLastError();
		}
	}
	if(err) {
		fprintf(stderr, "asn1c: cannot lock %s: error %lu\n", lk,
				(unsigned long)err);
		CloseHandle(h);
		free(lk);
		return -1;
	}
	outdir_lock_handle = h;
	outdir_lock_path = lk;
	atexit(outdir_lock_release);
	return 0;	/* the handle stays open: the lock lasts until exit */
#else
	/* flock(2) on the directory itself: no lock file in -D. */
	const char *dir = destdir && *destdir ? destdir : ".";
	int fd;
	int r;
	fd = open(dir, O_RDONLY);
	if(fd < 0) {
		fprintf(stderr, "asn1c: cannot open %s: %s\n", dir,
				strerror(errno));
		return -1;
	}
	(void)fcntl(fd, F_SETFD, FD_CLOEXEC);
	if(flock(fd, LOCK_EX | LOCK_NB) != 0) {
		if(errno != EWOULDBLOCK && errno != EINTR) {
			fprintf(stderr, "asn1c: cannot lock %s: %s\n", dir,
					strerror(errno));
			close(fd);
			return -1;
		}
		fprintf(stderr, "asn1c: waiting for another asn1c run that "
				"writes %s\n", dir);
		while((r = flock(fd, LOCK_EX)) != 0 && errno == EINTR) { }
		if(r != 0) {
			fprintf(stderr, "asn1c: cannot lock %s: %s\n", dir,
					strerror(errno));
			close(fd);
			return -1;
		}
	}
	return 0;	/* fd stays open: the lock lasts until exit */
#endif
}

#ifndef	_WIN32
struct bak_ent {
	char *name;		/* directory entry: ".<orig>.asn1c-bak.<pid>.<n>" */
	char *orig;		/* <orig> */
	long pid;
	unsigned long n;
};

/* Split a backup name; 0 if it is not of the form written by txn_backup_name. */
static int
bak_parse(const char *dir, const char *dname, struct bak_ent *b) {
	static const char mark[] = ".asn1c-bak.";
	const char *p, *last = NULL, *num;
	char *end;
	long pid;
	unsigned long n;
	struct stat sb;
	size_t dl = strlen(dir), nl = strlen(dname);
	char *full;
	int ok;

	for(p = strstr(dname + 1, mark); p; p = strstr(p + 1, mark))
		last = p;
	if(dname[0] != '.' || !last || last == dname + 1)
		return 0;
	num = last + sizeof(mark) - 1;
	if(*num < '0' || *num > '9') return 0;
	pid = strtol(num, &end, 10);
	if(*end != '.' || pid <= 0 || pid > 0x7fffffffL) return 0;
	num = end + 1;
	if(*num < '0' || *num > '9') return 0;
	errno = 0;
	n = strtoul(num, &end, 10);
	if(*end || errno == ERANGE) return 0;
	full = malloc(dl + nl + 2);
	if(!full) return 0;
	snprintf(full, dl + nl + 2, "%s%s%s", dir,
			 dl && !ASN1_IS_SEP(dir[dl - 1]) ? "/" : "", dname);
	ok = lstat(full, &sb) == 0 && (S_ISREG(sb.st_mode) || S_ISLNK(sb.st_mode));
	free(full);
	if(!ok) return 0;
	b->name = strdup(dname);
	b->orig = strndup(dname + 1, (size_t)(last - dname) - 1);
	b->pid = pid;
	b->n = n;
	if(!b->name || !b->orig) {
		free(b->name);
		free(b->orig);
		return 0;
	}
	return 1;
}

static char *
bak_path(const char *dir, const char *name) {
	size_t dl = strlen(dir);
	size_t len = dl + strlen(name) + 2;
	char *f = malloc(len);
	if(f)
		snprintf(f, len, "%s%s%s", dir,
				 dl && !ASN1_IS_SEP(dir[dl - 1]) ? "/" : "", name);
	return f;
}
#endif

int
asn1c_outdir_recover(const char *destdir) {
#ifdef	_WIN32
	(void)destdir;
	return 0;
#else
	const char *dir = destdir && *destdir ? destdir : "";
	struct bak_ent *ents = NULL;
	size_t cnt = 0, size = 0, i, j;
	int restored = 0;
	int rc = 0;
	int refuse = 0;
	DIR *d = opendir(*dir ? dir : ".");
	struct dirent *e;

	if(!d) return 0;
	while((e = readdir(d)) != NULL) {
		if(e->d_name[0] != '.' || !strstr(e->d_name, ".asn1c-bak."))
			continue;
		if(cnt == size) {
			struct bak_ent *ne = realloc(ents, (size ? 2 * size : 16) * sizeof(*ne));
			if(!ne) { refuse = 1; break; }
			ents = ne;
			size = size ? 2 * size : 16;
		}
		if(!bak_parse(dir, e->d_name, &ents[cnt])) { refuse = 1; continue; }
		cnt++;
	}
	closedir(d);

	/* All or nothing: any live or unknown owner, or one name backed up by
	 * two runs (which holds the older content is unknown), means refuse. */
	for(i = 0; i < cnt && !refuse; i++) {
		if(kill((pid_t)ents[i].pid, 0) == 0 || errno != ESRCH)
			refuse = 1;
		for(j = 0; j < i && !refuse; j++)
			if(strcmp(ents[i].orig, ents[j].orig) == 0
			   && ents[i].pid != ents[j].pid)
				refuse = 1;
	}

	if(!refuse) {
		/* per name: the lowest <n> is the oldest, i.e. the content from
		 * before the run; rename it back, delete the rest. */
		for(i = 0; i < cnt && rc == 0; i++) {
			char *from, *to;
			int first = 1;
			for(j = 0; j < cnt; j++) {
				if(j != i && strcmp(ents[i].orig, ents[j].orig) == 0
				   && (ents[j].n < ents[i].n
					   || (ents[j].n == ents[i].n && j < i)))
					first = 0;
			}
			if(!first || !ents[i].name) continue;
			from = bak_path(dir, ents[i].name);
			to = bak_path(dir, ents[i].orig);
			if(!from || !to) {
				fprintf(stderr, "asn1c: out of memory\n");
				rc = -1;
			} else if(rename(from, to) != 0) {
				fprintf(stderr, "asn1c: cannot restore %s from %s: %s\n", to,
						from, strerror(errno));
				rc = -1;
			} else {
				fprintf(stderr, "asn1c: a previous run (pid %ld) was "
						"interrupted; restored %s from its backup\n",
						ents[i].pid, to);
				restored++;
				free(ents[i].name);	/* done: not deleted below */
				ents[i].name = NULL;
			}
			free(from);
			free(to);
		}
		for(i = 0; i < cnt && rc == 0; i++) {
			char *f;
			if(!ents[i].name) continue;
			f = bak_path(dir, ents[i].name);
			if(f && unlink(f) != 0 && errno != ENOENT) {
				fprintf(stderr, "asn1c: cannot remove %s: %s\n", f,
						strerror(errno));
				rc = -1;
			}
			free(f);
		}
	}
	for(i = 0; i < cnt; i++) {
		free(ents[i].name);
		free(ents[i].orig);
	}
	free(ents);
	return rc ? -1 : restored;
#endif
}

int
asn1c_outdir_backups(const char *destdir) {
	const char *dir = destdir && *destdir ? destdir : ".";
	int count = 0;
	DIR *d = opendir(dir);
	struct dirent *e;
	if(!d) return 0;
	while((e = readdir(d)) != NULL) {
		if(e->d_name[0] != '.' || !strstr(e->d_name, ".asn1c-bak."))
			continue;
		if(count++ < 5)
			fprintf(stderr, "asn1c: backup file of an interrupted "
					"run: %s%s\n", destdir && *destdir ? destdir : "",
					e->d_name);
	}
	closedir(d);
	return count;
}

char *
asn1c_canonical_path(const char *path) {
	size_t len = strlen(path);
	char *head = malloc(len + 3);
	char *tail = malloc(len + 2);	/* the components that do not exist */
	char *res = NULL;
	char *real = NULL;

	if(!head || !tail) goto done;
	strcpy(head, path);
#ifdef	_WIN32
	{
		char *b;
		for(b = head; *b; b++)
			if(*b == '\\') *b = '/';
	}
#endif
	tail[0] = '\0';
	for(;;) {
		char *slash;
		real = realpath(*head ? head : ".", NULL);
		if(real) break;
		if(errno != ENOENT && errno != ENOTDIR) goto done;
		/* move the last component of head to the front of tail */
		while(*head && head[strlen(head) - 1] == '/' && strlen(head) > 1)
			head[strlen(head) - 1] = '\0';
		slash = strrchr(head, '/');
		{
			const char *comp = slash ? slash + 1 : head;
			size_t cl = strlen(comp);
			memmove(tail + cl + 1, tail, strlen(tail) + 1);
			memcpy(tail, comp, cl);
			tail[cl] = '/';
		}
		if(slash == head) head[1] = '\0';	/* "/x" -> "/" */
#ifdef	_WIN32
		else if(slash == head + 2 && head[1] == ':')
			head[3] = '\0';		/* "C:/x" -> "C:/" */
#endif
		else if(slash) *slash = '\0';
		else head[0] = '\0';
	}
	res = malloc(strlen(real) + strlen(tail) + 2);
	if(!res) goto done;
	strcpy(res, real);
	{
		char *comp = strtok(tail, "/");
		for(; comp; comp = strtok(NULL, "/")) {
			if(strcmp(comp, ".") == 0 || !*comp) continue;
			if(strcmp(comp, "..") == 0) {
				char *s = strrchr(res, '/');
#ifdef	_WIN32
				if(s == res + 2 && res[1] == ':') s[1] = '\0';	/* "C:/" */
				else
#endif
				if(s && s != res) *s = '\0';
				else strcpy(res, "/");
				continue;
			}
			if(res[strlen(res) - 1] != '/') strcat(res, "/");
			strcat(res, comp);
		}
	}
done:
	free(head);
	free(tail);
	free(real);
	return res;
}

const char *
a1c_basename(const char *path, const char *destdir) {
	static char strbuf[PATH_MAX];
	const char *pend;
	const char *name;
	char *sbuf = strbuf;

	if(destdir) {
		size_t dlen = strlen(destdir);
		if(dlen >= sizeof(strbuf) - 2) {
			errno = ENAMETOOLONG;
			return 0;
		}
		memcpy(strbuf, destdir, dlen + 1);
		sbuf = strbuf + dlen;
	}
	pend = path + strlen(path);
	if(pend == path) {
		strcpy(sbuf, ".");
		return strbuf;
	}

	/* Skip tailing slashes */
	for(pend--; pend > path && ASN1_IS_SEP(*pend); pend--);

	if(pend == path && ASN1_IS_SEP(*path)) {
		strcpy(sbuf, "/");
		return strbuf;
	}

	for(name = pend; name > path && !ASN1_IS_SEP(name[-1]); name--);

	if((pend - name) + 1 >= (ssize_t)(sizeof(strbuf) - (sbuf - strbuf))) {
		errno = ENAMETOOLONG;
		return 0;
	}

	memcpy(sbuf, name, pend - name + 1);
	sbuf[pend - name + 1] = '\0';

	return strbuf;
}


const char *
a1c_dirname(const char *path) {
	static char strbuf[PATH_MAX];
	const char *pend;
	const char *last = 0;
	int in_slash = 0;

	/* One-pass determination of the last char of the pathname */
	for(pend = path; ; pend++) {
		switch(*pend) {
		case '\0': break;
		case '/':
#ifdef	_WIN32
		case '\\':
#endif
			if(!in_slash) {
				last = pend;
				in_slash = 1;
			}
			continue;
		default:
			if(in_slash) in_slash = 0;
			continue;
		}
		break;
	}

	if(last <= path) {
		strcpy(strbuf, ASN1_IS_SEP(*path) ? "/" : ".");
		return strbuf;
	}

	if(!last) {
		strcpy(strbuf, "/");
		return strbuf;
	}

	if((last - path) >= (int)sizeof(strbuf)) {
		errno = ENAMETOOLONG;
		return 0;
	}

	memcpy(strbuf, path, last - path);
	strbuf[last - path] = '\0';

	return strbuf;
}


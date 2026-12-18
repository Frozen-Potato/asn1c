#!/bin/sh

# A path that does not fit into the file name buffer of the compiler (PATH_MAX:
# 260 on Windows, 4096 on Linux) is an error with a message and a non-zero
# exit code, not an assert (abort, exit code 134, and a cut name with NDEBUG).
# CI on Windows once failed with "Assertion failed: ret > 0 && ret <
# (ssize_t)sizeof(fname)" for a type name of 205 characters.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"

here="$(pwd)"
d="$here/.long-path.tmp"
mkdir -p "$d" || exit 99
# the deep directory of test 2 is removed on every exit path
trap 'cd "$here"; rm -rf "$d"' EXIT
cd "$d" || exit 99

fail=0

# $1: what is tested, $2: the exit code, $3: the file with the messages
check_refused() {
	what=$1; rc=$2; err=$3
	if [ "$rc" = 0 ]; then
		echo "FAIL: $what: accepted"; fail=1
	elif [ "$rc" -ge 128 ]; then
		echo "FAIL: $what: exit code $rc (a crash or an abort)"; fail=1
	elif grep -q -i 'assert' "$err"; then
		echo "FAIL: $what: an assertion failed"; fail=1
	fi
}

# 1. A type name of 300 characters: longer than a name of a file (NAME_MAX 255
# on Linux, more than the whole path on Windows).
n=$(printf '%0300d' 0 | tr 0 x)
cat > long-name.asn1 <<EOT
Long DEFINITIONS ::= BEGIN
T${n} ::= INTEGER
END
EOT
mkdir -p out1
"$asn1c" -S "$skel" -D out1/ long-name.asn1 > /dev/null 2> err1.txt
rc=$?
check_refused "a type name of 300 characters" $rc err1.txt
case "$(uname -s)" in
MINGW*|MSYS*|CYGWIN*) win=1 ;;
*) win=0 ;;
esac
# On Windows the name is longer than the whole PATH_MAX (260): the message of
# the compiler. On Linux the system refuses the name itself ("File name too long").
if [ $win = 1 ]; then
	grep -q 'limit of this system' err1.txt || {
		echo "FAIL: a type name of 300 characters: no message with the limit"
		cat err1.txt; fail=1; }
elif ! grep -q -i 'too long' err1.txt; then
	echo "FAIL: a type name of 300 characters: no message that it is too long"
	cat err1.txt; fail=1
fi

# 2. A name that fits as a name of a file (NAME_MAX 255), in a directory so
# deep that the whole path is longer than PATH_MAX (the open fails only when
# the path is put together: this is the message of the compiler, with the
# limit). The directory is a relative path of 3856 characters, made at once
# (not with cd: the absolute path is longer than PATH_MAX). Windows is skipped: test 1
# (a name longer than the whole PATH_MAX) holds there.
comp=$(printf '%0240d' 0 | tr 0 d)
rel=""
i=0
while [ $i -lt 16 ]; do
	rel="$rel$comp/"
	i=$((i + 1))
done
ok=1
[ $win = 1 ] && ok=0
[ $ok = 1 ] && { mkdir -p "$rel" 2> /dev/null || ok=0; }
if [ $ok = 1 ]; then
	cat > deep-name.asn1 <<EOT
Deep DEFINITIONS ::= BEGIN
T${comp} ::= INTEGER
END
EOT
	"$asn1c" -S "$skel" -D "$rel" deep-name.asn1 > /dev/null 2> err2.txt
	rc=$?
	check_refused "a path longer than PATH_MAX" $rc err2.txt
	if ! grep -q 'file name too long' err2.txt || ! grep -q 'limit of this system' err2.txt; then
		echo "FAIL: a path longer than PATH_MAX: no message with the limit"
		head -c 600 err2.txt; fail=1
	fi
else
	echo "NOTE: no directory deeper than PATH_MAX here: only test 1 ran"
fi

exit $fail

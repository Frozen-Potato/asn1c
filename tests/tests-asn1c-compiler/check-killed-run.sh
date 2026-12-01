#!/bin/sh

# asn1c -Fgo undoes a run that was killed while it wrote -D: the hidden
# backups (.<name>.asn1c-bak.<pid>.<n>) of a pid that no longer runs are
# renamed back (lowest <n> wins, the rest are deleted) and the run goes on;
# backups of a running pid, or of two different runs for one name, make asn1c
# refuse and leave -D untouched.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

case "$(uname -s)" in
MINGW*|MSYS*|CYGWIN*) echo "SKIP: no kill(2) on Windows"; exit 77;;
esac

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-killed-run.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0
mod="$srcdir_t/07-int-OK.asn1"

sh -c 'exit 0' & dead=$!
wait $dead
live=$$

run() {	# run <dir>
	(cd "$1" && ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test "$asn1c" -S "$skel" \
		-D c -Fgo=gen "$mod" >"$1/log" 2>&1)
}
snap() {
	(cd "$1" && for f in $(ls -A); do
		printf '%s: ' "$f"; tr -d '\r' <"$f" | cksum; done)
}

# Reference: a clean run.
mkdir "$tmp/ref" "$tmp/ref/c"
run "$tmp/ref" || { echo "FAIL: clean run"; cat "$tmp/ref/log"; exit 1; }
files=$(ls "$tmp/ref/c")
first=$(echo "$files" | sed -n 1p)
second=$(echo "$files" | sed -n 2p)
[ -n "$second" ] || { echo "FAIL: too few files"; exit 1; }
snap "$tmp/ref/c" >"$tmp/ref.snap"

setup() {	# setup <dir> <pid1> <pid2>: a killed run in <dir>
	mkdir "$1" "$1/c"
	(cd "$1" && cp "$tmp/ref/c/"* c/)
	# the killed run wrote new content for $first and $second, ...
	echo broken >"$1/c/$first"
	echo broken >"$1/c/$second"
	# ... and also created a file that had no earlier version
	echo stray >"$1/c/stray-new.c"
	cp "$tmp/ref/c/$first" "$1/c/.$first.asn1c-bak.$2.3"
	cp "$tmp/ref/c/$second" "$1/c/.$second.asn1c-bak.$2.5"
	# $second was backed up twice: the lowest <n> holds the original
	echo newer >"$1/c/.$second.asn1c-bak.$2.9"
}

# 1. Dead pid: restored, notice printed, run succeeds, output as a clean run.
setup "$tmp/dead" $dead
run "$tmp/dead"; rc=$?
[ $rc = 0 ] || { echo "FAIL: dead pid: exit $rc"; cat "$tmp/dead/log"; fail=1; }
grep -q "pid $dead) was interrupted; restored" "$tmp/dead/log" || {
	echo "FAIL: dead pid: no notice"; cat "$tmp/dead/log"; fail=1; }
[ -z "$(ls -A "$tmp/dead/c" | grep -F .asn1c-bak.)" ] || {
	echo "FAIL: dead pid: backups left"; fail=1; }
# a file the killed run created (no backup) stays in place
[ -f "$tmp/dead/c/stray-new.c" ] || { echo "FAIL: dead pid: stray file removed"; fail=1; }
rm -f "$tmp/dead/c/stray-new.c"
snap "$tmp/dead/c" >"$tmp/dead.snap"
cmp -s "$tmp/ref.snap" "$tmp/dead.snap" || {
	echo "FAIL: dead pid: output differs from a clean run"; fail=1; }

# 2. Live pid: refused, -D untouched.
setup "$tmp/live" $live
snap "$tmp/live/c" >"$tmp/live.0"
run "$tmp/live"; rc=$?
snap "$tmp/live/c" >"$tmp/live.1"
[ $rc = 70 ] && grep -q "backup files of a run that was killed" "$tmp/live/log" || {
	echo "FAIL: live pid: exit $rc, want 70 and the refusal"; cat "$tmp/live/log"; fail=1; }
cmp -s "$tmp/live.0" "$tmp/live.1" || { echo "FAIL: live pid: -D changed"; fail=1; }

# 3. Two runs for one name: ambiguous, refused, untouched.
setup "$tmp/two" $dead
cp "$tmp/ref/c/$second" "$tmp/two/c/.$second.asn1c-bak.$live.1"
snap "$tmp/two/c" >"$tmp/two.0"
run "$tmp/two"; rc=$?
snap "$tmp/two/c" >"$tmp/two.1"
[ $rc = 70 ] && cmp -s "$tmp/two.0" "$tmp/two.1" || {
	echo "FAIL: two runs: exit $rc or -D changed"; fail=1; }

# 4. A name that does not parse: refused, untouched.
setup "$tmp/odd" $dead
echo x >"$tmp/odd/c/.x.asn1c-bak.abc"
snap "$tmp/odd/c" >"$tmp/odd.0"
run "$tmp/odd"; rc=$?
snap "$tmp/odd/c" >"$tmp/odd.1"
[ $rc = 70 ] && cmp -s "$tmp/odd.0" "$tmp/odd.1" || {
	echo "FAIL: odd name: exit $rc or -D changed"; fail=1; }

[ $fail = 0 ] && echo "PASS: killed-run recovery"
exit $fail

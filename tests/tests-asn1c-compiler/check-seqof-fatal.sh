#!/bin/sh

# A FATAL raised while an element of a SEQUENCE OF or SET OF is compiled (an
# open type with an unknown "@zz", or an "@" which names a component without a
# table constraint) stops the compiler with the message and exit status 70, as
# the same error does in a flat SEQUENCE. It used to abort on an assertion
# (exit status 134).

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
srcdir_t="$(cd "${top_srcdir}" && pwd)/tests/tests-asn1c-compiler"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-seqof-fatal.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT
fail=0

# $1 name, $2 text the FATAL must contain, $3 module file
run() {
	name=$1; want=$2; file=$3
	mkdir "$tmp/$name" || exit 99
	out=$(cd "$tmp/$name" && "$asn1c" -S "$skel" "$file" 2>&1)
	rc=$?
	[ $rc = 70 ] || { echo "FAIL: $name: exit status $rc, expected 70"; echo "$out"; fail=1; }
	echo "$out" | grep -q 'FATAL: .*'"$want" || {
		echo "FAIL: $name: no FATAL with \"$want\""; echo "$out"; fail=1; }
	echo "$out" | grep -qi 'assert' && { echo "FAIL: $name: assertion"; echo "$out"; fail=1; }
}

hdr='M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
ERROR ::= CLASS { &severity INTEGER UNIQUE, &id INTEGER, &Type }
 WITH SYNTAX { SEV &severity ID &id TYPE &Type }
Errors ERROR ::= { {SEV 1 ID 1 TYPE BOOLEAN} | {SEV 2 ID 2 TYPE INTEGER} }'
inn='severity ERROR.&severity({Errors}), errorId ERROR.&id({Errors}),'
bad='value ERROR.&Type({Errors}{@zz})'
multi='plain INTEGER, value ERROR.&Type({Errors}{@severity,@plain})'

run file 'has no table constraint' "$srcdir_t/261-seqof-fatal-OK.asn1"

n=0
while IFS='|' read -r want elem; do
	n=$((n + 1))
	f="$tmp/m$n.asn1"
	printf '%s\n' "$hdr
T ::= $elem
END" > "$f"
	run "m$n" "$want" "$f"
done <<EOF
Can not find|SEQUENCE OF SEQUENCE { $inn $bad }
Can not find|SET OF SEQUENCE { $inn $bad }
Can not find|SEQUENCE OF CHOICE { a SEQUENCE { $inn $bad } }
Can not find|SEQUENCE OF SEQUENCE OF SEQUENCE { $inn $bad }
Can not find|SEQUENCE { l SEQUENCE OF SEQUENCE { $inn $bad } }
Can not find|SEQUENCE { l SET OF SEQUENCE { x SEQUENCE { $inn $bad } } }
has no table constraint|SEQUENCE { l SET OF SEQUENCE { $inn $multi } }
has no table constraint|SEQUENCE OF SEQUENCE { s SEQUENCE { $inn $multi } }
EOF

[ $fail = 0 ] || exit 1
echo PASS

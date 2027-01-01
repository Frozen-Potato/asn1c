#!/bin/sh

# -Fgo with -R: the converters include the headers of EXTERNAL, EMBEDDED PDV
# and CHARACTER STRING, which are not among the generated files then.

top_srcdir="${top_srcdir:-../..}"
top_builddir="${top_builddir:-../..}"
asn1c="$(cd "${top_builddir}" && pwd)/asn1c/asn1c"
skel="$(cd "${top_srcdir}" && pwd)/skeletons"
rt="$(cd "${top_srcdir}" && pwd)/libasn1compiler_go/rt/go"

tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-go-omit.XXXXXX") || exit 99
trap 'rm -rf "$tmp"' EXIT

cat > "$tmp/m.asn1" <<EOT
ModuleGoOmit DEFINITIONS AUTOMATIC TAGS ::= BEGIN
CL ::= CLASS { &id INTEGER UNIQUE, &T } WITH SYNTAX { ID &id TY &T }
S CL ::= { {ID 1 TY EXTERNAL} | {ID 2 TY EMBEDDED PDV} |
	{ID 3 TY CHARACTER STRING} }
U ::= SEQUENCE { i CL.&id ({S}), a CL.&T ({S}{@i}) }
END
EOT

mkdir "$tmp/c"
if ! ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$rt" \
	"$asn1c" -S "$skel" -R -gen-PER -D "$tmp/c" -Fgo="$tmp/go" \
	"$tmp/m.asn1" > "$tmp/log" 2>&1; then
	echo "FAIL: asn1c"
	cat "$tmp/log"
	exit 1
fi

fail=0
for h in EXTERNAL_type.h EMBEDDED_PDV.h CHARACTER_STRING.h; do
	if ! cat "$tmp"/go/internal/cspec/*_conv.c | grep "#include \"$h\"" >/dev/null
	then
		echo "FAIL: $h is not included"
		fail=1
	fi
done
exit $fail

#!/bin/sh
# X.697 14.2, 17.2, 19.2: the final UNWRAPPED, ARRAY and OBJECT encoding
# instructions are refused where the restrictions are not met, with the clause
# in the message, and accepted where they are met.
set -u

srcdir=${srcdir:-.}
top_srcdir=${top_srcdir:-../..}
top_builddir=${top_builddir:-../..}
asn1c=${ASN1C:-$(cd "$top_builddir" && pwd)/asn1c/asn1c}
skel=$(cd "$top_srcdir" && pwd)/skeletons
dir=$(cd "$srcdir" && pwd)
tmp=$(mktemp -d "${TMPDIR:-/tmp}/check-680.XXXXXX") || exit 99
cd "$tmp" || exit 99

fail=0
bad() { echo "FAIL: $*" >&2; fail=1; }

# refused FILE COUNT TEXT: the module is refused, and the message TEXT is
# printed COUNT times
refused() {
    file=$dir/$1
    count=$2
    shift 2
    if "$asn1c" -S "$skel" -no-gen-OER -no-gen-PER "$file" >out.txt 2>err.txt; then
        bad "$file was accepted"
        return
    fi
    for text in "$@"; do
        n=$(grep -F -c -- "$text" err.txt)
        [ "$n" = "$count" ] || bad "$file: $n messages of \"$text\", expected $count"
    done
}

accepted() {
    for name in "$@"; do
        if ! "$asn1c" -S "$skel" -fcompound-names -no-gen-OER -no-gen-PER "$dir/$name" >out.txt 2>err.txt; then
            bad "$name was refused: $(grep FATAL err.txt | head -1)"
        elif grep -qi 'ignored' err.txt; then
            bad "$name: an encoding instruction is ignored: $(grep -i ignored err.txt | head -1)"
        fi
    done
}

# UNWRAPPED, X.697 19.2
refused 681-jer-unwrapped-kind-SE.asn1 1 "produce a JSON string" "(X.697 19.2.2)"
refused 681a-jer-unwrapped-null-SE.asn1 1 "produce a JSON null" "(X.697 19.2.2)"
refused 681b-jer-unwrapped-number-SE.asn1 1 "produce a JSON number" "(X.697 19.2.2)"
refused 681c-jer-unwrapped-array-SE.asn1 1 "produce a JSON array" "(X.697 19.2.2)"
refused 681d-jer-unwrapped-boolean-SE.asn1 1 "produce a JSON false" "produce a JSON true"
refused 681e-jer-unwrapped-real-SE.asn1 1 "produce a JSON string" "(X.697 19.2.2)"
refused 681f-jer-unwrapped-bits-SE.asn1 1 "produce a JSON string" "(X.697 19.2.2)"
refused 681g-jer-unwrapped-octets-SE.asn1 1 "produce a JSON string" "(X.697 19.2.2)"
refused 681h-jer-unwrapped-bitforms-SE.asn1 4 "produce a JSON string" "(X.697 19.2.2)"
refused 682-jer-unwrapped-type-SE.asn1 1 "requires a CHOICE type (X.697 19.2.1)"
refused 682a-jer-unwrapped-integer-SE.asn1 1 "requires a CHOICE type (X.697 19.2.1)"
refused 683-jer-unwrapped-object-SE.asn1 1 "(X.697 19.2.3)" "neither has a mandatory component"
refused 683a-jer-unwrapped-extsequence-SE.asn1 1 "(X.697 19.2.3)" "without an extension marker"
refused 683b-jer-unwrapped-bitobject-SE.asn1 1 "(X.697 19.2.3)"
refused 683c-jer-unwrapped-names-SE.asn1 1 "(X.697 19.2.3)" "neither has a mandatory component"
refused 683d-jer-unwrapped-wrapped-SE.asn1 1 "(X.697 19.2.3)"
refused 684-jer-unwrapped-open-SE.asn1 1 "the open type alternative b (X.697 19.2.4)"
refused 685-jer-unwrapped-extensible-SE.asn1 1 "the extensible UNWRAPPED choice alternative b (X.697 19.2.4)"

# ARRAY, X.697 14.2
refused 691-jer-array-set-SE.asn1 1 "requires a SEQUENCE type (X.697 14.2)"
refused 691a-jer-array-sequenceof-SE.asn1 1 "requires a SEQUENCE type (X.697 14.2)"
refused 691b-jer-array-integer-SE.asn1 1 "requires a SEQUENCE type (X.697 14.2)"
refused 692-jer-array-null-SE.asn1 4 "produces the JSON token null for one of its values (X.697 14.2)" "ARRAY on Bad"
refused 693-jer-array-open-SE.asn1 1 "is an open type (X.697 14.2)"
refused 694-jer-array-addition-SE.asn1 2 "produces the JSON token null for one of its values (X.697 14.2)"
refused 694-jer-array-addition-SE.asn1 1 "is an extensible UNWRAPPED choice (X.697 14.2)"
refused 696-jer-array-target-SE.asn1 1 "ARRAY on B at line 3 requires a SEQUENCE type (X.697 14.2)"

# OBJECT, X.697 17.2
refused 701-jer-object-seqof-SE.asn1 1 "requires a SET OF type (X.697 17.2)"
refused 701a-jer-object-component-SE.asn1 3 "requires a SET OF whose component is a SEQUENCE type (X.697 17.2)"
refused 701a-jer-object-component-SE.asn1 1 "requires a SET OF type (X.697 17.2)"
refused 702-jer-object-count-SE.asn1 2 "must have two components, not" "(X.697 17.2)"
refused 703-jer-object-key-SE.asn1 4 "must be a string type" "(X.697 17.2)"
refused 704-jer-object-optional-SE.asn1 3 "is OPTIONAL or DEFAULT (X.697 17.2)"
refused 705-jer-object-extension-SE.asn1 2 "has an extension marker (X.697 17.2)"
refused 706-jer-object-target-SE.asn1 1 "OBJECT on B at line 3 requires a SET OF whose component is a SEQUENCE type"

accepted 680-jer-unwrapped-OK.asn1 687-jer-unwrapped-constraints-OK.asn1 \
    688-jer-targets-OK.asn1 690-jer-array-OK.asn1 695-jer-array-mandatory-OK.asn1 \
    700-jer-object-OK.asn1 710-jer-annex-b3-OK.asn1 711-jer-annex-b4-OK.asn1

exit $fail

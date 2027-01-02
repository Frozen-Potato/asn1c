#!/bin/sh
# End-to-end test of the Go backend: generate Go from tests/e2e/ex.asn and
# tests/e2e/ioc.asn, build it with cgo (CGO_CFLAGS with -Werror=incompatible-pointer-types), check an APER
# and a UPER round-trip, every reachable error code, and an allocation-fault sweep.
# Runs three times: with -no-gen-OER, with OER enabled, and with -no-gen-OER
# -gen-JER (which adds EncodeJER / DecodeJER<T> and their tests). The three run
# in parallel (logs printed in order afterwards); E2E_SERIAL=1 runs them serially.
# Exit codes: 0 pass, 77 skipped (automake SKIP), anything else failure.
# On Windows it runs under MSYS2 bash with a native Go and the mingw-w64 gcc;
# the go test -asan pass is Linux-only and is skipped there with a note.
set -eu

here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
asn1c="$repo/asn1c/asn1c"

if [ ! -x "$asn1c" ]; then
    echo "run-e2e: $asn1c not found; build the repo first (make)" >&2
    exit 1
fi
if ! command -v go >/dev/null 2>&1; then
    echo "run-e2e: SKIP: 'go' not found" >&2
    exit 77
fi
if [ "$(go env CGO_ENABLED)" != 1 ]; then
    echo "run-e2e: SKIP: CGO_ENABLED is not 1" >&2
    exit 77
fi
goos=$(go env GOOS)
exe=$(go env GOEXE)
# Paths handed to the native go (or to a program it starts) must be Windows
# paths when this shell is MSYS2 bash; elsewhere they are left alone.
nat() { if command -v cygpath >/dev/null 2>&1; then cygpath -m "$1"; else printf '%s\n' "$1"; fi; }
case "$(go env GOARCH)" in
amd64|arm64) ;;
*)
    echo "run-e2e: SKIP: GOARCH is neither amd64 nor arm64" >&2
    exit 77 ;;
esac

tmp=$(mktemp -d)
e2e_pids=
cleanup() { for p in $e2e_pids; do kill "$p" 2>/dev/null || :; done; rm -rf "${tmp:?}"; }
trap cleanup EXIT
# asn1c may be a libtool wrapper that finds .libs/ next to itself, so it must
# run in place; a link is a copy on MSYS2. Always use a small exec script.
q=$(printf '%s' "$asn1c" | sed "s/'/'\\\\''/g")
mkdir "$tmp/bin" || exit 1
printf '#!/bin/sh\nexec '"'"'%s'"'"' "$@"\n' "$q" >"$tmp/bin/asn1c" || exit 1
chmod +x "$tmp/bin/asn1c" || exit 1
trap 'exit 130' INT
trap 'exit 143' TERM

# AddressSanitizer pass of the Go tests (go test -asan). ASN1CGO_E2E_ASAN
# unset: run it when the C compiler cgo uses can link -fsanitize=address,
# else skip it with a note; =1: required, fail when it cannot link; =0: skip.
asan=0
if [ "${ASN1CGO_E2E_ASAN:-}" = 0 ]; then
    echo "run-e2e: go test -asan pass off (ASN1CGO_E2E_ASAN=0)"
elif [ "$goos" != linux ]; then
    echo "run-e2e: go test -asan is supported on Linux only (GOOS=$goos); skipping the go test -asan runs"
else
    printf 'int main(void) { return 0; }\n' >"$tmp/asanprobe.c"
    if $(go env CC) -fsanitize=address -o "$tmp/asanprobe" "$tmp/asanprobe.c" >/dev/null 2>&1; then
        asan=1
        echo "run-e2e: go test -asan pass on ($(go env CC))"
    elif [ "${ASN1CGO_E2E_ASAN:-}" = 1 ]; then
        echo "run-e2e: ASN1CGO_E2E_ASAN=1 but $(go env CC) cannot link -fsanitize=address" >&2
        exit 1
    else
        echo "run-e2e: $(go env CC) cannot link -fsanitize=address; skipping the go test -asan runs"
    fi
fi

# go test -asan with the packages given. The AddressSanitizer runtime itself
# sometimes fails its own CHECK (sanitizer_common.h:522, or the one of its list
# of threads, sanitizer_thread_registry.cpp:161) while the program ends, when the
# test has passed. Only then the test runs once more; a failed
# test, a memory error or a second crash is a failure as before.
go_test_asan() {
    asanlog=$(mktemp "$tmp/asanlog.XXXXXX") || return 1
    asanrc=0
    go test -asan -count=1 "$@" >"$asanlog" 2>&1 || asanrc=$?
    cat "$asanlog"
    [ "$asanrc" -ne 0 ] || return 0
    asan_runtime_crash "$asanlog" || return "$asanrc"
    echo "run-e2e: the AddressSanitizer runtime crashed after PASS; running go test -asan $* once more"
    go test -asan -count=1 "$@"
}

# True if the log shows that crash after PASS and no other failure. The program
# may also hang after the crash until go test ends it with SIGQUIT: PASS and the
# single FAIL line tell that no test failed then either.
asan_runtime_crash() {
    grep -qE '^AddressSanitizer: CHECK failed: (sanitizer_common\.h:522|sanitizer_thread_registry\.cpp:161) ' "$1" || return 1
    grep -q '^PASS$' "$1" || return 1
    [ "$(grep -c '^FAIL[[:space:]]' "$1")" -eq 1 ] || return 1
    ! grep -qE '^ *--- FAIL|ERROR: (Address|Leak)Sanitizer|runtime error:|\[(build|setup) failed\]' "$1"
}

run_one() {
    label=$1; shift   # remaining args: extra asn1c flags
    oerdef=
    case " $* " in *" -no-gen-OER "*) oerdef=-DASN_DISABLE_OER_SUPPORT ;; esac
    jer=0
    jerdef=
    case " $* " in *" -gen-JER "*) jer=1; jerdef=-DASN_ENABLE_JER_SUPPORT ;; esac
    work="$tmp/$label"
    mkdir -p "$work/c"
    echo "== run-e2e: $label =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER "$@" \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            ex.asn ioc.asn default.asn nsmall.asn bits.asn seqof.asn \
            inlconstr.asn padalloc.asn extwide.asn strings.asn oids.asn \
            extgroup.asn names.asn xmod.asn choice.asn set.asn real32.asn \
            iocforms.asn iocinline.asn iocfloat.asn iocwide.asn param.asn alias.asn diag.asn \
            setopen.asn renopen.asn optopen.asn extmem.asn extopen.asn groupopen.asn dotid.asn absentid.asn outerid.asn openlist.asn inlmem.asn icalt.asn choiceid.asn choiceat.asn choiceopen.asn classtype.asn ptrmember.asn recnest.asn dfltchoice.asn tableids.asn nullopt.asn bigint.asn tableids2.asn intopen.asn realid.asn classinl.asn bigper.asn inner.asn 640-jer-base64.asn 646-jer-name.asn 648-jer-text.asn 720-jer-null-member.asn 721-jer-name-text-forms.asn 680-jer-unwrapped.asn 690-jer-array.asn 700-jer-object.asn 740-jer-object-open.asn 790-default-charlist.asn 791-enum-key-open.asn 792-outer-key-open.asn 800-time-wire.asn 840-param-instance-alias.asn 843-home-instance.asn 844-home-nested.asn 845-home-modules.asn 846-home-body.asn 847-home-ioc.asn 848-home-rec.asn 850-home-users.asn 803-time-rows.asn 804-defined-time.asn 880-list-import.asn 885-header-ring.asn 922-ioc-rows.asn 923-ioc-value-fields.asn 924-list-recursion.asn \
            ../../../tests/tests-asn1c-compiler/941-object-instance-OK.asn1 942-fixed-field.asn \
            ../../../tests/tests-asn1c-compiler/980-class-inline-values-OK.asn1 \
            ../../../tests/tests-asn1c-compiler/981-fixed-inline-keys-OK.asn1 \
            ../../../tests/tests-asn1c-compiler/982-template-instances-OK.asn1 \
            ../../../tests/tests-asn1c-compiler/983-deep-lists-OK.asn1 \
            ../../../tests/tests-asn1c-compiler/984-default-field-OK.asn1 \
            1060-dflt-sel.asn \
            1290-parts.asn \
            1330-contained.asn \
            1351-per-long-list.asn \
            1385-open-cycle.asn \
            ../../../tests/tests-asn1c-compiler/1010-class-OK.asn1 \
            ../../../tests/tests-asn1c-compiler/1011-import-OK.asn1 \
            2095-default-ref-in-object.asn \
            2235-written-in-object.asn 2236-shared-actual-name.asn 2237-named-open-instance.asn \
            2262-class-field-two-modules.asn 2295-defined-id.asn 2296-defined-inner.asn \
            2299-alt-names.asn 2300-id-instance.asn 2301-defined-crit.asn 2320-notation.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: asn1c failed" >&2; return 1; }


    # The generated bit-position constants must be gofmt-clean byte for byte.
    if [ -n "$(gofmt -l "$work/go/namedbit/types.go")" ]; then
        echo "run-e2e: namedbit/types.go is not gofmt-clean" >&2
        return 1
    fi
    # bits.asn (four modules, each owning BIT STRING members) shares this one
    # -Fgo run with default.asn.
    cp "$here/e2e/main_test.go" \
       "$here/e2e/default_test.go" \
       "$here/e2e/nsmall_test.go" \
       "$here/e2e/faults_test.go" \
       "$here/e2e/bits_test.go" \
       "$here/e2e/seqof_test.go" \
       "$here/e2e/set_test.go" \
       "$here/e2e/inlconstr_test.go" \
       "$here/e2e/extwide_test.go" \
       "$here/e2e/extgroup_test.go" \
       "$here/e2e/800_time_test.go" \
       "$here/e2e/840_param_alias_test.go" \
       "$here/e2e/843_home_test.go" \
       "$here/e2e/803_time_test.go" \
       "$here/e2e/804_defined_time_test.go" \
       "$here/e2e/880_list_import_test.go" \
       "$here/e2e/941_objects_test.go" \
       "$here/e2e/1010_class_alias_test.go" \
       "$here/e2e/980_ge_test.go" \
       "$here/e2e/885_header_ring_test.go" \
       "$here/e2e/922_ioc_rows_test.go" \
       "$here/e2e/923_ioc_value_fields_test.go" \
       "$here/e2e/924_list_recursion_test.go" \
       "$here/e2e/strings_test.go" \
       "$here/e2e/oids_test.go" \
       "$here/e2e/names_test.go" \
       "$here/e2e/xmod_test.go" \
       "$here/e2e/choice_test.go" \
       "$here/e2e/real32_test.go" \
       "$here/e2e/iocforms_test.go" \
       "$here/e2e/iocinline_test.go" "$here/e2e/iocfloat_test.go" \
       "$here/e2e/iocwide_test.go" \
       "$here/e2e/setopen_test.go" \
       "$here/e2e/renopen_test.go" \
       "$here/e2e/optopen_test.go" \
       "$here/e2e/extmem_test.go" \
       "$here/e2e/extopen_test.go" \
       "$here/e2e/groupopen_test.go" \
       "$here/e2e/dotid_test.go" \
       "$here/e2e/absentid_test.go" \
       "$here/e2e/outerid_test.go" \
       "$here/e2e/openlist_test.go" \
       "$here/e2e/inlmem_test.go" "$here/e2e/icalt_test.go" \
       "$here/e2e/choiceid_test.go" "$here/e2e/choiceat_test.go" \
       "$here/e2e/choiceopen_test.go" "$here/e2e/classtype_test.go" \
       "$here/e2e/param_test.go" \
       "$here/e2e/ptrmember_test.go" "$here/e2e/recnest_test.go" \
       "$here/e2e/dfltchoice_test.go" "$here/e2e/tableids_test.go" \
       "$here/e2e/nullopt_test.go" "$here/e2e/bigint_test.go" "$here/e2e/tableids2_test.go" "$here/e2e/intopen_test.go" "$here/e2e/realid_test.go" "$here/e2e/classinl_test.go" "$here/e2e/bigper_test.go" \
       "$here/e2e/alias_test.go" \
       "$here/e2e/defaultcharlist_test.go" "$here/e2e/enumkeyopen_test.go" \
       "$here/e2e/inner_test.go" \
       "$here/e2e/diag_test.go" \
       "$here/e2e/randenc_test.go" \
       "$here/e2e/uper_test.go" \
       "$here/e2e/uper_faults_test.go" \
       "$here/e2e/1060_dflt_sel_test.go" \
       "$here/e2e/1290_parts_test.go" \
       "$here/e2e/1330_contained_test.go" \
       "$here/e2e/1351_per_long_list_test.go" \
       "$here/e2e/1385_open_cycle_test.go" \
       "$here/e2e/2095_default_ref_object_test.go" \
       "$here/e2e/2235_written_in_object_test.go" \
       "$here/e2e/2236_shared_actual_name_test.go" \
       "$here/e2e/2237_named_open_instance_test.go" \
       "$here/e2e/2262_class_field_two_modules_test.go" \
       "$here/e2e/2295_defined_id_test.go" \
       "$here/e2e/2296_defined_inner_test.go" \
       "$here/e2e/2299_alt_names_test.go" \
       "$here/e2e/2300_id_instance_test.go" \
       "$here/e2e/2301_defined_crit_test.go" \
       "$here/e2e/2320_notation_test.go" \
       "$work/go/"
    # The BMPString / UniversalString helpers are unexported: their test lives
    # in the generated strs package.
    # JER tests exist only when the JER functions are generated.
    if [ "$jer" = 1 ]; then
        cp "$here/e2e/jerbase64_test.go" "$here/e2e/jername_test.go" "$here/e2e/jertext_test.go" \
           "$here/e2e/jerunwrapped_test.go" "$here/e2e/jerarray_test.go" "$here/e2e/jerobject_test.go" \
           "$here/e2e/jernullmember_test.go" "$here/e2e/jernametextforms_test.go" \
           "$here/e2e/jerobjectopen_test.go" "$here/e2e/enumkeyopen_jer_test.go" \
           "$here/e2e/outerkeyopen_test.go" "$work/go/"
        cp "$here/e2e/2320_notation_jer_test.go" "$work/go/"
        cp "$here/e2e/843_home_jer_test.go" "$here/e2e/804_defined_time_jer_test.go" "$here/e2e/880_list_import_jer_test.go" "$here/e2e/885_header_ring_jer_test.go" "$work/go/"
        cp "$here/e2e/1290_parts_jer_test.go" "$here/e2e/1330_contained_jer_test.go" "$here/e2e/1385_open_cycle_jer_test.go" "$work/go/"
        cp "$here/e2e/800_time_jer_test.go" "$here/e2e/jer_test.go" "$here/e2e/jer_faults_test.go" \
           "$here/e2e/renopen_jer_test.go" \
           "$here/e2e/optopen_jer_test.go" \
           "$here/e2e/extmem_jer_test.go" "$here/e2e/iocwide_jer_test.go" \
           "$here/e2e/extopen_jer_test.go" "$here/e2e/groupopen_jer_test.go" "$here/e2e/dotid_jer_test.go" \
           "$here/e2e/outerid_jer_test.go" "$here/e2e/openlist_jer_test.go" "$here/e2e/inlmem_jer_test.go" "$here/e2e/choiceid_jer_test.go" "$here/e2e/choiceat_jer_test.go" "$here/e2e/choiceopen_jer_test.go" "$here/e2e/classtype_jer_test.go" "$here/e2e/real32_jer_test.go" "$work/go/"
    fi
    cp "$here/e2e/strs_internal_test.go" "$work/go/strs/"
    # Likewise the OBJECT IDENTIFIER / RELATIVE-OID helpers and XER entry
    # points of the generated oids package.
    cp "$here/e2e/oids_internal_test.go" "$work/go/oids/"
    # The alias-of-CHOICE XER cross-check against the C converter (unexported
    # XER entry points of the generated aliaschoice package).
    cp "$here/e2e/aliaschoice_internal_test.go" "$work/go/aliaschoice/"
    # randenc_test.go drives every PDU type: list them from the generated
    # Encode methods (package dir = module package; type = receiver).
    {
        echo "package e2e"
        echo "import ("
        echo '	"reflect"'
        for d in "$work"/go/*/; do
            n=$(basename "$d")
            [ -f "$d/glue.go" ] && grep -q '^func (p \*[A-Za-z0-9_]*) Encode()' "$d/glue.go" || continue
            echo "	p_$n \"asn1cgo.test/go/$n\""
        done
        echo ")"
        echo "func init() {"
        for d in "$work"/go/*/; do
            n=$(basename "$d")
            [ -f "$d/glue.go" ] || continue
            for ty in $(sed -n 's/^func (p \*\([A-Za-z0-9_]*\)) Encode().*/\1/p' "$d/glue.go"); do
                echo "	randPDUs = append(randPDUs, randPDU{\"$n.$ty\", reflect.TypeOf((*p_$n.$ty)(nil)).Elem()})"
                echo "	uperDec[\"$n.$ty\"] = func(b []byte) (any, error) { return p_$n.DecodeUPER$ty(b) }"
                # the ASN.1 type name (the C converter's -p), from the nil
                # receiver error of Encode
                lb=$(sed -n "/^func (p \*$ty) Encode() /{n;n;s/.*TypeName: \"\([^\"]*\)\".*/\1/p;q;}" "$d/glue.go")
                echo "	uperLabel[\"$n.$ty\"] = \"$lb\""
                if [ "$jer" = 1 ]; then
                    echo "	jerDec[\"$n.$ty\"] = func(b []byte) (any, error) { return p_$n.DecodeJER$ty(b) }"
                fi
            done
        done
        echo "}"
    } >"$work/go/randreg_test.go"
    # The C converter built from the same C tree: the cross-check oracle for
    # APER/UPER/XER in default_test.go.
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION $oerdef $jerdef -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: converter build failed" >&2; return 1; }
    (
        cd "$work/go"
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")"
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types"
        go test -count=1 -v -run UsefulTime .
        go test -count=1 -v -run ParamAlias .
        go test -count=1 -v -run HomeInstance .
        go test -count=1 -v -run 'ImportElem|HeaderRing|ObjectInstances|FixedFields|ClassInlineValues|InlineKeys|TemplateInstances|DeepLists|DefaultFieldTable|ClassAlias' .
        go test -count=1 ./...
        # The same under AddressSanitizer (default ASAN_OPTIONS): out-of-bounds
        # accesses in the generated C conversion code or the runtime abort.
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
        # The SEQUENCE OF inline-element, inline SEQUENCE/CHOICE and
        # extension-addition / wide-INTEGER / `present`-alt / restricted string
        # cases under the race detector.
        go test -race -count=1 -run 'SeqofInline|Set|InlConstr|ExtWide|ExtNil|ExtOld|ExtGroup|Strings|Oids' .
        go test -race -count=1 ./strs/ ./oids/
        go test -race -count=1 -run UPER .
        if [ "$jer" = 1 ]; then
            go test -race -count=1 -run JER -v .
        fi
        # Allocation-fault sweep (needs the injection hooks compiled in).
        # -v so the per-direction N and the "no injectable allocations" note
        # for encode are visible.
        go test -count=1 -v -tags asn1cgo_faults -run TestAllocFaultSweep .
    )
}

# The three full configs share nothing but $tmp/bin and the read-only source
# tree: each has its own $tmp/<label> (C, Go, converter, logs) and go test only
# writes to the shared Go build cache, which is safe for concurrent use. They
# run as background jobs, each into its own log, printed in a fixed order
# afterwards. E2E_SERIAL=1 runs them one after another with live output.
# A job is a subshell started without || so set -e still applies inside it.
start_one() {
    ( run_one "$@" ) >"$tmp/$1.log" 2>&1 &
    e2e_pids="$e2e_pids $!"
}
run_configs() {
    if [ "${E2E_SERIAL:-}" = 1 ]; then
        run_one aper-no-oer -no-gen-OER
        run_one aper-oer
        run_one aper-jer -no-gen-OER -gen-JER
        return 0
    fi
    echo "run-e2e: running aper-no-oer, aper-oer and aper-jer in parallel (E2E_SERIAL=1 for serial)"
    start_one aper-no-oer -no-gen-OER
    pid1=$!
    start_one aper-oer
    pid2=$!
    start_one aper-jer -no-gen-OER -gen-JER
    pid3=$!
    rc1=0; rc2=0; rc3=0
    wait $pid1 || rc1=$?
    wait $pid2 || rc2=$?
    wait $pid3 || rc3=$?
    e2e_pids=
    failed=
    for cfg in "aper-no-oer $rc1" "aper-oer $rc2" "aper-jer $rc3"; do
        set -- $cfg
        if [ "$2" = 0 ]; then
            if [ "${GITHUB_ACTIONS:-}" = true ]; then echo "::group::run-e2e: $1 (passed)"; fi
            echo "===== run-e2e: $1: log ====="
            cat "$tmp/$1.log"
            echo "===== run-e2e: $1: passed ====="
            if [ "${GITHUB_ACTIONS:-}" = true ]; then echo "::endgroup::"; fi
        else
            echo "===== run-e2e: $1: log ====="
            cat "$tmp/$1.log"
            echo "===== run-e2e: $1: FAILED (exit $2) ====="
            failed="$failed $1"
        fi
    done
    if [ -n "$failed" ]; then
        echo "run-e2e: FAILED config(s):$failed" >&2
        return 1
    fi
}
run_configs

# Test 495 also defines Holder, so generate it separately from bits.asn.
(
    work="$tmp/alt495"
    mkdir -p "$work/c"
    cd "$work"
    env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
        -findirect-choice -fno-include-deps -gen-PER -pdu=auto -D c -Fgo=go \
        "$repo/tests/tests-asn1c-compiler/495-ioc-same-type-diff-constr-OK.asn1" \
        >asn1c.log 2>&1 || { cat asn1c.log >&2; exit 1; }
    cp "$here/e2e/1029_495_alt_test.go" go/
    cd "$work/go"
    go test -count=1 -v .
)
# Two modules importing each other must be rejected before any Go is written.
run_cycle() {
    work="$tmp/cycle"
    mkdir -p "$work/c"
    echo "== run-e2e: import cycle (expect exit 70) =="
    rc=0
    (
        cd "$here/e2e/cycle" || exit 1
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/gen" mod-a.asn mod-b.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ]; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: cycle case exited $rc, want 70" >&2
        return 1
    fi
    if ! grep -q 'asn1cgo: Go package import cycle: mod_a -> mod_b -> mod_a' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: cycle message missing" >&2
        return 1
    fi
    if [ -e "$work/gen" ]; then
        echo "run-e2e: cycle case wrote Go output" >&2
        return 1
    fi
}

# Three modules that use each other's types make a Go import cycle that no
# home of a parameterized instance avoids (row 438): refused before any Go is
# written, with the whole cycle named.
run_cycle3() {
    work="$tmp/cycle3"
    mkdir -p "$work/c"
    echo "== run-e2e: import cycle of three modules (expect exit 70) =="
    rc=0
    (
        cd "$here/e2e/cycle" || exit 1
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/gen" 849-home-cycle.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ]; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: cycle3 case exited $rc, want 70" >&2
        return 1
    fi
    if ! grep -q 'asn1cgo: Go package import cycle: g849a -> g849b -> g849c -> g849a' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: cycle3 message missing" >&2
        return 1
    fi
    if [ -e "$work/gen" ]; then
        echo "run-e2e: cycle3 case wrote Go output" >&2
        return 1
    fi
}

# A PDU whose DecodeJER<T> name equals another PDU's Decode<T>: fine without
# -gen-JER, refused (exit 70) with it.
run_jer_clash() {
    work="$tmp/jerclash"
    mkdir -p "$work/c" "$work/c2"
    echo "== run-e2e: DecodeJER name clash =="
    cat >"$work/jc.asn" <<'EOS'
JC DEFINITIONS AUTOMATIC TAGS ::= BEGIN
X ::= SEQUENCE { a INTEGER }
JERX ::= SEQUENCE { b BOOLEAN }
END
EOS
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" jc.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: plain run failed" >&2; return 1; }
    ( cd "$work/go" && export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" && go build ./... ) || return 1
    rc=0
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER -gen-JER \
            -pdu=auto -D "$work/c2" -Fgo="$work/go2" jc.asn
    ) >"$work/asn1c2.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ] || ! grep -q 'collision in module.*DecodeJERX' "$work/asn1c2.log"; then
        cat "$work/asn1c2.log" >&2
        echo "run-e2e: -gen-JER clash: exit $rc, want 70 naming DecodeJERX" >&2
        return 1
    fi
}

# A PDU whose DecodeUPER<T> name equals another PDU's Decode<T> (X and
# UPERX: DecodeUPERX twice) is refused (exit 70) before any Go is written.
run_uper_clash() {
    work="$tmp/uperclash"
    mkdir -p "$work/c"
    echo "== run-e2e: DecodeUPER name clash =="
    cat >"$work/uc.asn" <<'EOS'
UC DEFINITIONS AUTOMATIC TAGS ::= BEGIN
X ::= SEQUENCE { a INTEGER }
UPERX ::= SEQUENCE { b BOOLEAN }
END
EOS
    rc=0
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" uc.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ] || ! grep -q 'collision in module UC: DecodeUPERX' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: DecodeUPER clash: exit $rc, want 70 naming DecodeUPERX" >&2
        return 1
    fi
    if [ -e "$work/go" ]; then
        echo "run-e2e: DecodeUPER clash wrote Go output" >&2
        return 1
    fi
}

# The constructor New<T> of a struct with DEFAULT members is a package-level
# name: a type named New<T> next to it is refused (exit 70) before any Go is
# written.
run_ctor_clash() {
    work="$tmp/ctorclash"
    mkdir -p "$work/c"
    echo "== run-e2e: New<T> name clash =="
    cat >"$work/cc.asn" <<'EOS'
CC DEFINITIONS AUTOMATIC TAGS ::= BEGIN
X ::= SEQUENCE { a INTEGER (0..7) DEFAULT 3 }
NewX ::= SEQUENCE { b BOOLEAN }
END
EOS
    rc=0
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" cc.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ] || ! grep -q 'collision in module CC: NewX <- X (constructor)' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: New<T> clash: exit $rc, want 70 naming NewX" >&2
        return 1
    fi
    if [ -e "$work/go" ]; then
        echo "run-e2e: New<T> clash wrote Go output" >&2
        return 1
    fi
}

# -pdu selects the PDU types that get Encode/Decode functions, as it selects
# the C PDU table: no -pdu option acts as -pdu=auto, and each -pdu=<Type>
# adds that type. A type defined as an instance of a parameterized type
# (Inst ::= T{INTEGER}) has functions of its own (DecodeInst).
run_pdu_select() {
    echo "== run-e2e: -pdu=<Type> selection =="
    cat >"$tmp/pdusel.asn" <<'EOS'
PS DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Msg ::= SEQUENCE { id INTEGER (0..255), inner Inner, ... }
Inner ::= SEQUENCE { x BOOLEAN }
Other-PDU ::= CHOICE { a INTEGER, b NULL }
T{X} ::= SEQUENCE { v X }
Inst ::= T{INTEGER}
END
EOS
    for sel in "none:DecodeMsg DecodeOtherPDU DecodeInst:DecodeInner DecodeTP0" \
               "-pdu=Inner:DecodeInner DecodeUPERInner:DecodeMsg DecodeOtherPDU" \
               "-pdu=Inner -pdu=Other-PDU:DecodeInner DecodeOtherPDU:DecodeMsg" \
               "-pdu=auto -pdu=Inner:DecodeMsg DecodeOtherPDU DecodeInner:"; do
        opts=${sel%%:*}; rest=${sel#*:}; want=${rest%%:*}; nowant=${rest#*:}
        [ "$opts" = none ] && opts=
        work="$tmp/pdusel/$(echo "x$opts" | tr -c 'A-Za-z0-9\n' _)"
        mkdir -p "$work/c"
        (
            cd "$work" || exit 1
            # shellcheck disable=SC2086
            ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                $opts -D "$work/c" -Fgo="$work/go" "$tmp/pdusel.asn"
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: -pdu selection [$opts]: asn1c failed" >&2; return 1; }
        for f in $want; do
            grep -q "^func $f(" "$work/go/ps/glue.go" || { echo "run-e2e: -pdu selection [$opts]: no $f" >&2; return 1; }
        done
        for f in $nowant; do
            if grep -q "^func $f(" "$work/go/ps/glue.go"; then
                echo "run-e2e: -pdu selection [$opts]: unexpected $f" >&2; return 1
            fi
        done
        (
            cd "$work/go" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go build ./...
        ) || { echo "run-e2e: -pdu selection [$opts]: go build failed" >&2; return 1; }
    done
    work="$tmp/pdusel/inst"
    mkdir -p "$work/c"
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=Inst -D "$work/c" -Fgo="$work/go" "$tmp/pdusel.asn"
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: -pdu=Inst: asn1c failed" >&2; return 1; }
    for f in DecodeInst DecodeUPERInst; do
        grep -q "^func $f(" "$work/go/ps/glue.go" || { echo "run-e2e: -pdu=Inst: no $f" >&2; return 1; }
    done
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go build ./...
    ) || { echo "run-e2e: -pdu=Inst: go build failed" >&2; return 1; }
}

# An open type whose object set has no object (`ExtIEs IE ::= { ... }`, the
# usual extension container) made asn1c crash in the Go pass. Such a value
# union has only its Present field; a message without such values encodes
# and decodes, and one with a value fails to encode.
run_empty_object_set() {
    echo "== run-e2e: empty object set =="
    work="$tmp/emptyset"
    mkdir -p "$work/c"
    cat >"$work/emptyset.asn" <<'EOS'
ES DEFINITIONS AUTOMATIC TAGS ::= BEGIN
IE ::= CLASS { &id INTEGER (0..65535) UNIQUE, &Value } WITH SYNTAX { ID &id TYPE &Value }
Field {IE : Set} ::= SEQUENCE { id IE.&id ({Set}), value IE.&Value ({Set}{@id}) }
Container {IE : Set} ::= SEQUENCE (SIZE (1..4)) OF Field {{Set}}
ExtIEs IE ::= { ... }
Direct ::= SEQUENCE { id IE.&id ({ExtIEs}), value IE.&Value ({ExtIEs}{@id}) }
Msg ::= SEQUENCE { a INTEGER (0..7), ext Container {{ExtIEs}} OPTIONAL, d SEQUENCE (SIZE (0..2)) OF Direct, ... }
END
EOS
    cat >"$work/emptyset_test.go" <<'EOS'
package e2e

import (
	"testing"

	es "asn1cgo.test/go/es"
)

func TestEmptyObjectSet(t *testing.T) {
	m := &es.Msg{A: 5}
	b, err := m.Encode()
	if err != nil {
		t.Fatal(err)
	}
	d, err := es.DecodeMsg(b)
	if err != nil || d.A != 5 || d.Ext != nil || len(d.D) != 0 {
		t.Fatalf("%+v %v", d, err)
	}
	m.D = []es.Direct{{Id: 1}}
	if _, err := m.Encode(); err == nil {
		t.Fatal("a value of an empty object set encoded")
	}
}
EOS
    (
        cd "$work" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" "$work/emptyset.asn"
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: empty object set: asn1c failed" >&2; return 1; }
    cp "$work/emptyset_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 .
    ) || { echo "run-e2e: empty object set: go test failed" >&2; return 1; }
}

# asn1c -fopen-type-unknown: a module (e2e/otunknown.asn) decodes the
# encodings of ids and procedures that its newer version (otunknown-peer.asn,
# no flag) added, as the Unknown alternative, and encodes them back
# unchanged. The peer tree checks that it still encodes the vectors
# (otunknown_vectors_test.go). Without the flag the module builds too and
# has no Unknown alternative.
run_open_type_unknown() {
    echo "== run-e2e: -fopen-type-unknown =="
    for side in peer:otunknown-peer.asn:-gen-JER known:otunknown.asn:"-gen-JER -fopen-type-unknown" clash:otunknown2.asn:"-gen-JER -fopen-type-unknown" plain:otunknown.asn:-gen-JER gpeer:gounknown-peer.asn:-gen-JER gknown:gounknown.asn:"-gen-JER -fopen-type-unknown" gplain:gounknown.asn:-gen-JER; do
        label=${side%%:*}; rest=${side#*:}; asn=${rest%%:*}; opts=${rest#*:}
        work="$tmp/otunknown/$label"
        mkdir -p "$work/c"
        (
            cd "$here/e2e" || exit 1
            # shellcheck disable=SC2086
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                $opts -pdu=auto -D "$work/c" -Fgo="$work/go" "$asn"
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: -fopen-type-unknown [$label]: asn1c failed" >&2; return 1; }
        case $label in
        peer)  cp "$here/e2e/otunknown_peer_test.go" "$here/e2e/otunknown_vectors_test.go" "$work/go/" ;;
        known) cp "$here/e2e/otunknown_test.go" "$here/e2e/otunknown_vectors_test.go" "$work/go/" ;;
        clash) cp "$here/e2e/otunknown2_test.go" "$work/go/" ;;
        gpeer) cp "$here/e2e/gounknown_peer_test.go" "$here/e2e/gounknown_vectors_test.go" "$work/go/" ;;
        gknown) cp "$here/e2e/gounknown_test.go" "$here/e2e/gounknown_vectors_test.go" "$here/e2e/gounknown_list_test.go" "$work/go/" ;;
        gplain)
            if grep -q 'OpenTypeRaw' "$work/go/gounknown/types.go"; then
                echo "run-e2e: -fopen-type-unknown: Unknown alternative without the flag (group)" >&2
                return 1
            fi ;;
        plain)
            if grep -q 'OpenTypeRaw' "$work/go/otunknown/types.go"; then
                echo "run-e2e: -fopen-type-unknown: Unknown alternative without the flag" >&2
                return 1
            fi ;;
        esac
        (
            cd "$work/go" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ] && [ "$label" != plain ] && [ "$label" != gplain ]; then
                go_test_asan .
            fi
        ) || { echo "run-e2e: -fopen-type-unknown [$label]: go test failed" >&2; return 1; }
    done
}

# asn1c -fopen-type-unknown over an extensible CHOICE: a module
# (e2e/cunknown.asn) decodes the alternatives that its newer version
# (cunknown-peer.asn, no flag) added as the Unknown alternative and encodes
# them back unchanged with the same codec; the same module without the flag
# skips them (a value with no alternative). The peer tree checks that it
# still encodes the vectors (cunknown_vectors_test.go).
run_choice_unknown() {
    echo "== run-e2e: -fopen-type-unknown (CHOICE) =="
    for side in peer:cunknown-peer.asn:-gen-JER known:cunknown.asn:"-gen-JER -fopen-type-unknown" plain:cunknown.asn:-gen-JER; do
        label=${side%%:*}; rest=${side#*:}; asn=${rest%%:*}; opts=${rest#*:}
        work="$tmp/cunknown/$label"
        mkdir -p "$work/c"
        (
            cd "$here/e2e" || exit 1
            # shellcheck disable=SC2086
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                $opts -pdu=auto -D "$work/c" -Fgo="$work/go" "$asn"
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: -fopen-type-unknown (CHOICE) [$label]: asn1c failed" >&2; return 1; }
        case $label in
        peer)  cp "$here/e2e/cunknown_peer_test.go" "$here/e2e/cunknown_vectors_test.go" "$work/go/" ;;
        known) cp "$here/e2e/cunknown_test.go" "$here/e2e/cunknown_vectors_test.go" "$work/go/" ;;
        plain)
            if grep -q 'ChoiceUnknown' "$work/go/cunknown/types.go"; then
                echo "run-e2e: -fopen-type-unknown (CHOICE): Unknown alternative without the flag" >&2
                return 1
            fi
            cp "$here/e2e/cunknown_plain_test.go" "$here/e2e/cunknown_vectors_test.go" "$work/go/" ;;
        esac
        (
            cd "$work/go" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ] && [ "$label" != plain ]; then
                go_test_asan .
            fi
        ) || { echo "run-e2e: -fopen-type-unknown (CHOICE) [$label]: go test failed" >&2; return 1; }
    done
}

# With -Fgo a failed run leaves -D as it was: a Go refusal after the C pass
# (the -gen-JER name clash) and a C-pass failure (a directory where a .c file
# goes) restore every replaced file and remove every created one; a
# successful run leaves no backup files behind.
run_post_c_restore() {
    work="$tmp/restore"
    mkdir -p "$work/c"
    echo "== run-e2e: failed run restores -D =="
    cat >"$work/jc.asn" <<'EOS'
JC DEFINITIONS AUTOMATIC TAGS ::= BEGIN
X ::= SEQUENCE { a INTEGER }
JERX ::= SEQUENCE { b BOOLEAN }
END
EOS
    gen() {
        (
            cd "$work"
            ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                -pdu=auto -D "$work/c" -Fgo="$work/go" "$@" jc.asn
        ) >"$work/asn1c.log" 2>&1
    }
    snap() {
        ( cd "$1" && find . ! -path . -printf '%p %y %s %T@ %l\n' | sort \
          && find . -type f -exec cksum {} + | sort -k3 )
    }
    printf 'keep\n' >"$work/c/user-file.txt"
    gen || { cat "$work/asn1c.log" >&2; echo "run-e2e: restore: first run failed" >&2; return 1; }
    printf '/* local edit */\n' >>"$work/c/X.c"
    find "$work/c" "$work/go" -exec touch -h -d '2001-01-01 00:00:00' {} +
    snap "$work/c" >"$work/c.0"
    snap "$work/go" >"$work/go.0"
    for case in jer dir; do
        rc=0
        if [ $case = jer ]; then
            gen -gen-JER || rc=$?
        else
            rm "$work/c/JERX.c"
            mkdir "$work/c/JERX.c"
            snap "$work/c" >"$work/c.0"
            gen || rc=$?
        fi
        if [ "$rc" != 70 ] || ! grep -qF 'was restored' "$work/asn1c.log"; then
            cat "$work/asn1c.log" >&2
            echo "run-e2e: restore ($case): exit $rc, want 70 and 'was restored'" >&2
            return 1
        fi
        snap "$work/c" >"$work/c.1"
        snap "$work/go" >"$work/go.1"
        if ! cmp -s "$work/c.0" "$work/c.1" || ! cmp -s "$work/go.0" "$work/go.1"; then
            diff "$work/c.0" "$work/c.1" >&2 || :
            diff "$work/go.0" "$work/go.1" >&2 || :
            echo "run-e2e: restore ($case): -D or the Go tree changed" >&2
            return 1
        fi
    done
    rmdir "$work/c/JERX.c"
    gen || { cat "$work/asn1c.log" >&2; echo "run-e2e: restore: last run failed" >&2; return 1; }
    if [ -n "$(ls -A "$work/c" | grep -F '.asn1c-bak.')" ] \
       || [ "$(cat "$work/c/user-file.txt")" != keep ]; then
        ls -A "$work/c" >&2
        echo "run-e2e: restore: backups left behind or a user file changed" >&2
        return 1
    fi
}

# Output directory safety with -Fgo: a -D that is the -Fgo directory or
# inside it is refused before the C pass; a regenerated Go tree keeps its
# directory permissions; backup files left by a killed run stop the next run
# (-D untouched); two runs writing the same -D and -Fgo at the same time are
# serialised, so each leaves a consistent C + Go generation.
run_outdir_safety() {
    work="$tmp/outsafe"
    mkdir -p "$work"
    echo "== run-e2e: output directory safety =="
    gen() {
        dir=$1; spec=$2; shift 2
        (
            cd "$work/$dir"
            ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                -pdu=all "$@" "$spec"
        )
    }
    for rev in 1 2; do
        {
            echo "Many DEFINITIONS AUTOMATIC TAGS ::= BEGIN"
            i=0
            while [ $i -lt 40 ]; do
                if [ $rev = 2 ]; then
                    echo "Item$i ::= SEQUENCE { a INTEGER (0..255), newField BOOLEAN }"
                else
                    echo "Item$i ::= SEQUENCE { a INTEGER (0..255) }"
                fi
                i=$((i + 1))
            done
            echo "END"
        } >"$work/rev$rev.asn"
    done

    # overlapping directories
    while IFS='|' read -r name d g; do
        mkdir -p "$work/$name/$d"
        printf 'keep\n' >"$work/$name/$d/keep.txt"
        rc=0
        gen "$name" "$work/rev1.asn" -D "$d" -Fgo="$g" >"$work/$name.log" 2>&1 || rc=$?
        if [ "$rc" != 70 ] || ! grep -qF 'use separate directories' "$work/$name.log" \
           || [ "$(ls -A "$work/$name/$d")" != keep.txt ]; then
            cat "$work/$name.log" >&2
            echo "run-e2e: overlap $name (-D $d -Fgo=$g): exit $rc, want 70 and -D untouched" >&2
            return 1
        fi
    done <<'EOT'
same|out|out
dotted|out|./out/.
inside|go/c|go
EOT

    # permissions of a regenerated tree
    mkdir -p "$work/perm/c"
    gen perm "$work/rev1.asn" -D c -Fgo=gen >"$work/perm.log" 2>&1 || { cat "$work/perm.log" >&2; return 1; }
    chmod 750 "$work/perm/gen"
    gen perm "$work/rev2.asn" -D c -Fgo=gen >"$work/perm.log" 2>&1 || { cat "$work/perm.log" >&2; return 1; }
    # POSIX directory modes mean nothing on Windows: not checked there.
    if [ "$goos" != windows ] && [ "$(stat -c %a "$work/perm/gen")" != 750 ]; then
        echo "run-e2e: regenerated Go tree mode $(stat -c %a "$work/perm/gen"), want 750" >&2
        return 1
    fi

    # backups of a killed run
    printf 'old\n' >"$work/perm/c/.Item0.c.asn1c-bak.1.0"
    ls -lA --time-style=+%s "$work/perm/c" >"$work/perm.0"
    rc=0
    gen perm "$work/rev1.asn" -D c -Fgo=gen >"$work/perm.log" 2>&1 || rc=$?
    ls -lA --time-style=+%s "$work/perm/c" >"$work/perm.1"
    if [ "$rc" != 70 ] || ! grep -qF 'backup files of a run that was killed' "$work/perm.log" \
       || ! cmp -s "$work/perm.0" "$work/perm.1"; then
        cat "$work/perm.log" >&2
        echo "run-e2e: stale backup: exit $rc, want 70 and -D untouched" >&2
        return 1
    fi
    rm "$work/perm/c/.Item0.c.asn1c-bak.1.0"

    # concurrent runs on the same -D and -Fgo
    mkdir -p "$work/conc/c"
    gen conc "$work/rev1.asn" -D c -Fgo=gen >"$work/conc.log" 2>&1 || { cat "$work/conc.log" >&2; return 1; }
    for round in 1 2 3; do
        rc1=0; rc2=0
        gen conc "$work/rev1.asn" -D c -Fgo=gen >"$work/conc1.log" 2>&1 & p1=$!
        gen conc "$work/rev2.asn" -D c -Fgo=gen >"$work/conc2.log" 2>&1 & p2=$!
        wait $p1 || rc1=$?
        wait $p2 || rc2=$?
        nc=$(grep -l newField "$work"/conc/c/Item*.h | wc -l)
        ns=$(grep -l newField "$work"/conc/gen/internal/cspec/Item*.h | wc -l)
        ng=$(grep -c NewField "$work/conc/gen/many/types.go" || :)
        if [ "$rc1" != 0 ] || [ "$rc2" != 0 ] || [ "$nc" != "$ns" ] \
           || [ "$nc" != "$ng" ] || { [ "$nc" != 0 ] && [ "$nc" != 40 ]; }; then
            cat "$work/conc1.log" "$work/conc2.log" >&2
            echo "run-e2e: concurrent round $round: rc $rc1/$rc2, newField in C $nc, cspec $ns, Go $ng (want 0 or 40, all equal)" >&2
            return 1
        fi
    done
}

# A one-way import between two modules still generates and builds.
run_oneway() {
    work="$tmp/oneway"
    mkdir -p "$work/c"
    echo "== run-e2e: one-way import =="
    (
        cd "$here/e2e/oneway" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" mod-a.asn mod-b.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: asn1c failed" >&2; return 1; }
    (
        cd "$work/go"
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types"
        go build ./...
    )
}

# A DEFAULT form the C generator gives no default callbacks for (a CHOICE
# value inside a SEQUENCE value that names no alternative) is rejected by the
# pre-flight: exit 70, the reason named, and neither the C tree nor the Go tree
# written.
run_unsupported_default() {
    work="$tmp/unsupported-default"
    mkdir -p "$work/c"
    echo "== run-e2e: unsupported DEFAULT (expect exit 70, before the C pass) =="
    rc=0
    (
        cd "$here/e2e" || exit 1
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/gen" default-unsupported.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" != 70 ]; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: unsupported-DEFAULT case exited $rc, want 70" >&2
        return 1
    fi
    if ! grep -q 'asn1cgo: DEFAULT member Holder.p is out of model.*`q. is not an alternative of the CHOICE' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: unsupported-DEFAULT diagnostic missing" >&2
        return 1
    fi
    if [ -n "$(ls -A "$work/c")" ] || [ -e "$work/gen" ]; then
        echo "run-e2e: unsupported-DEFAULT case wrote output" >&2
        return 1
    fi
    # A constructed DEFAULT that names the wrong members is refused by the
    # fixer (X.680 25.12, 25.20), exit 65, with the reason of the value
    # assignments; nothing is written.
    while IFS='|' read -r label member want; do
        w="$tmp/unsupported-default-$label"
        mkdir -p "$w/c"
        cat >"$w/spec.asn" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Pt ::= SEQUENCE { x INTEGER (0..255), y INTEGER (0..255) DEFAULT 7 }
T ::= SEQUENCE { $member, z BOOLEAN }
END
EOT
        rc=0
        (
            cd "$w" || exit 1
            ASN1CGO_GO_MODULE_PREFIX=example.com "$tmp/bin/asn1c" \
                -S "$repo/skeletons" -gen-PER -no-gen-OER -pdu=auto \
                -D "$w/c" -Fgo="$w/gout" spec.asn
        ) >"$w/asn1c.log" 2>&1 || rc=$?
        if [ "$rc" != 65 ] || ! grep -qF "is not a value of its type: $want" "$w/asn1c.log" \
           || grep -q 'asn1cgo:' "$w/asn1c.log"; then
            cat "$w/asn1c.log" >&2
            echo "run-e2e: DEFAULT case '$label' (rc $rc) lacks: $want" >&2
            return 1
        fi
        if [ -n "$(ls -A "$w/c")" ] || [ -e "$w/gout" ]; then
            echo "run-e2e: DEFAULT case '$label' wrote output" >&2
            return 1
        fi
    done <<'EOT'
unknown|u Pt DEFAULT { q 1 }|"q" is not a component of the type (X.680 25.20)
order|o Pt DEFAULT { y 2, x 1 }|the component "x" is not in the order of the type (X.680 25.20)
twice|d Pt DEFAULT { x 1, x 2 }|the component "x" has two values (X.680 25.20)
missing|m Pt DEFAULT { y 2 }|the component "x" has no value (X.680 25.20)
EOT
    for label_spec in \
        'cont-oct|o OCTET STRING (CONTAINING UTF8String) DEFAULT CONTAINING "x"|o' \
        'cont-bit|b BIT STRING (CONTAINING BOOLEAN) DEFAULT CONTAINING TRUE|b'; do
        IFS='|' read -r label member fld <<EOT
$label_spec
EOT
        w="$tmp/unsupported-default-$label"
        mkdir -p "$w/c"
        cat >"$w/spec.asn" <<EOT
M DEFINITIONS AUTOMATIC TAGS ::= BEGIN
T ::= SEQUENCE { $member, z BOOLEAN }
END
EOT
        rc=0
        (
            cd "$w" || exit 1
            ASN1CGO_GO_MODULE_PREFIX=example.com "$tmp/bin/asn1c" \
                -S "$repo/skeletons" -gen-PER -no-gen-OER -pdu=auto \
                -D "$w/c" -Fgo="$w/gout" spec.asn
        ) >"$w/asn1c.log" 2>&1 || rc=$?
        if [ "$rc" != 70 ] || ! grep -q "asn1cgo: DEFAULT member T\.$fld is out of model.*CONTAINING DEFAULT value" "$w/asn1c.log"; then
            cat "$w/asn1c.log" >&2
            echo "run-e2e: DEFAULT case '$label' (rc $rc) failed" >&2
            return 1
        fi
        if [ -n "$(ls -A "$w/c")" ] || [ -e "$w/gout" ]; then
            echo "run-e2e: DEFAULT case '$label' wrote output" >&2
            return 1
        fi
    done
}

# A bare -Fgo basename that is a standard-library top-level element (and no
# ASN1CGO_GO_MODULE_PREFIX) would put the generated imports inside the stdlib
# tree: rejected by the pre-flight, exit 70, -D untouched, no Go tree. With a
# prefix the same directory is fine and builds; a non-colliding basename needs
# no prefix.
run_stdlib_collision() {
    echo "== run-e2e: stdlib module-path collision =="
    for b in go net; do
        work="$tmp/collide-$b"
        mkdir -p "$work/c"
        printf 'sentinel\n' >"$work/c/keep.c"
        touch -d '2001-01-01 00:00:00' "$work/c/keep.c"
        m0=$(stat -c %Y "$work/c/keep.c")
        rc=0
        (
            cd "$here/e2e" || exit 1
            env -u ASN1CGO_GO_MODULE_PREFIX \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                -pdu=auto -D "$work/c" -Fgo="$work/$b" ex.asn
        ) >"$work/asn1c.log" 2>&1 || rc=$?
        if [ "$rc" != 70 ]; then
            cat "$work/asn1c.log" >&2
            echo "run-e2e: collision '$b' exited $rc, want 70" >&2
            return 1
        fi
        if ! grep -q "asn1cgo: go module path '$b' collides with the Go standard library; set ASN1CGO_GO_MODULE_PREFIX or rename the -Fgo directory" "$work/asn1c.log"; then
            cat "$work/asn1c.log" >&2
            echo "run-e2e: collision '$b' message missing" >&2
            return 1
        fi
        if [ "$(ls -A "$work/c" | tr '\n' ' ')" != "keep.c " ] \
           || [ "$(cat "$work/c/keep.c")" != sentinel ] \
           || [ "$(stat -c %Y "$work/c/keep.c")" != "$m0" ]; then
            echo "run-e2e: collision '$b': -D was modified" >&2
            return 1
        fi
        if [ -e "$work/$b" ]; then
            echo "run-e2e: collision '$b': Go tree was created" >&2
            return 1
        fi
    done

    # With a prefix: -Fgo=.../go is accepted and builds.
    work="$tmp/collide-prefixed"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" ex.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: prefixed go dir rejected" >&2; return 1; }
    (
        cd "$work/go"
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types"
        go build ./...
    )

    # No prefix, non-colliding basename: accepted (the module is just "mymod").
    work="$tmp/collide-ok"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env -u ASN1CGO_GO_MODULE_PREFIX \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
            -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/mymod" ex.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: -Fgo=mymod rejected" >&2; return 1; }
    [ -f "$work/mymod/go.mod" ] || { echo "run-e2e: -Fgo=mymod wrote no go.mod" >&2; return 1; }
}

# A -Fgo target that cannot be staged (a regular file, or a path through a
# regular file) is rejected by the pre-flight: exit 70, -D untouched.
run_outdir_unusable() {
    echo "== run-e2e: unusable -Fgo target (expect exit 70, before the C pass) =="
    work="$tmp/outdir-unusable"
    mkdir -p "$work/c"
    printf 'sentinel\n' >"$work/c/keep.c"
    touch -d '2001-01-01 00:00:00' "$work/c/keep.c"
    m0=$(stat -c %Y "$work/c/keep.c")
    printf 'file\n' >"$work/afile"
    # MSYS2 cannot convert a path running through a regular file and passes it
    # on unchanged, so convert the existing directory and append the target.
    wnat=$(nat "$work")
    while IFS='|' read -r target want; do
        rc=0
        (
            cd "$here/e2e" || exit 1
            ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test "$tmp/bin/asn1c" \
                -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
                -findirect-choice -fno-include-deps -gen-PER -pdu=auto \
                -D "$work/c" -Fgo="$wnat/$target" ex.asn
        ) >"$work/asn1c.log" 2>&1 || rc=$?
        if [ "$rc" != 70 ] || ! grep -qF "$want" "$work/asn1c.log" \
           || ! grep -qF 'no C output was written' "$work/asn1c.log"; then
            cat "$work/asn1c.log" >&2
            echo "run-e2e: -Fgo=$target (rc $rc) lacks: $want" >&2
            return 1
        fi
        if [ "$(ls -A "$work/c" | tr '\n' ' ')" != "keep.c " ] \
           || [ "$(cat "$work/c/keep.c")" != sentinel ] \
           || [ "$(stat -c %Y "$work/c/keep.c")" != "$m0" ]; then
            echo "run-e2e: -Fgo=$target: -D was modified" >&2
            return 1
        fi
    done <<'EOT'
afile|asn1cgo: -Fgo target exists and is not a directory
afile/go|asn1cgo: cannot stat -Fgo target
afile/sub/go|asn1cgo: cannot stat -Fgo target
EOT
    if [ -n "$(ls -A "$work" | grep -v -x -e c -e afile -e asn1c.log)" ]; then
        echo "run-e2e: unusable -Fgo target left files behind" >&2
        return 1
    fi
}

# The hard-coded stdlib name table must match the local toolchain.
run_stdlib_names_drift() {
    rc=0
    sh "$here/run-stdlib-names.sh" || rc=$?
    [ "$rc" = 0 ] || [ "$rc" = 77 ] || { echo "run-e2e: stdlib name table drift" >&2; return 1; }
}

# Fetch mode (default go.mod, no replace) against a file:// GOPROXY.
run_rt_fetch() {
    rc=0
    sh "$here/run-rt-fetch.sh" || rc=$?
    [ "$rc" = 0 ] || [ "$rc" = 77 ] || { echo "run-e2e: rt fetch-mode test failed" >&2; return 1; }
}

# rt C files must match skeletons/ and compile warning-free under -pthread.
run_rt_skeleton_sync() {
    rc=0
    sh "$here/run-rt-skeleton-sync.sh" || rc=$?
    [ "$rc" = 0 ] || [ "$rc" = 77 ] || { echo "run-e2e: rt/skeleton sync check failed" >&2; return 1; }
}

# The Go name of an instance of a parameterized type that two modules both
# define is built from the module name (MA353PairP0): a type of that Go name
# written another way, or an inline type that gets it, is refused (exit 70)
# before any Go is written, as the C name clash is (KNOWN-ISSUES row 290).
run_param_instance_clash() {
    echo "== run-e2e: parameterized instance Go name clash =="
    n=0
    for shape in 'MA353Pair-P0 ::= INTEGER' 'MA353 ::= SEQUENCE { pairP0 SEQUENCE { z BOOLEAN } }'; do
        n=$((n + 1))
        work="$tmp/paramclash$n"
        mkdir -p "$work/c"
        cat >"$work/pc.asn" <<EOS
MA353 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Pair { T } ::= SEQUENCE { a T, b T }
A ::= Pair { BOOLEAN }
$shape
END
MB353 DEFINITIONS AUTOMATIC TAGS ::= BEGIN
Pair { T } ::= SEQUENCE { c T, d T }
B ::= Pair { INTEGER }
END
EOS
        rc=0
        (
            cd "$work" || exit 1
            ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                -fcompound-names -findirect-choice -fno-include-deps -gen-PER \
                -pdu=auto -D "$work/c" -Fgo="$work/go" pc.asn
        ) >"$work/asn1c.log" 2>&1 || rc=$?
        if [ "$rc" != 70 ] || ! grep -q 'collision in module MA353: MA353PairP0' "$work/asn1c.log"; then
            cat "$work/asn1c.log" >&2
            echo "run-e2e: instance name clash ($shape): exit $rc, want 70 naming MA353PairP0" >&2
            return 1
        fi
        if [ -e "$work/go" ]; then
            echo "run-e2e: instance name clash wrote Go output" >&2
            return 1
        fi
    done
}

# A table whose composite id has a REAL member written in base 2 needs
# -fwide-types (a REAL_t keeps the base, X.680 21.3 NOTE; a double has none):
# without it the Go run is refused with that message and writes no Go (run_wide_real
# below runs the selection from Go with -fwide-types).
# A recursive type with more references than its module has types, generated
# alone (in the main run the modules have thousands of types): the recursion
# and its depth guard must not be lost (926-many-refs-rec.asn).
run_many_refs_rec() {
    work="$tmp/manyrefs"
    mkdir -p "$work/c"
    echo "== run-e2e: recursion after many references, module alone =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" 926-many-refs-rec.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: many references: asn1c failed" >&2; return 1; }
    cp "$here/e2e/926_many_refs_rec_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 -v -run ManyRefsRecursionDepth .
    ) || { echo "run-e2e: many references: go test failed" >&2; return 1; }
}

run_wide_real_id() {
    work="$tmp/widereal"
    mkdir -p "$work/c"
    echo "== run-e2e: composite id with a base 2 REAL, no -fwide-types =="
    rc=0
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" realidwide.asn
    ) >"$work/asn1c.log" 2>&1 || rc=$?
    if [ "$rc" = 0 ] || ! grep -q 'use -fwide-types' "$work/asn1c.log"; then
        cat "$work/asn1c.log" >&2
        echo "run-e2e: base 2 REAL composite id: exit $rc, want a refusal naming -fwide-types" >&2
        return 1
    fi
    if [ -e "$work/go" ]; then
        echo "run-e2e: base 2 REAL composite id wrote Go output" >&2
        return 1
    fi
}

# -fwide-types: a REAL that no constraint narrows is a C REAL_t and the Go type
# holds its content octets ([]byte, rt.RealFromFloat64 and friends): members,
# list elements, CHOICE alternatives, OPTIONAL and DEFAULT REALs, REAL ids of
# tables (KNOWN-ISSUES row 305). widereal.asn has its own run (the other
# modules of the main run are generated without -fwide-types); the C converter
# built from the same C tree is the oracle of BER, DER, OER, PER, APER, XER and
# JER.
run_wide_real() {
    work="$tmp/widereal-go"
    mkdir -p "$work/c"
    echo "== run-e2e: -fwide-types REAL members and ids =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fwide-types -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" widereal.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: wide REAL: asn1c failed" >&2; return 1; }
    cp "$here/e2e/widereal_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: wide REAL: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./... || exit 1
        fi
        go test -race -count=1 -run 'WideReal' .
    ) || { echo "run-e2e: wide REAL: go test failed" >&2; return 1; }
}

# A REAL of base 10 values only is written in base 10 by the C code that Go
# calls (KNOWN-ISSUES row 572): realb10.asn.
run_real_base10() {
    work="$tmp/realb10-go"
    mkdir -p "$work/c"
    echo "== run-e2e: REAL of base 10 only =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER \
            -pdu=all -D "$work/c" -Fgo="$work/go" realb10.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: base 10 REAL: asn1c failed" >&2; return 1; }
    cp "$here/e2e/realb10_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: base 10 REAL: go test failed" >&2; return 1; }
}

run_class_field_default() {
    work="$tmp/class-field-dflt-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 286-class-field-default-OK (PER + JER) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            ../../../tests/tests-asn1c-compiler/286-class-field-default-OK.asn1
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: class-field-default: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1061_class_field_default_test.go" \
       "$here/e2e/1061_class_field_default_jer_test.go" \
       "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: class-field-default: go test failed" >&2; return 1; }
}

run_wide_enum() {
    work="$tmp/wide-enum-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1110-wide-enum (-fwide-types ENUMERATED) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fwide-types -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1110_wide_enum.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: wide-enum: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1110_wide_enum_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: wide-enum: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: wide-enum: go test failed" >&2; return 1; }
}

run_named_num_id() {
    work="$tmp/named-num-id-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1111-named-num-id (named-number IOC id) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1111_named_num_id.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: named-num-id: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1111_named_num_id_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: named-num-id: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: named-num-id: go test failed" >&2; return 1; }
}

run_zc_names_bits() {
    work="$tmp/zc-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1510-zc (enumerator names, padded named bits) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1510_zc.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: zc: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1510_zc_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: zc: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: zc: go test failed" >&2; return 1; }
}

run_xsize() {
    work="$tmp/xs-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1551-xsize (extensible SIZE, a value outside the root) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1551_xsize.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: xsize: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1551_xsize_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: xsize: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: xsize: go test failed" >&2; return 1; }
}

run_dopen() {
    work="$tmp/do-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1556-dopen (class field members next to an open type) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1556_dopen.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: dopen: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1556_dopen_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: dopen: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: dopen: go test failed" >&2; return 1; }
}

# Objects of one set in modules that give the same names different meanings.
run_open_type_modules() {
    work="$tmp/om-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1940-openmod (object types of modules with their own names) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1940_openmod.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: openmod: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1940_openmod_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: openmod: go test failed" >&2; return 1; }
}

run_go_small_shapes() {
    work="$tmp/gs-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2022-gosmall (named list elements, big values, alternatives with equal member names) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2022-gosmall.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: gosmall: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2022_gosmall_test.go" "$work/go/modulegosmallshapes/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: gosmall: go test failed" >&2; return 1; }
}

run_xml_names() {
    work="$tmp/xn-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2305-xmlnames (XER names of types named XML...) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2305-xmlnames.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: xmlnames: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2305_xml_names_test.go" "$work/go/modulexmltagnames/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: xmlnames: go test failed" >&2; return 1; }
}

run_defopen() {
    work="$tmp/do-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2306-defopen (component relation on a defined type of a type field, two modules) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2306-defopen.asn 2306-defopen-def.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: defopen: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2306_defopen_test.go" "$work/go/moduledefopen/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: defopen: go test failed" >&2; return 1; }
}

run_defrel() {
    work="$tmp/dr-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2350-defrel (component relation over the table constraint of a defined type, two modules) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2350-defrel.asn 2350-defrel-def.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: defrel: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2350_defrel_test.go" "$work/go/moduledefrel/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: defrel: go test failed" >&2; return 1; }
}

run_tables() {
    work="$tmp/tb-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2390-tables (several table constraints on one component) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2390-tables.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: tables: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2390_tables_test.go" "$work/go/moduletables/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: tables: go test failed" >&2; return 1; }
}

run_severalat() {
    work="$tmp/sa-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2401-several-at (a component relation with several \"@\") =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2401-several-at.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: several-at: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2401_several_at_test.go" "$work/go/moduleseveralat/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: several-at: go test failed" >&2; return 1; }
}

run_rows() {
    work="$tmp/rw-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2420-rows (rows without a value, value set fields) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2420-rows.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: rows: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2420_rows_test.go" "$work/go/modulerows/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: rows: go test failed" >&2; return 1; }
}

run_sets() {
    work="$tmp/es-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2424-sets (closed and extensible object sets) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2424-sets.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: sets: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2424_sets_test.go" "$work/go/m2424/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: sets: go test failed" >&2; return 1; }
}

run_object_types() {
    echo "== run-e2e: 2480 to 2543 (class fields in object types, objects with one id; SET OF DEFAULT; two tags; value set types; lists of other modules) =="
    for m in 2480-class-field-in-object-type-OK:2480_class_field_in_object_test.go:moduleclassfieldinobjecttype \
             2481-objects-with-one-id-OK:2481_one_id_test.go:moduleobjectswithoneid \
             2484-constructed-class-field-as-type-OK:2484_constructed_field_test.go:moduleconstructedclassfieldastype \
             2485-lists-of-class-field-elements-OK:2485_class_field_lists_test.go:modulelistsofclassfieldelements \
             2491-set-of-default-forms-OK:2491_set_of_default_test.go:modulesetofdefaultforms \
             2530-two-tags-OK:2530_two_tags_test.go:moduletwotags \
             2540-value-set-types-OK:2540_value_set_types_test.go:moduletestvaluesettypes \
             2543-foreign-list-element-OK:2543_foreign_list_element_test.go:moduletestforeignlistelement; do
        asn=${m%%:*}.asn1
        test=${m#*:}; test=${test%:*}
        pkg=${m##*:}
        work="$tmp/ot-go-$pkg"
        mkdir -p "$work/c"
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" \
            "$repo/tests/tests-asn1c-compiler/$asn" \
            >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: object types: asn1c failed" >&2; return 1; }
        cp "$here/e2e/$test" "$work/go/$pkg/"
        (
            cd "$work/go" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan ./...
            fi
        ) || { echo "run-e2e: object types: go test failed" >&2; return 1; }
    done
}

run_parameterized() {
    work="$tmp/po-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2440-parameterized (parameterized objects and object sets) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2440-parameterized.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: parameterized: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2440_parameterized_test.go" "$work/go/moduleparameterizedobjects/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: parameterized: go test failed" >&2; return 1; }
}

run_scoped_names() {
    work="$tmp/sn-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2442-names (names of a module) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2442-names.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: scoped names: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2442_names_test.go" "$work/go/modulescopednames/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: scoped names: go test failed" >&2; return 1; }
}

run_vset() {
    work="$tmp/vs-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2431-vset (a relation which refers to a value set field) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2431-vset.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: vset: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2431_vset_test.go" "$work/go/m2431/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: vset: go test failed" >&2; return 1; }
}

run_own() {
    work="$tmp/ou-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2433-own (a UNIQUE field of the constrained component) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2433-own.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: own: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2433_own_test.go" "$work/go/m2433/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: own: go test failed" >&2; return 1; }
}

run_nokey() {
    work="$tmp/nk-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2434-nokey (objects without the referenced field) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2434-nokey.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: nokey: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2434_nokey_test.go" "$work/go/m2434/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: nokey: go test failed" >&2; return 1; }
}

run_keyless() {
    work="$tmp/kl-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2435-keyless (open type keys some object lacks) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2435-keyless.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: keyless: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2435_keyless_test.go" "$work/go/m2435/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: keyless: go test failed" >&2; return 1; }
}

run_value_fields() {
    echo "== run-e2e: 2450-value-fields (value fields beside an open type) =="
    # without and with -fopen-type-unknown: each has its own test
    for unk in "" -fopen-type-unknown; do
        work="$tmp/vf-go$unk"
        mkdir -p "$work/c"
        (
            cd "$here/e2e" || exit 1
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" \
                -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
                -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
                $unk -pdu=all -D "$work/c" -Fgo="$work/go" 2450-value-fields.asn
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: value fields: asn1c failed" >&2; return 1; }
        if [ -n "$unk" ]; then
            cp "$here/e2e/2450_value_fields_test.go" "$work/go/m2450/"
        else
            cp "$here/e2e/2450_empty_set_test.go" "$work/go/m2450/"
        fi
        (
            cd "$work/go" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan ./...
            fi
        ) || { echo "run-e2e: value fields: go test failed" >&2; return 1; }
    done
}

run_values() {
    work="$tmp/vv-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2422-values (variable-type value members) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2422-values.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: values: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2422_values_test.go" "$work/go/modulevalues/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: values: go test failed" >&2; return 1; }
}

run_openvalue() {
    work="$tmp/ov-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2410-openvalue (an open type whose type nothing selects) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2410-openvalue.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: openvalue: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2410_openvalue_test.go" "$work/go/moduleopenvalue/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: openvalue: go test failed" >&2; return 1; }
}

run_mixedbase() {
    work="$tmp/mb-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2356-mixedbase (a REAL with base 10 and base 2 values) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2356-mixedbase.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: mixedbase: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2356_mixedbase_test.go" "$work/go/modulemixedbase/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: mixedbase: go test failed" >&2; return 1; }
}

run_fromobjects() {
    work="$tmp/fo-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 2382-fromobjects (ValueSetFromObjects) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2382-fromobjects.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: fromobjects: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2382_fromobjects_test.go" "$work/go/modulevaluesfromobjects/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: fromobjects: go test failed" >&2; return 1; }
}

run_pcycle() {
    work="$tmp/pc-go"
    mkdir -p "$work/c"
    echo "== run-e2e: 1557-pcycle (instances of parameterized types in a cycle) =="
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" \
            -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 1557_pcycle.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: pcycle: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1557_pcycle_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: pcycle: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: pcycle: go test failed" >&2; return 1; }
}

run_enum64() {
    for wide in "" "-fwide-types"; do
        work="$tmp/enum64${wide:+w}-go"
        mkdir -p "$work/c"
        echo "== run-e2e: 1180-enum64 (ENUMERATED beyond 32 bits) ${wide:-no-wide} =="
        (
            cd "$here/e2e" || exit 1
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" \
                -S "$repo/skeletons" $wide -fincludes-quoted -fcompound-names \
                -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
                -pdu=all -D "$work/c" -Fgo="$work/go" 1180_enum64.asn
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: enum64: asn1c failed" >&2; return 1; }
        cp "$here/e2e/1180_enum64_test.go" "$work/go/"
        (
            cd "$work/c" || exit 1
            # shellcheck disable=SC2046
            ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
                $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
        ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: enum64: converter build failed" >&2; return 1; }
        (
            cd "$work/go" || exit 1
            export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan ./...
            fi
        ) || { echo "run-e2e: enum64: go test failed" >&2; return 1; }
    done
}

run_builtin_types() {
    for wide in "" "-fwide-types"; do
        work="$tmp/builtin${wide:+w}-go"
        mkdir -p "$work/c"
        echo "== run-e2e: 1850-builtin (EXTERNAL, EMBEDDED PDV, CHARACTER STRING, INSTANCE OF) ${wide:-no-wide} =="
        (
            cd "$here/e2e" || exit 1
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" \
                -S "$repo/skeletons" $wide -fincludes-quoted -fcompound-names \
                -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
                -pdu=all -D "$work/c" -Fgo="$work/go" 1850_builtin.asn
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: builtin: asn1c failed" >&2; return 1; }
        cp "$here/e2e/1850_builtin_test.go" "$work/go/"
        (
            cd "$work/c" || exit 1
            # shellcheck disable=SC2046
            ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
                $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm &&
            # The same with -R, which writes random values
            # shellcheck disable=SC2046
            ${CC:-cc} -O1 -w -include time.h -DJUNKTEST -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/rconverter$exe" \
                $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
        ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: builtin: converter build failed" >&2; return 1; }
        (
            cd "$work/go" || exit 1
            export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
            export ASN1CGO_C_RCONVERTER="$(nat "$work/rconverter$exe")" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan ./...
            fi
        ) || { echo "run-e2e: builtin: go test failed" >&2; return 1; }
    done
}

# Rows 660 and 701: types written in place and open types in a package made
# without -fcompound-names build and write the same octets as with the option;
# the C code of the same module reads them and writes them back unchanged.
run_no_compound() {
    echo "== run-e2e: without -fcompound-names =="
    for label in plain compound; do
        opts=
        if [ "$label" = compound ]; then opts=-fcompound-names; fi
        work="$tmp/nocompound/$label"
        mkdir -p "$work/c"
        (
            cd "$here/e2e" || exit 1
            # shellcheck disable=SC2086
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted \
                $opts -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
                -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 660-nocompound.asn
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: without -fcompound-names [$label]: asn1c failed" >&2; return 1; }
        cp "$here/e2e/660_nocompound_test.go" "$work/go/"
        (
            cd "$work/c" || exit 1
            # shellcheck disable=SC2046
            ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
                $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
        ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: without -fcompound-names [$label]: converter build failed" >&2; return 1; }
        (
            cd "$work/go" || exit 1
            export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan .
            fi
        ) || { echo "run-e2e: without -fcompound-names [$label]: go test failed" >&2; return 1; }
    done
}

# Row 1038: open types whose settings are instances of parameterized types,
# whose generated C did not compile.
run_open_instance() {
    echo "== run-e2e: 2780-open-type-instance =="
    work="$tmp/openinstance"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2780-open-type-instance.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2780-open-type-instance: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2780_open_type_instance_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2780-open-type-instance: go test failed" >&2; return 1; }
}

# Row 797: a type X-flat beside a type X, also from another module: the
# converters of X-flat are its own, so no value is cut or changed.
run_flat_names() {
    echo "== run-e2e: 797-flat-names (types X and X-flat) =="
    work="$tmp/flatnames"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 797-flat-names.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 797-flat-names: asn1c failed" >&2; return 1; }
    cp "$here/e2e/797_flat_names_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 797-flat-names: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 797-flat-names: go test failed" >&2; return 1; }
}

# Row 720: comments are not part of the names of inline types written in objects.
run_comment_names() {
    echo "== run-e2e: 2879-comment-names =="
    work="$tmp/commentnames"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" \
            ../../../tests/tests-asn1c-compiler/2879-comment-names-OK.asn1
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2879-comment-names: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2879_comment_names_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2879-comment-names: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2879-comment-names: go test failed" >&2; return 1; }
}

# Rows 1072, 1073, 1077 and 1079: a type written as an actual parameter keeps its
# module's defaults, and a value name means what it does where it is written.
run_where_written() {
    echo "== run-e2e: 2866-where-written =="
    work="$tmp/wherewritten"
    for n in 2866 2867 2868 2870; do
        mkdir -p "$work/c$n" "$work/$n"
        (
            cd "$here/../../tests/tests-asn1c-compiler" || exit 1
            env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
            "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
                -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
                -pdu=auto -D "$work/c$n" -Fgo="$work/$n/go" "$n"-*.asn1
        ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: $n: asn1c failed" >&2; return 1; }
        (
            cd "$work/c$n" || exit 1
            # shellcheck disable=SC2046
            ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -I. -o "$work/converter$n$exe" \
                $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
        ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: $n: converter build failed" >&2; return 1; }
    done
    for n in 2866 2867 2868 2870; do
        cp "$here"/e2e/"$n"_*_test.go "$work/$n/go/"
        (
            cd "$work/$n/go" || exit 1
            export ASN1CGO_C_CONVERTER="$(nat "$work/converter$n$exe")" || exit 1
            export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
            go vet ./... || exit 1
            go test -count=1 ./... || exit 1
            if [ "$asan" = 1 ]; then
                go_test_asan .
            fi
        ) || { echo "run-e2e: 2866-where-written: $n: go test failed" >&2; return 1; }
    done
}

# Row 1069: EXTENSIBILITY IMPLIED gives a [[ ]] group no extension marker.
run_implied_groups() {
    echo "== run-e2e: 2853-implied-groups =="
    work="$tmp/impliedgroups"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" 2853-implied-groups.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2853-implied-groups: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2853_implied_groups_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2853-implied-groups: go test failed" >&2; return 1; }
}

# Row 1049: DEFAULT of an open type whose relation refers out of its type.
run_open_default_out() {
    echo "== run-e2e: 2854-open-default-out =="
    work="$tmp/opendefaultout"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2854-open-default-out.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2854-open-default-out: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2854_open_default_out_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2854-open-default-out: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2854-open-default-out: go test failed" >&2; return 1; }
}

# Row 1055: -fopen-type-unknown and a link to an extensible object set: a
# value of an unlisted type is the Unknown alternative in Go and goes back.
run_linked_unlisted() {
    echo "== run-e2e: 1055-linked-unlisted =="
    work="$tmp/linkedunlisted"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -fopen-type-unknown -pdu=auto -D "$work/c" -Fgo="$work/go" \
            1055-linked-unlisted.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 1055-linked-unlisted: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1055_linked_unlisted_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 1055-linked-unlisted: go test failed" >&2; return 1; }
}

# Rows 1074, 1075: -fopen-type-unknown, a value of an unlisted type is the
# Unknown alternative only where every table constraint may permit it.
run_unlisted_tables() {
    echo "== run-e2e: 1074-unlisted-tables =="
    work="$tmp/unlistedtables"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -fopen-type-unknown -pdu=auto -D "$work/c" -Fgo="$work/go" \
            1074-unlisted-tables.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 1074-unlisted-tables: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1074_unlisted_tables_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 1074-unlisted-tables: go test failed" >&2; return 1; }
}

# Row 874: further table constraints over sets which hold values without C
# constants are checked.
run_further_unwritten() {
    echo "== run-e2e: 874-further-unwritten =="
    work="$tmp/furtherunwritten"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            874-further-unwritten.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 874-further-unwritten: asn1c failed" >&2; return 1; }
    cp "$here/e2e/874_further_unwritten_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 874-further-unwritten: go test failed" >&2; return 1; }
}

# Row 1089: the package of a module with a check of a row type builds.
run_further_row_check() {
    echo "== run-e2e: 1089-further-row-check =="
    work="$tmp/furtherrowcheck"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            1089-further-row-check.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 1089-further-row-check: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1089_further_row_check_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 1089-further-row-check: go test failed" >&2; return 1; }
}

# Row 1094: an unknown enumeration, and values which the decoders and checks
# refuse since rows 1091 and 1102.
run_unknown_enumeration() {
    echo "== run-e2e: 1094-unknown-enumeration =="
    work="$tmp/unknownenumeration"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            1094-unknown-enumeration.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 1094-unknown-enumeration: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1094_unknown_enumeration_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 1094-unknown-enumeration: go test failed" >&2; return 1; }
}

run_linked_two_tables() {
    echo "== run-e2e: 1076-linked-two-tables =="
    work="$tmp/linkedtwotables"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" \
            1076-linked-two-tables.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 1076-linked-two-tables: asn1c failed" >&2; return 1; }
    cp "$here/e2e/1076_linked_two_tables_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 1076-linked-two-tables: go test failed" >&2; return 1; }
}

# Row 1044: types and table constraints through link fields (X.681 13.4).
run_link_fields() {
    echo "== run-e2e: 2823-link-field-types =="
    work="$tmp/linkfields"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" 2823-link-field-types.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2823-link-field-types: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2823_link_field_types_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2823-link-field-types: go test failed" >&2; return 1; }
}

# Row 1053: an OPTIONAL open type absent with an id without a type.
run_absent_open() {
    echo "== run-e2e: 2824-absent-open-type =="
    work="$tmp/absentopen"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2824-absent-open-type.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2824-absent-open-type: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2824_absent_open_type_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2824-absent-open-type: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2824-absent-open-type: go test failed" >&2; return 1; }
}

# Row 957: a DEFAULT of an open type; nil and its value are the same where the
# identifier selects its type.
run_open_default() {
    echo "== run-e2e: 2800-open-default =="
    work="$tmp/opendefault"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2800-open-default.asn \
            ../../../tests/tests-asn1c-compiler/2790-open-type-default-OK.asn1
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2800-open-default: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2800_open_default_test.go" "$work/go/"
    # two rows permit the DEFAULT of T (module 2790): no Default func there
    if grep -q '^func TValueDefault' "$work/go/moduleopentypedefault/glue.go"; then
        echo "run-e2e: 2800-open-default: TValueDefault where two alternatives fit" >&2
        return 1
    fi
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2800-open-default: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2800-open-default: go test failed" >&2; return 1; }
}

# Row 874: a REAL held as a float in the object set tables.
run_float_table() {
    echo "== run-e2e: 2740-float-table =="
    work="$tmp/floattable"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2740-float-table.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2740-float-table: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2740_float_table_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2740-float-table: go test failed" >&2; return 1; }
}

# X.682 10.15: a further object set on a component which "@" names.
run_further_set() {
    echo "== run-e2e: 2690-further-set-of-reference =="
    work="$tmp/furtherset"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2690-further-set-of-reference.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2690-further-set-of-reference: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2690_further_set_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2690-further-set-of-reference: go test failed" >&2; return 1; }
}

# Row 582: WITH COMPONENTS on EXTERNAL (read through a view of the value) and
# EMBEDDED PDV is checked.
run_associated_inner() {
    echo "== run-e2e: 2657-associated-inner =="
    work="$tmp/associatedinner"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER \
            -pdu=all -D "$work/c" -Fgo="$work/go" 2657-associated-inner.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2657-associated-inner: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2657_associated_inner_test.go" "$work/go/module2657/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./...
        fi
    ) || { echo "run-e2e: 2657-associated-inner: go test failed" >&2; return 1; }
}

# Row 967: a defined type over a value set field with a table constraint.
run_table_value_set() {
    echo "== run-e2e: 2620-table-value-set-type =="
    work="$tmp/tablevalueset"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2620-table-value-set-type.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2620-table-value-set-type: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2620_table_value_set_type_test.go" "$work/go/moduletablevaluesettype/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_DISABLE_OER_SUPPORT -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2620-table-value-set-type: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan ./moduletablevaluesettype
        fi
    ) || { echo "run-e2e: 2620-table-value-set-type: go test failed" >&2; return 1; }
}

# Row 940: two modules of one name with different OBJECT IDENTIFIERs
run_two_modules() {
    echo "== run-e2e: 2602-two-modules (two modules of one name) =="
    work="$tmp/twomodules"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2602-two-modules.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2602-two-modules: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2602_two_modules_test.go" "$work/go/"
    (
        cd "$work/c" || exit 1
        # shellcheck disable=SC2046
        ${CC:-cc} -O1 -w -DASN_PDU_COLLECTION -DASN_ENABLE_JER_SUPPORT -I. -o "$work/converter$exe" \
            $(ls ./*.c | grep -v '/converter-example.c$') ./converter-example.c -lm
    ) >"$work/converter.log" 2>&1 || { cat "$work/converter.log" >&2; echo "run-e2e: 2602-two-modules: converter build failed" >&2; return 1; }
    (
        cd "$work/go" || exit 1
        export ASN1CGO_C_CONVERTER="$(nat "$work/converter$exe")" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2602-two-modules: go test failed" >&2; return 1; }
}

# Row 955: value sets named only by constraints keep the constraint of their type
run_value_set_constraint() {
    echo "== run-e2e: 2560-value-set-constraint =="
    work="$tmp/valueset"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" 2560-value-set-constraint.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2560-value-set-constraint: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2560_value_set_constraint_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./...
    ) || { echo "run-e2e: 2560-value-set-constraint: go test failed" >&2; return 1; }
}

run_two_modules
run_value_set_constraint
# Rows 953, 611 and 892: single values of a type's own assignment, types
# named like skeleton types, the type constraint of an open type.
run_constraints2570() {
    echo "== run-e2e: 2570-constraints =="
    work="$tmp/constraints2570"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2570-constraints.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2570-constraints: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2570_constraints_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2570-constraints: go test failed" >&2; return 1; }
}

run_valuesets2590() {
    echo "== run-e2e: 2590-table-value-sets =="
    work="$tmp/valuesets2590"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -no-gen-OER \
            -gen-JER -pdu=auto -D "$work/c" -Fgo="$work/go" 2590-table-value-sets.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2590-table-value-sets: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2590_table_value_sets_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2590-table-value-sets: go test failed" >&2; return 1; }
}

# Row 952: modules whose package name glue.go uses itself.
run_package_names() {
    echo "== run-e2e: 2581-package-names =="
    work="$tmp/pkgnames"
    mkdir -p "$work/c"
    (
        cd "$here/e2e" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-JER \
            -pdu=auto -D "$work/c" -Fgo="$work/go" 2581-package-names.asn
    ) >"$work/asn1c.log" 2>&1 || { cat "$work/asn1c.log" >&2; echo "run-e2e: 2581-package-names: asn1c failed" >&2; return 1; }
    cp "$here/e2e/2581_package_names_test.go" "$work/go/"
    (
        cd "$work/go" || exit 1
        export CGO_CFLAGS="-O2 -g -Werror=incompatible-pointer-types" || exit 1
        go vet ./... || exit 1
        go test -count=1 ./... || exit 1
        if [ "$asan" = 1 ]; then
            go_test_asan .
        fi
    ) || { echo "run-e2e: 2581-package-names: go test failed" >&2; return 1; }

    # Modules named like a predeclared identifier, a keyword or an imported
    # package of Go, each imported by a second module.
    res="$tmp/resnames"
    mkdir -p "$res/c"
    for n in any append bool byte cap clear close comparable complex complex64 \
             complex128 copy delete error false float32 float64 imag int int8 \
             int16 int32 int64 iota len make max min new nil panic print \
             println real recover rune string true uint uint8 uint16 uint32 \
             uint64 uintptr break case chan const continue default defer else \
             fallthrough for func go goto if import interface map package \
             range return select struct switch type var math runtime strconv \
             unsafe rt; do
        m=$(printf %s "$n" | cut -c1 | tr a-z A-Z)$(printf %s "$n" | cut -c2-)
        printf '%s DEFINITIONS ::= BEGIN IMPORTS; T ::= SEQUENCE { a BOOLEAN }\nEND\n' \
            "$m" | sed 's/IMPORTS; //' >"$res/$m.asn"
        printf 'Use%s DEFINITIONS AUTOMATIC TAGS ::= BEGIN IMPORTS T FROM %s;\n%s\nEND\n' \
            "$m" "$m" 'U ::= SEQUENCE { t T, l SEQUENCE OF T, d BOOLEAN DEFAULT TRUE, i INTEGER (0..5) DEFAULT 1, s IA5String }' \
            >"$res/Use$m.asn"
    done
    # Two modules of one name (X.680 13.10), which define types of one name.
    for v in 3:INTEGER 4:BOOLEAN; do
        printf 'Two { 1 2 %s } DEFINITIONS AUTOMATIC TAGS ::= BEGIN T ::= %s S ::= SEQUENCE { t T }\nEND\n' \
            "${v%:*}" "${v#*:}" >"$res/Two${v%:*}.asn"
    done
    printf 'UseTwo DEFINITIONS AUTOMATIC TAGS ::= BEGIN\nIMPORTS S FROM TwoOld { 1 2 3 } S FROM TwoNew { 1 2 4 };\nU ::= SEQUENCE { o TwoOld.S, n TwoNew.S }\nEND\n' \
        >"$res/UseTwo.asn"
    (
        cd "$res" || exit 1
        env ASN1CGO_GO_MODULE_PREFIX=asn1cgo.test ASN1CGO_RT_LOCAL="$repo/libasn1compiler_go/rt/go" \
        "$tmp/bin/asn1c" -S "$repo/skeletons" -fincludes-quoted -fcompound-names \
            -findirect-choice -fno-include-deps -gen-PER -gen-JER \
            -pdu=auto -D "$res/c" -Fgo="$res/go" ./*.asn
    ) >"$res/asn1c.log" 2>&1 || { tail -5 "$res/asn1c.log" >&2; echo "run-e2e: reserved package names: asn1c failed" >&2; return 1; }
    (cd "$res/go" && go vet ./...) || { echo "run-e2e: reserved package names: go vet failed" >&2; return 1; }
}

run_cycle
run_cycle3
run_wide_real_id
run_wide_real
run_real_base10
run_class_field_default
run_wide_enum
run_named_num_id
run_enum64
run_builtin_types
run_zc_names_bits
run_xsize
run_dopen
run_no_compound
run_flat_names
run_comment_names
run_implied_groups
run_open_default_out
run_linked_unlisted
run_unlisted_tables
run_further_unwritten
run_further_row_check
run_unknown_enumeration
run_linked_two_tables
run_open_default
run_link_fields
run_where_written
run_absent_open
run_open_instance
run_further_set
run_float_table
run_associated_inner
run_table_value_set
run_constraints2570
run_valuesets2590
run_package_names
run_pcycle
run_open_type_modules
run_go_small_shapes
run_xml_names
run_defopen
run_defrel
run_tables
run_severalat
run_rows
run_values
run_sets
run_parameterized
run_scoped_names
run_vset
run_own
run_nokey
run_keyless
run_value_fields
run_openvalue
run_mixedbase
run_many_refs_rec
run_jer_clash
run_uper_clash
run_ctor_clash
run_param_instance_clash
run_pdu_select
run_empty_object_set
run_open_type_unknown
run_choice_unknown
run_post_c_restore
run_outdir_safety
run_oneway
run_unsupported_default
run_stdlib_collision
run_outdir_unusable
run_stdlib_names_drift
run_rt_fetch
run_rt_skeleton_sync
run_fromobjects
run_object_types
echo "run-e2e: PASS"

#!/bin/sh

#
# Wire-golden test: encode hand-written XER values with every codec of the C
# runtime and compare the results with committed golden files.
#
#   check-wire-golden.sh                     compare everything (default)
#   check-wire-golden.sh only SPEC[/VALUE]   compare a subset (quick local loop)
#   check-wire-golden.sh regenerate [SPEC[/VALUE]]
#                                            show the diff, then rewrite goldens
#                                            (refused when $CI is set)
#
# See README.md in this directory for the golden file format.
#

set -u

# Same bytes on every machine: no time zone, no locale influence.
TZ=UTC
LC_ALL=C
export TZ LC_ALL

usage() {
	echo "Usage: $0 [only SPEC[/VALUE] | regenerate [SPEC[/VALUE]]]" >&2
	exit 2
}

mode=compare
sel=""
case "${1:-}" in
"")
	;;
only)
	[ -n "${2:-}" ] || usage
	sel="$2"
	;;
regenerate)
	mode=regen
	sel="${2:-}"
	;;
*)
	usage
	;;
esac

if [ "$mode" = regen ] && [ -n "${CI:-}" ]; then
	echo "wire-golden: refusing to regenerate goldens when CI is set" >&2
	exit 2
fi

# Split the selector into a spec name and an optional value name.
sel_spec=""
sel_val=""
if [ -n "$sel" ]; then
	sel=$(printf '%s' "$sel" | sed -e 's/\.xer$//' -e 's/\.txt$//')
	case "$sel" in
	*/*)
		sel_spec=${sel%%/*}
		sel_val=${sel#*/}
		;;
	*)
		sel_spec=$sel
		;;
	esac
fi

# Locations. The suite (specs, values, goldens) lives next to this script.
suite=$(cd "$(dirname "$0")" && pwd) || exit 2
abs_top_srcdir=${abs_top_srcdir:-$(cd "$suite/../.." && pwd)}
abs_top_builddir=${abs_top_builddir:-$abs_top_srcdir}
MAKE=${MAKE:-make}

asn1c="$abs_top_builddir/asn1c/asn1c"
if [ ! -x "$asn1c" ] && [ ! -x "$asn1c.exe" ]; then
	echo "wire-golden: cannot find asn1c at $asn1c" >&2
	exit 2
fi

# Test diff(1) capabilities (same probe as tests-asn1c-compiler).
diffArgs="-a"
diff -a -u . . >/dev/null 2>&1 && diffArgs="-a -u"

start=$(pwd)
work="$start/.tmp.wire.$$"
case "$work" in
*/.tmp.wire.[0-9]*) ;;
*) echo "wire-golden: unexpected work directory name" >&2; exit 2;;
esac

cleanup() {
	cd "$start" && rm -rf "$work"
}
trap cleanup EXIT
trap 'exit 130' INT HUP TERM

mkdir "$work" || exit 2
cd "$work" || exit 2

fail() {
	echo "wire-golden: $*" >&2
	exit 1
}

hashfile() {
	if command -v sha256sum >/dev/null 2>&1; then
		sha256sum "$1" | cut -d' ' -f1
	else
		shasum -a 256 "$1" | cut -d' ' -f1
	fi
}

hexfile() {
	od -An -v -tx1 < "$1" | tr -d ' \n'
}

# One asn1c run over all the specs, one converter-example build.
set -- "$suite"/specs/*.asn1
[ -f "$1" ] || fail "no specs found in $suite/specs"
"$asn1c" -fincludes-quoted -fcompound-names -flink-skeletons \
	-gen-PER -gen-OER -gen-JER -pdu=all \
	-S "$abs_top_srcdir/skeletons" "$@" > asn1c.log 2>&1 \
	|| { tail -n 30 asn1c.log; fail "asn1c failed"; }
CFLAGS="${CFLAGS:-} -O0" $MAKE -f converter-example.mk > build.log 2>&1 \
	|| { tail -n 30 build.log; fail "converter-example build failed"; }

if [ -x ./converter-example ]; then
	conv=./converter-example
elif [ -x ./converter-example.exe ]; then
	conv=./converter-example.exe
else
	fail "converter-example was not built"
fi

nvalues=0
nenc=0
nbad=0
nregen=0
stop=no
maxbad=5

# Append the raw text output $1 to the actual file; mark a missing final LF.
append_text() {
	cat "$1" >> actual.txt
	last=$(tail -c 1 "$1" | od -An -tx1 | tr -d ' \n')
	if [ -n "$last" ] && [ "$last" != 0a ]; then
		echo "\\ no newline at end" >> actual.txt
	fi
}

# Print the first difference between the golden ($1) and actual ($2) files.
report_first_diff() {
	awk -v name="$3" '
	NR == FNR { g[FNR] = $0; gn = FNR; next }
	{ a[FNR] = $0; an = FNR }
	END {
		n = (gn > an) ? gn : an
		sec = ""
		for (i = 1; i <= n; i++) {
			if ((i in g) && substr(g[i], 1, 3) == "## ") sec = g[i]
			if (((i in g) != (i in a)) || (g[i] "") != (a[i] "")) {
				split(sec, w, " ")
				gl = (i in g) ? g[i] : "(missing)"
				al = (i in a) ? a[i] : "(missing)"
				printf "FAIL %s (first differing section: %s, line %d)\n", name, w[2], i
				printf "  golden: %s\n", substr(gl, 1, 200)
				printf "  actual: %s\n", substr(al, 1, 200)
				exit
			}
		}
	}' "$1" "$2"
}

process_value() {
	spec=$1
	value=$2
	name="$spec/$value"
	src="$suite/values/$spec/$value.xer"
	golden="$suite/golden/$spec/$value.txt"

	nvalues=$((nvalues + 1))
	tr -d '\r' < "$src" > v.xer
	pdu=$(sed -n '1s/^<\([A-Za-z0-9_-]*\).*/\1/p' v.xer)
	[ -n "$pdu" ] || fail "$name: cannot find the PDU name in the value file"
	printf '## pdu %s\n' "$pdu" > actual.txt
	bad=no

	case "$value" in
	reject-*)
		if $conv -1 -c -p "$pdu" -ixer -oxer v.xer > /dev/null 2>&1; then
			echo "ACCEPTED $name: the value must be rejected by -c"
			bad=yes
		else
			echo "## rejected" >> actual.txt
		fi
		;;
	*)
		$conv -1 -c -p "$pdu" -ixer -oxer v.xer > canon.xer 2> err.txt \
			|| { cat err.txt; fail "$name: the value is not valid $pdu"; }
		for codec in aper per der oer xer jer; do
			if ! $conv -1 -p "$pdu" -ixer -o$codec v.xer \
				> out.$codec 2> err.txt; then
				echo "## $codec not encodable" >> actual.txt
				continue
			fi
			nenc=$((nenc + 1))
			# Every output must decode back to the canonical XER.
			icodec=$codec
			[ "$codec" = der ] && icodec=ber
			rtok=no
			if $conv -1 -c -p "$pdu" -i$icodec -oxer out.$codec \
				> rt.xer 2> err.txt; then
				if cmp -s rt.xer canon.xer; then
					rtok=yes
				elif is_time_spec "$spec" && is_time_normalizing_codec "$codec"; then
					# The UTC time may have different text. It must
					# encode back to the same bytes in this codec.
					if $conv -1 -p "$pdu" -ixer -o$codec rt.xer > rt.bin 2> /dev/null \
						&& cmp -s rt.bin out.$codec; then
						rtok=yes
					fi
				else
					case "$value" in
					trimmed-*)
						# Trailing zero bits of a named-bit BIT STRING are
						# dropped on the wire by PER (X.691 16.2, 16.3): the
						# decoded value is shorter and must encode to the
						# same bytes.
						if [ "$codec" != xer ] && [ "$codec" != jer ] \
							&& $conv -1 -p "$pdu" -ixer -o$codec rt.xer > rt.bin 2> /dev/null \
							&& cmp -s rt.bin out.$codec; then
							rtok=yes
						fi
						;;
					esac
				fi
			fi
			if [ "$rtok" = no ]; then
				echo "ROUNDTRIP $name $codec: decode->xer differs"
				head -n 3 canon.xer | cut -c1-200 | sed 's/^/  expected: /'
				head -n 3 rt.xer | cut -c1-200 | sed 's/^/  decoded:  /'
				head -n 3 err.txt | cut -c1-200 | sed 's/^/  stderr:   /'
				bad=yes
			fi
			size=$(wc -c < out.$codec)
			size=$((size + 0))
			case "$codec" in
			xer|jer)
				if [ "$size" -gt 1024 ]; then
					echo "## $codec $size bytes sha256 $(hashfile out.$codec)" >> actual.txt
				else
					echo "## $codec" >> actual.txt
					append_text out.$codec
				fi
				;;
			*)
				if [ "$size" -gt 1024 ]; then
					echo "## $codec $size bytes sha256 $(hashfile out.$codec)" >> actual.txt
				else
					echo "## $codec $size bytes" >> actual.txt
					hexfile out.$codec >> actual.txt
					echo >> actual.txt
				fi
				;;
			esac
		done
		case "$value" in
		null-alone)
			# A PDU encoded in zero octets (OER) is decoded from an empty
			# file and from standard input, and zero octets followed by
			# data are refused instead of decoding the PDU forever.
			: > empty.bin
			$conv -p "$pdu" -ioer -oxer empty.bin > e1.xer 2> err.txt \
				&& cmp -s e1.xer canon.xer \
				&& $conv -p "$pdu" -ioer -oxer - < empty.bin > e2.xer 2> err.txt \
				&& cmp -s e2.xer canon.xer \
				|| { echo "EMPTY $name: empty OER input is not decoded"; bad=yes; }
			printf '\001\002' > more.bin
			if command -v timeout > /dev/null 2>&1; then
				timeout 20 $conv -p "$pdu" -ioer -oxer more.bin > /dev/null 2> err.txt
				rc=$?
			else
				$conv -p "$pdu" -ioer -oxer more.bin > /dev/null 2> err.txt
				rc=$?
			fi
			if [ "$rc" -eq 0 ] || [ "$rc" -eq 124 ]; then
				echo "TRAILING $name: data after a zero-octet PDU is not refused (rc $rc)"
				bad=yes
			fi
			$conv -1 -p "$pdu" -ioer -oxer more.bin > e3.xer 2> err.txt \
				&& cmp -s e3.xer canon.xer \
				|| { echo "ONEPDU $name: -1 does not decode the zero-octet PDU"; bad=yes; }
			# A syntax that needs bytes fails cleanly on an empty input.
			for ic in ber xer jer per aper; do
				$conv -p "$pdu" -i$ic -oxer empty.bin > /dev/null 2> err.txt
				rc=$?
				if [ "$rc" -eq 0 ] || [ "$rc" -ge 124 ]; then
					echo "EMPTY $name: -i$ic of an empty input must fail cleanly (rc $rc)"
					bad=yes
				fi
			done
			;;
		esac
		;;
	esac

	if [ "$mode" = regen ]; then
		if [ ! -f "$golden" ]; then
			echo "NEW $name"
			nregen=$((nregen + 1))
		elif ! cmp -s "$golden" actual.txt; then
			echo "CHANGED $name"
			diff $diffArgs "$golden" actual.txt | head -n 40
			nregen=$((nregen + 1))
		fi
		if [ "$bad" = no ]; then
			mkdir -p "$suite/golden/$spec"
			cp actual.txt "$golden"
		fi
	elif [ ! -f "$golden" ]; then
		echo "FAIL $name: no golden file (review the output, then run: sh $0 regenerate $name)"
		bad=yes
	elif ! cmp -s "$golden" actual.txt; then
		report_first_diff "$golden" actual.txt "$name.txt"
		echo "  (run: sh tests/tests-wire-golden/check-wire-golden.sh only $name)"
		bad=yes
	fi

	if [ "$bad" = yes ]; then
		nbad=$((nbad + 1))
		if [ "$nbad" -ge "$maxbad" ]; then
			stop=yes
		fi
	fi
}

# These specs hold times with explicit zones. Run them in two process time zones.
is_time_normalizing_codec() {
	case "$1" in
	aper|per|der|oer) return 0 ;;
	*) return 1 ;;
	esac
}

is_time_spec() {
	grep -x "$1" "$suite/time-specs.txt" > /dev/null 2>&1
}

# $1: all, or time (only the specs listed in time-specs.txt)
run_pass() {
	for vdir in "$suite"/values/*/; do
		spec=$(basename "$vdir")
		if [ -n "$sel_spec" ] && [ "$spec" != "$sel_spec" ]; then
			continue
		fi
		if [ "$1" = time ] && ! is_time_spec "$spec"; then
			continue
		fi
		for f in "$vdir"*.xer; do
			[ -f "$f" ] || continue
			value=$(basename "$f" .xer)
			if [ -n "$sel_val" ] && [ "$value" != "$sel_val" ]; then
				continue
			fi
			matched=$((matched + 1))
			process_value "$spec" "$value"
			[ "$stop" = no ] || return 0
		done
	done
}

matched=0
run_pass all
[ "$matched" -gt 0 ] || fail "no value matches '$sel'"

if [ "$stop" = yes ]; then
	fail "$nbad failing values, stopped early"
fi

# Goldens without a value file are leftovers (full runs only).
if [ -z "$sel" ]; then
	for g in "$suite"/golden/*/*.txt; do
		[ -f "$g" ] || continue
		gspec=$(basename "$(dirname "$g")")
		gvalue=$(basename "$g" .txt)
		if [ ! -f "$suite/values/$gspec/$gvalue.xer" ]; then
			echo "ORPHAN golden/$gspec/$gvalue.txt has no value file"
			nbad=$((nbad + 1))
		fi
	done
fi

if [ "$nbad" -ne 0 ]; then
	fail "$nbad failing values"
fi

# Second pass: the time specs under another zone, same goldens, never regenerated.
if [ "$nbad" -eq 0 ]; then
	save_values=$nvalues
	save_enc=$nenc
	save_matched=$matched
	save_mode=$mode
	mode=compare
	nvalues=0
	nenc=0
	matched=0
	TZ=EST5EDT
	export TZ
	run_pass time
	if [ "$stop" = yes ]; then
		fail "$nbad failing values under TZ=$TZ, stopped early"
	fi
	if [ "$nbad" -ne 0 ]; then
		fail "$nbad failing values under TZ=$TZ"
	fi
	if [ "$matched" -gt 0 ]; then
		echo "wire-golden: $nvalues time values also identical under TZ=$TZ"
	fi
	mode=$save_mode
	nvalues=$save_values
	nenc=$save_enc
	TZ=UTC
	export TZ
fi

if [ "$mode" = regen ]; then
	echo "wire-golden: regenerated $nregen of $nvalues values; review with git diff"
	exit 0
fi

echo "wire-golden: $nvalues values, $nenc codec encodings, all identical"
exit 0

# Wire-golden tests

For a set of hand-written values, this suite checks that the C runtime produces
exactly the same bytes on every platform and compiler: APER, UPER, DER, OER,
XER and JER output is committed as text files ("goldens") and compared byte
for byte.

## What it proves, and what it does not

It proves:

* the encoders do not change by accident (a change in any byte of any codec
  for any value fails the test and names the first difference);
* the outputs do not depend on the platform (size of `long`, signedness of
  `char`, C library number formatting, compiler);
* every binary encoding and every JER output decodes back to the same value:
  each output is decoded and re-encoded as XER, and the result must equal the
  canonical XER of the original value.

It does NOT prove that an encoding is correct according to the standards. A
golden is the output of this implementation at the time it was generated and
reviewed. Correctness comes from reviewing the goldens by hand against
X.690, X.691, X.693 (XER), X.696 and X.697 (JER), and from the independent
tests in the other `tests-*` directories.

## Layout

    specs/NN-name.asn1        ASN.1 modules (all built together as one program,
                              so type and module names are unique: Wg*)
    values/NN-name/V.xer      one value per file, hand-written XER, LF or CRLF
    golden/NN-name/V.txt      expected output for that value
    check-wire-golden.sh      the driver (POSIX sh)
    time-specs.txt            specs that are also run under another time zone

The driver runs asn1c once over all specs, builds one `converter-example`, and
for every value file encodes it with `-oaper -oper -oder -ooer -oxer -ojer`
(`-oper` is Unaligned PER). The PDU type is the name of the root element of the
value file. The environment is fixed with `TZ=UTC` and `LC_ALL=C`.

The specs named in `time-specs.txt` (one per line, now `05-time`) hold
GeneralizedTime and UTCTime values. After the main pass the driver runs those
specs a second time with `TZ=EST5EDT` against the same goldens, and fails if any
output differs: nothing may depend on the local time zone. DER writes a time in
UTC, so the DER round trip of such a spec is accepted when the decoded text
encodes back to the same DER bytes.

A value whose file name starts with `trimmed-` is a named-bit BIT STRING with
trailing zero bits, which the PER, DER and OER encoders drop (X.680 22.7;
X.691 16.2, 16.3; X.690 11.2.2; X.696 31.6): the decoded text can be shorter,
so its round trip is accepted when the decoded text encodes back to the same
bytes. DER removes all the trailing zero bits, also below a size lower bound
(`03 02 05 a0` for 1010000 of SIZE(4..12)); PER and OER stop at the lower bound
(X.691 16.3, X.696 31.6), and the BER decoder pads back up to it (X.690 11.2.2
NOTE 1).

A value whose file name starts with `reject-` must be refused by the
converter with `-c` (decode plus constraint check); its golden says so.

## Running

    make -C tests/tests-wire-golden check               # everything
    sh tests/tests-wire-golden/check-wire-golden.sh     # same, from the tree
    sh tests/tests-wire-golden/check-wire-golden.sh only 01-int64
    sh tests/tests-wire-golden/check-wire-golden.sh only 01-int64/s64-min

The last line of a successful run is
`wire-golden: N values, M codec encodings, all identical`. A failure prints at
most one short report per value (the first differing line only) and the
command that reruns just that value, for example:

    FAIL 01-int64/s64-min.txt (first differing section: der, line 7)
      golden: 02088000000000000000
      actual: 02088000000000000001
      (run: sh tests/tests-wire-golden/check-wire-golden.sh only 01-int64/s64-min)

`CC` and `CFLAGS` are taken from the environment, as in `tests-c-compiler`.

## Regenerating the goldens

    sh tests/tests-wire-golden/check-wire-golden.sh regenerate [SPEC[/VALUE]]

prints the difference for every golden that changes and then rewrites it.
Review the result with `git diff` before committing: a golden that changes
means an encoding changed. Regeneration is refused when the `CI` environment
variable is set, so a CI machine can never rewrite its own reference.
Adding a value is: write `values/NN-name/V.xer`, run `regenerate`, read the
new golden.

## Golden file format

A golden is LF text made of sections. The first line names the type:

    ## pdu WgS64

Every following section starts with a `## ` line:

    ## aper 9 bytes
    e0ffffffffffffffff
    ## per 8 bytes
    ffffffffffffffff
    ## der 10 bytes
    02087fffffffffffffff
    ## oer 8 bytes
    7fffffffffffffff
    ## xer
    <WgS64>9223372036854775807</WgS64>
    ## jer
    9223372036854775807
    \ no newline at end

* `## <codec> <N> bytes` (codecs `aper`, `per`, `der`, `oer`): the next line
  is the output as lowercase hexadecimal on one line (an empty line for zero
  bytes). `per` is Unaligned PER.
* `## <codec> <N> bytes sha256 <hex>`: used instead when the output is longer
  than 1024 bytes; there is no hexadecimal line, only the SHA-256 of the output.
  This applies to every codec, `xer` and `jer` included (`## xer <N> bytes
  sha256 <hex>`, with no text). The round-trip decode check still runs on the
  full output.
* `## xer`, `## jer`: the raw converter output (1024 bytes or less) follows,
  up to the next `##` line. If the output does not end with a line feed (JER
  output does not), the line `\ no newline at end` follows it. The raw output
  is never edited, so a carriage return produced by a platform is a
  difference.
* `## <codec> not encodable`: the converter refused to encode the value with
  that codec.
* `## rejected`: the value file is a `reject-*` value and was refused.

package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	zc "asn1cgo.test/go/zc"
)

// zcConvert runs the converter built from the C output of the same asn1c run.
func zcConvert(t *testing.T, in, out, pdu string, data []byte) []byte {
	t.Helper()
	bin := os.Getenv("ASN1CGO_C_CONVERTER")
	if bin == "" {
		t.Skip("ASN1CGO_C_CONVERTER is not set")
	}
	f := filepath.Join(t.TempDir(), "in")
	if err := os.WriteFile(f, data, 0o600); err != nil {
		t.Fatal(err)
	}
	res, err := exec.Command(bin, in, out, "-p", pdu, f).CombinedOutput()
	if err != nil {
		t.Fatalf("converter %s %s %s: %v: %s", in, out, pdu, err, res)
	}
	return res
}

// Row 546: an enumerator named t (the C name X_t of the type) keeps its name
// in Go, in JER and in XER, and the value round-trips.
func TestZcEnumeratorNames(t *testing.T) {
	top := zc.Top{
		Pad: zc.Pad{
			M: zc.BitString{Bytes: []byte{0x80}, BitsUnused: 5},
			X: zc.XT,
			N: zc.PadN{{Bytes: []byte{0xa0}, BitsUnused: 5}},
		},
		Y: zc.YZFree, I: 2, Z: 3,
	}
	aper, err := top.Encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := zc.DecodeTop(aper)
	if err != nil || !reflect.DeepEqual(*got, top) {
		t.Fatalf("APER round-trip: got=%+v err=%v want=%+v", got, err, top)
	}
	jer, err := top.EncodeJER()
	if err != nil {
		t.Fatal(err)
	}
	if !strings.Contains(string(jer), "\"t\"") || !strings.Contains(string(jer), "z-free") {
		t.Fatalf("JER does not carry the ASN.1 names: %s", jer)
	}
	gotJ, err := zc.DecodeJERTop(jer)
	if err != nil || !reflect.DeepEqual(*gotJ, top) {
		t.Fatalf("JER round-trip: got=%+v err=%v want=%+v (%s)", gotJ, err, top, jer)
	}
	xer := zcConvert(t, "-iaper", "-oxer", "Top", aper)
	if !strings.Contains(string(xer), "<t/>") || !strings.Contains(string(xer), "<z-free/>") {
		t.Fatalf("XER does not carry the ASN.1 names: %s", xer)
	}
}

// Row 545: a BIT STRING with named bits and a SIZE written in place is padded
// to the lower bound of the SIZE when DER is decoded (the DER form has the
// value 100 as one bit, X.690 11.2.2).
func TestZcNamedBitsPadded(t *testing.T) {
	der := []byte{
		0x30, 0x0d,
		0x80, 0x02, 0x07, 0x80, // m: the bit 1 only
		0x81, 0x01, 0x00, // x: s
		0xa2, 0x04, 0x03, 0x02, 0x07, 0x80, // n: one element, the bit 1 only
	}
	// the C decoder pads the value: XER shows the 3 bits
	xer := strings.Join(strings.Fields(string(zcConvert(t, "-iber", "-oxer", "Pad", der))), "")
	if !strings.Contains(xer, "<m>100</m>") || !strings.Contains(xer, "<BIT_STRING>100</BIT_STRING>") {
		t.Fatalf("XER of the decoded DER: %s, want the 3 bits 100", xer)
	}
	aper := zcConvert(t, "-iber", "-oaper", "Pad", der)
	got, err := zc.DecodePad(aper)
	if err != nil {
		t.Fatal(err)
	}
	if got.M.Len() != 3 || !got.M.Bit(0) || got.M.Bit(1) || got.M.Bit(2) {
		t.Fatalf("m: %+v, want the 3 bits 100", got.M)
	}
	if len(got.N) != 1 || got.N[0].Len() != 3 || !got.N[0].Bit(0) {
		t.Fatalf("n: %+v, want one element of the 3 bits 100", got.N)
	}
	back := zcConvert(t, "-iaper", "-oder", "Pad", aper)
	if !bytes.Equal(back, der) {
		t.Fatalf("DER again: % x, want % x", back, der)
	}
}

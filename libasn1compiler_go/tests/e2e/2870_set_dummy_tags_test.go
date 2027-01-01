package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"testing"

	sa "asn1cgo.test/go/modulesetdummytags"
)

// Tags on dummy types in object set bodies (X.680 31.2.7 c).
// The octets to match come from the C converter,
// which reads the XER text of the value: not from the Go codec under test.
func wwRT[T any](t *testing.T, conv, pdu, xer string,
	enc, uperEnc func(*T) ([]byte, error), dec, uperDec func([]byte) (*T, error)) {
	t.Helper()
	if conv == "" {
		t.Fatal("the C converter is not set")
	}
	f := filepath.Join(t.TempDir(), "in.xer")
	if err := os.WriteFile(f, []byte(xer), 0o600); err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct {
		syntax string
		enc    func(*T) ([]byte, error)
		dec    func([]byte) (*T, error)
	}{{"aper", enc, dec}, {"per", uperEnc, uperDec}} {
		want, err := exec.Command(conv, "-p", pdu, "-ixer", "-o"+c.syntax, f).Output()
		if err != nil || len(want) == 0 {
			t.Errorf("%s %s: C converter: %v", pdu, c.syntax, err)
			continue
		}
		v, err := c.dec(want)
		if err != nil {
			t.Errorf("%s %s: decode: %v", pdu, c.syntax, err)
			continue
		}
		got, err := c.enc(v)
		if err != nil || !bytes.Equal(got, want) {
			t.Errorf("%s %s: Go writes %x (%v), C %x", pdu, c.syntax, got, err, want)
		}
	}
}

func TestSetDummyTags(t *testing.T) {
	c := os.Getenv("ASN1CGO_C_CONVERTER")
	v := "<q>4</q><r>0A</r>"
	x := func(pdu string) string {
		return "<" + pdu + "><i>1</i><v><SEQUENCE>" + v + "</SEQUENCE></v></" + pdu + ">"
	}
	wwRT(t, c, "Ta", x("Ta"), (*sa.Ta).Encode, (*sa.Ta).EncodeUPER, sa.DecodeTa, sa.DecodeUPERTa)
	wwRT(t, c, "Tc", x("Tc"), (*sa.Tc).Encode, (*sa.Tc).EncodeUPER, sa.DecodeTc, sa.DecodeUPERTc)
	wwRT(t, c, "Te", x("Te"), (*sa.Te).Encode, (*sa.Te).EncodeUPER, sa.DecodeTe, sa.DecodeUPERTe)
	wwRT(t, c, "Tg", x("Tg"), (*sa.Tg).Encode, (*sa.Tg).EncodeUPER, sa.DecodeTg, sa.DecodeUPERTg)
}

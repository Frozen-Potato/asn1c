package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"testing"

	sa "asn1cgo.test/go/modulesetactualdefaults"
)

// Types written as actual parameters of object sets and objects (X.683 9.8).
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

func TestSetActualDefaults(t *testing.T) {
	c := os.Getenv("ASN1CGO_C_CONVERTER")
	x := func(pdu, e, v string) string {
		return "<" + pdu + "><i>1</i><v><" + e + ">" + v + "</" + e + "></v></" + pdu + ">"
	}
	abm := "<a>1</a><b><true/></b><m>2</m>"
	wrapped := "<x>" + abm + "</x><z><w>6</w></z>"
	wwRT(t, c, "Ti", x("Ti", "SEQUENCE", abm),
		(*sa.Ti).Encode, (*sa.Ti).EncodeUPER, sa.DecodeTi, sa.DecodeUPERTi)
	wwRT(t, c, "Td", x("Td", "Nm", abm),
		(*sa.Td).Encode, (*sa.Td).EncodeUPER, sa.DecodeTd, sa.DecodeUPERTd)
	wwRT(t, c, "Ui", x("Ui", "SEQUENCE", wrapped),
		(*sa.Ui).Encode, (*sa.Ui).EncodeUPER, sa.DecodeUi, sa.DecodeUPERUi)
	wwRT(t, c, "Vi", x("Vi", "SEQUENCE", abm),
		(*sa.Vi).Encode, (*sa.Vi).EncodeUPER, sa.DecodeVi, sa.DecodeUPERVi)
}

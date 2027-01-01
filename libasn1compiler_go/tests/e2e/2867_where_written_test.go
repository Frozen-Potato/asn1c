package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"testing"

	ref "asn1cgo.test/go/modulereferenceuser"
)

// Types written as actual parameters and values named where they are written
// (X.683 9.8, X.680 25.5). The octets to match come from the C converter,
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

func TestReferenceWhereWritten(t *testing.T) {
	c := os.Getenv("ASN1CGO_C_CONVERTER")
	wwRT(t, c, "T", "<T><a>7</a><b>abc</b><e><m/></e><s><INTEGER>7</INTEGER></s><z/></T>",
		(*ref.T).Encode, (*ref.T).EncodeUPER, ref.DecodeT, ref.DecodeUPERT)
	wwRT(t, c, "T", "<T><s/><z/></T>",
		(*ref.T).Encode, (*ref.T).EncodeUPER, ref.DecodeT, ref.DecodeUPERT)
	wwRT(t, c, "S", "<S><a>7</a><b><x>6</x></b></S>",
		(*ref.S).Encode, (*ref.S).EncodeUPER, ref.DecodeS, ref.DecodeUPERS)
	wwRT(t, c, "D", "<D><i>1</i><a>7</a><d><INTEGER>7</INTEGER></d></D>",
		(*ref.D).Encode, (*ref.D).EncodeUPER, ref.DecodeD, ref.DecodeUPERD)
	wwRT(t, c, "R", "<R><c><v>5</v></c><n><v>5</v></n><s><v>0011223344</v></s>"+
		"<f><v>zyx</v></f><m><v><a>5</a><e><k/></e></v></m></R>",
		(*ref.R).Encode, (*ref.R).EncodeUPER, ref.DecodeR, ref.DecodeUPERR)
}

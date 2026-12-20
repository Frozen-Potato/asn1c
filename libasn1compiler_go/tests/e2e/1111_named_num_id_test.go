package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	nn "asn1cgo.test/go/nnmod"
)

func nnCheckC(t *testing.T, pdu string, aper []byte) {
	t.Helper()
	bin := os.Getenv("ASN1CGO_C_CONVERTER")
	if bin == "" {
		return
	}
	f := filepath.Join(t.TempDir(), "in")
	if err := os.WriteFile(f, aper, 0o600); err != nil {
		t.Fatal(err)
	}
	out, err := exec.Command(bin, "-iaper", "-oaper", "-p", pdu, f).CombinedOutput()
	if err != nil || !bytes.Equal(out, aper) {
		t.Errorf("%s: C re-encoded APER %x != %x (%v)", pdu, out, aper, err)
	}
}

func TestNamedNumIds(t *testing.T) {
	cases := []struct {
		name string
		val  nn.P
	}{
		{"neg", nn.NewPIdNeg1(true)},
		{"zero", nn.NewPId0(false)},
		{"two", nn.NewPId2(42)},
		{"two-valref", nn.NewPId7()},
		{"seven2", nn.NewPSeven2(true)},
	}
	for _, c := range cases {
		aper, err := c.val.Encode()
		if err != nil {
			t.Fatalf("%s encode: %v", c.name, err)
		}
		got, err := nn.DecodeP(aper)
		if err != nil || !reflect.DeepEqual(*got, c.val) {
			t.Fatalf("%s APER round-trip: got=%+v err=%v want=%+v", c.name, got, err, c.val)
		}
		nnCheckC(t, "P", aper)
		jer, err := c.val.EncodeJER()
		if err != nil {
			t.Fatalf("%s JER encode: %v", c.name, err)
		}
		gotJ, err := nn.DecodeJERP(jer)
		if err != nil || !reflect.DeepEqual(*gotJ, c.val) {
			t.Fatalf("%s JER round-trip: got=%+v err=%v want=%+v (%s)", c.name, gotJ, err, c.val, jer)
		}
	}
}

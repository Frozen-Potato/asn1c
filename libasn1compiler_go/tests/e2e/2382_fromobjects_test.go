package modulevaluesfromobjects

import (
	"bytes"
	"testing"
)

// The octets are made by hand from X.691 13.2.6 and X.696 10.4, as in the C
// test check-2382: the values of an object set are not visible to PER and
// OER, a constraint applied before them is.

func vfoCheck[T comparable](t *testing.T, name string, in T, enc func() ([]byte, error),
	want []byte, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := enc()
	if err != nil {
		t.Fatalf("%s: encode: %v", name, err)
	}
	if !bytes.Equal(b, want) {
		t.Fatalf("%s: got %X, want %X", name, b, want)
	}
	got, err := dec(b)
	if err != nil || *got != in {
		t.Fatalf("%s: decode %X: got=%v err=%v", name, b, got, err)
	}
}

func TestValuesFromObjects(t *testing.T) {
	a, b, l, e, r, u := A(5), B(5), L(3), E(3), R(5), U(9)
	vfoCheck(t, "A UPER", a, a.EncodeUPER, []byte{0x01, 0x05}, DecodeUPERA)
	vfoCheck(t, "A APER", a, a.Encode, []byte{0x01, 0x05}, DecodeA)
	vfoCheck(t, "B UPER", b, b.EncodeUPER, []byte{0xA0}, DecodeUPERB)
	vfoCheck(t, "L UPER", l, l.EncodeUPER, []byte{0x01, 0x03}, DecodeUPERL)
	vfoCheck(t, "E UPER", e, e.EncodeUPER, []byte{0x01, 0x03}, DecodeUPERE)
	vfoCheck(t, "R UPER", r, r.EncodeUPER, []byte{0x01, 0x05}, DecodeUPERR)
	vfoCheck(t, "U UPER", u, u.EncodeUPER, []byte{0x01, 0x09}, DecodeUPERU)
}

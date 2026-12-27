package modulemixedbase

import (
	"bytes"
	"reflect"
	"testing"
)

// A REAL (1.5 | z) with z base 2 is a float64: 1.5 is the base 10 value
// (X.680 21.8) and is written in base 10 (X.690 8.5.4, 11.3.2), z in base 2.
// The octets are made by hand; the C test check-2356 has the same.

var (
	mixB15 = []byte{0x07, 0x03, '1', '5', '.', 'E', '-', '1'}
	mixZ   = []byte{0x03, 0x80, 0xfd, 0x05}
)

func mixCheck[T any](t *testing.T, name string, in *T, enc func() ([]byte, error),
	want []byte, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := enc()
	if err != nil {
		t.Fatalf("%s: encode: %v", name, err)
	}
	if want != nil && !bytes.Equal(b, want) {
		t.Fatalf("%s: got %X, want %X", name, b, want)
	}
	got, err := dec(b)
	if err != nil || !reflect.DeepEqual(got, in) {
		t.Fatalf("%s: decode %X: got=%+v err=%v", name, b, got, err)
	}
}

func TestMixedBase(t *testing.T) {
	a, z := MixA(1.5), MixA(0.625)
	mixCheck(t, "1.5 APER", &a, a.Encode, mixB15, DecodeMixA)
	mixCheck(t, "1.5 UPER", &a, a.EncodeUPER, mixB15, DecodeUPERMixA)
	mixCheck(t, "1.5 JER", &a, a.EncodeJER, []byte(`{"base10Value":1.5}`), DecodeJERMixA)
	mixCheck(t, "z APER", &z, z.Encode, mixZ, DecodeMixA)
	mixCheck(t, "z UPER", &z, z.EncodeUPER, mixZ, DecodeUPERMixA)
	mixCheck(t, "z JER", &z, z.EncodeJER, []byte(`0.625`), DecodeJERMixA)
	of := MixOf{1.5, 0.625}
	want := append(append([]byte{0x02}, mixB15...), mixZ...)
	mixCheck(t, "of APER", &of, of.Encode, want, DecodeMixOf)
	open := NewMixOpenId2(1.5)
	mixCheck(t, "open JER", &open, open.EncodeJER,
		[]byte(`{"id":2,"v":{"base10Value":1.5}}`), DecodeJERMixOpen)
	same := MixSame(1.5)
	mixCheck(t, "same APER", &same, same.Encode, []byte{0x03, 0x80, 0xff, 0x03}, DecodeMixSame)
}

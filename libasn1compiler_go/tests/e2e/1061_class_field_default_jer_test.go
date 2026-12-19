package e2e

import (
	"bytes"
	"testing"

	cf "asn1cgo.test/go/moduleclassfielddefault"
)

// Row 486 (286-class-field-default-OK): JER round-trip of Cs with
// all DEFAULT values (including decoding {"a":1} with every DEFAULT omitted)
// and with non-default values.
func Test1061ClassFieldDefaultJER(t *testing.T) {
	dec, err := cf.DecodeJERCs([]byte(`{"a":1}`))
	if err != nil {
		t.Fatalf("DecodeJERCs omitted defaults: %v", err)
	}
	if dec.A != 1 || dec.I != cf.CsIDefault || dec.B != cf.CsBDefault ||
		dec.E != cf.CsEDefault || dec.R != cf.CsRDefault ||
		!bytes.Equal(dec.O, cf.CsODefault) || dec.S != cf.CsSDefault ||
		dec.C != cf.CsCDefault || dec.Z != cf.CsZDefault ||
		dec.T != cf.CsTDefault || dec.U != cf.CsUDefault ||
		dec.Big != cf.CsBigDefault {
		t.Fatalf("DecodeJERCs omitted defaults mismatch: %+v", dec)
	}

	b, err := dec.EncodeJER()
	if err != nil {
		t.Fatalf("EncodeJER defaults: %v", err)
	}
	if _, err := cf.DecodeJERCs(b); err != nil {
		t.Fatalf("DecodeJERCs round-trip defaults (%s): %v", b, err)
	}

	other := &cf.Cs{
		A:   2,
		I:   99,
		B:   false,
		E:   2,
		R:   2.5,
		O:   []byte{0xde, 0xad},
		S:   "xy",
		C:   5,
		Z:   42,
		T:   11,
		U:   4,
		Big: 6000000000,
	}
	b2, err := other.EncodeJER()
	if err != nil {
		t.Fatalf("EncodeJER other: %v", err)
	}
	dec2, err := cf.DecodeJERCs(b2)
	if err != nil {
		t.Fatalf("DecodeJERCs other (%s): %v", b2, err)
	}
	if dec2.A != 2 || dec2.I != 99 || dec2.B != false || dec2.E != 2 ||
		dec2.R != 2.5 || !bytes.Equal(dec2.O, other.O) || dec2.S != "xy" ||
		dec2.C != 5 || dec2.Z != 42 || dec2.T != 11 || dec2.U != 4 ||
		dec2.Big != 6000000000 {
		t.Fatalf("DecodeJERCs other mismatch: %+v", dec2)
	}
}

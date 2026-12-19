package e2e

import (
	"bytes"
	"testing"

	cf "asn1cgo.test/go/moduleclassfielddefault"
)

// Row 486 (286-class-field-default-OK): DEFAULT members typed by
// class fields (no open type) round-trip with both their DEFAULT values and
// other values in PER (APER + UPER).
func Test1061ClassFieldDefault(t *testing.T) {
	dflt := &cf.Cs{
		A:   1,
		I:   cf.CsIDefault,
		B:   cf.CsBDefault,
		E:   cf.CsEDefault,
		R:   cf.CsRDefault,
		O:   append([]byte(nil), cf.CsODefault...),
		S:   cf.CsSDefault,
		C:   cf.CsCDefault,
		Z:   cf.CsZDefault,
		T:   cf.CsTDefault,
		U:   cf.CsUDefault,
		Big: cf.CsBigDefault,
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

	check := func(name string, v *cf.Cs) {
		t.Helper()
		b, err := v.Encode()
		if err != nil {
			t.Fatalf("%s: APER encode: %v", name, err)
		}
		got, err := cf.DecodeCs(b)
		if err != nil {
			t.Fatalf("%s: APER decode: %v", name, err)
		}
		if got.A != v.A || got.I != v.I || got.B != v.B || got.E != v.E ||
			got.R != v.R || !bytes.Equal(got.O, v.O) || got.S != v.S ||
			got.C != v.C || got.Z != v.Z || got.T != v.T || got.U != v.U ||
			got.Big != v.Big {
			t.Fatalf("%s: APER round-trip mismatch: got %+v want %+v", name, got, v)
		}
		ub, err := v.EncodeUPER()
		if err != nil {
			t.Fatalf("%s: UPER encode: %v", name, err)
		}
		ugot, err := cf.DecodeUPERCs(ub)
		if err != nil {
			t.Fatalf("%s: UPER decode: %v", name, err)
		}
		if ugot.A != v.A || ugot.I != v.I || ugot.B != v.B || ugot.E != v.E ||
			ugot.R != v.R || !bytes.Equal(ugot.O, v.O) || ugot.S != v.S ||
			ugot.C != v.C || ugot.Z != v.Z || ugot.T != v.T || ugot.U != v.U ||
			ugot.Big != v.Big {
			t.Fatalf("%s: UPER round-trip mismatch: got %+v want %+v", name, ugot, v)
		}
	}

	check("cs-all-default", dflt)
	check("cs-all-other", other)
}

package e2e

import (
	"bytes"
	"math"
	"reflect"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
	ti "asn1cgo.test/go/tableids"
)

// Tables whose id is not an INTEGER (tests/e2e/tableids.asn, test 330): the
// id of the object selects the open type as in C. Every value is encoded by
// Go, decoded back by Go and re-encoded bit-exact by the C converter; the
// APER bytes of the first cases are computed by hand (the table constraint is
// not a PER constraint, so the id is an unconstrained one: a length and the
// content octets, then the open type: a length and its encoding).
//
//	TiSeqO 'AB'H TRUE    -> 01 ab 01 80
//	TiSeqB TRUE  TRUE    -> 80 01 80  (1 bit, then the open type, aligned)
type tiEnc interface {
	Encode() ([]byte, error)
}

func tiCheck[T any](t *testing.T, name string, v *T, want []byte, dec func([]byte) (*T, error), pdu string) {
	t.Helper()
	b, err := any(v).(tiEnc).Encode()
	if err != nil {
		t.Fatalf("%s: encode: %v", name, err)
	}
	if want != nil && !bytes.Equal(b, want) {
		t.Fatalf("%s: encode % x, want % x", name, b, want)
	}
	back, err := dec(b)
	if err != nil {
		t.Fatalf("%s: decode: %v", name, err)
	}
	if !reflect.DeepEqual(back, v) {
		t.Fatalf("%s: decoded %+v, want %+v", name, back, v)
	}
	if bin := converter0(); bin != "" {
		if re := convPDU(t, bin, pdu, b, "-iaper", "-oaper"); !bytes.Equal(re, b) {
			t.Errorf("%s: C re-encode % x != % x", name, re, b)
		}
	}
}

func TestTableIds(t *testing.T) {
	tr, fa := true, false
	n7, n0 := int64(7), int64(0)
	hi := "hi"
	oct := []byte{9, 8}

	tiCheck(t, "O bool", &ti.TiSeqO{Id: []byte{0xab}, Value: ti.TiSeqOValue{Present: ti.TiSeqOValuePrBOOLEAN, BOOLEAN: &tr}},
		[]byte{0x01, 0xab, 0x01, 0x80}, ti.DecodeTiSeqO, "TiSeqO")
	tiCheck(t, "O int", &ti.TiSeqO{Id: []byte{1, 2}, Value: ti.TiSeqOValue{Present: ti.TiSeqOValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqO, "TiSeqO")
	tiCheck(t, "O str", &ti.TiSeqO{Id: []byte{0xff}, Value: ti.TiSeqOValue{Present: ti.TiSeqOValuePrUTF8String, UTF8String: &hi}},
		nil, ti.DecodeTiSeqO, "TiSeqO")
	tiCheck(t, "Ox", &ti.TiSeqOx{Id: []byte{0xab}, Value: ti.TiSeqOxValue{Present: ti.TiSeqOxValuePrBOOLEAN, BOOLEAN: &fa}},
		nil, ti.DecodeTiSeqOx, "TiSeqOx")
	// two ids, one alternative
	tiCheck(t, "Om 1", &ti.TiSeqOm{Id: []byte{0xab}, Value: ti.TiSeqOmValue{Present: ti.TiSeqOmValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqOm, "TiSeqOm")
	tiCheck(t, "Om 2", &ti.TiSeqOm{Id: []byte{1, 2}, Value: ti.TiSeqOmValue{Present: ti.TiSeqOmValuePrBOOLEAN, BOOLEAN: &fa}},
		nil, ti.DecodeTiSeqOm, "TiSeqOm")
	tiCheck(t, "Om 3", &ti.TiSeqOm{Id: []byte{3}, Value: ti.TiSeqOmValue{Present: ti.TiSeqOmValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqOm, "TiSeqOm")
	// OPTIONAL open type: present, absent
	tiCheck(t, "Oopt present", &ti.TiSeqOopt{Id: []byte{0xab}, Value: &ti.TiSeqOoptValue{Present: ti.TiSeqOoptValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqOopt, "TiSeqOopt")
	tiCheck(t, "Oopt absent", &ti.TiSeqOopt{Id: []byte{1, 2}}, nil, ti.DecodeTiSeqOopt, "TiSeqOopt")
	tiCheck(t, "Oz", &ti.TiSeqOz{Z: true, Id: []byte{0xab}, Value: ti.TiSeqOzValue{Present: ti.TiSeqOzValuePrBOOLEAN, BOOLEAN: &tr}, Y: true},
		nil, ti.DecodeTiSeqOz, "TiSeqOz")
	tiCheck(t, "Set", &ti.TiSetO{Id: []byte{1, 2}, Value: ti.TiSetOValue{Present: ti.TiSetOValuePrINTEGER09, INTEGER09: &n0}},
		nil, ti.DecodeTiSetO, "TiSetO")
	tiCheck(t, "Rev", &ti.TiRevO{Id: []byte{0xff}, Value: ti.TiRevOValue{Present: ti.TiRevOValuePrUTF8String, UTF8String: &hi}},
		nil, ti.DecodeTiRevO, "TiRevO")

	tiCheck(t, "B true", &ti.TiSeqB{Id: true, Value: ti.TiSeqBValue{Present: ti.TiSeqBValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqB, "TiSeqB")
	tiCheck(t, "B false", &ti.TiSeqB{Id: false, Value: ti.TiSeqBValue{Present: ti.TiSeqBValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqB, "TiSeqB")
	tiCheck(t, "S abc", &ti.TiSeqS{Id: "abc", Value: ti.TiSeqSValue{Present: ti.TiSeqSValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqS, "TiSeqS")
	tiCheck(t, "S quote", &ti.TiSeqS{Id: `x"y`, Value: ti.TiSeqSValue{Present: ti.TiSeqSValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqS, "TiSeqS")
	tiCheck(t, "M ab", &ti.TiSeqM{Id: "ab", Value: ti.TiSeqMValue{Present: ti.TiSeqMValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqM, "TiSeqM")
	tiCheck(t, "M xy", &ti.TiSeqM{Id: "xy", Value: ti.TiSeqMValue{Present: ti.TiSeqMValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqM, "TiSeqM")
	tiCheck(t, "N", &ti.TiSeqN{Value: ti.TiSeqNValue{Present: ti.TiSeqNValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqN, "TiSeqN")
	rv := func(id float64, v ti.TiSeqRValue) *ti.TiSeqR { return &ti.TiSeqR{Id: id, Value: v} }
	tiCheck(t, "R 0", rv(0, ti.TiSeqRValue{Present: ti.TiSeqRValuePrBOOLEAN, BOOLEAN: &tr}), nil, ti.DecodeTiSeqR, "TiSeqR")
	tiCheck(t, "R 1.5", rv(1.5, ti.TiSeqRValue{Present: ti.TiSeqRValuePrINTEGER09, INTEGER09: &n7}), nil, ti.DecodeTiSeqR, "TiSeqR")
	tiCheck(t, "R -2.25", rv(-2.25, ti.TiSeqRValue{Present: ti.TiSeqRValuePrUTF8String, UTF8String: &hi}), nil, ti.DecodeTiSeqR, "TiSeqR")
	// minus zero is another value than zero (X.680 21.8)
	tiCheck(t, "R -0", rv(math.Copysign(0, -1), ti.TiSeqRValue{Present: ti.TiSeqRValuePrOCTETSTRINGSIZE14, OCTETSTRINGSIZE14: &oct}), nil, ti.DecodeTiSeqR, "TiSeqR")
	tiCheck(t, "U", &ti.TiSeqU{Id: "210101123000Z", Value: ti.TiSeqUValue{Present: ti.TiSeqUValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqU, "TiSeqU")
	for _, tc := range []struct {
		name, id, canonId string
		val               ti.TiSeqUValue
	}{
		{"U offset", "2101011330+0100", "210101123000Z", ti.TiSeqUValue{Present: ti.TiSeqUValuePrINTEGER09, INTEGER09: &n7}},
	} {
		v := &ti.TiSeqU{Id: tc.id, Value: tc.val}
		b, err := v.Encode()
		if err != nil {
			t.Fatalf("%s: encode: %v", tc.name, err)
		}
		back, err := ti.DecodeTiSeqU(b)
		if err != nil {
			t.Fatalf("%s: decode: %v", tc.name, err)
		}
		if back.Id != tc.canonId || !reflect.DeepEqual(back.Value, tc.val) {
			t.Fatalf("%s: got %+v, want id=%q val=%+v", tc.name, back, tc.canonId, tc.val)
		}
		if bin := converter0(); bin != "" {
			if re := convPDU(t, bin, "TiSeqU", b, "-iaper", "-oaper"); !bytes.Equal(re, b) {
				t.Errorf("%s: C re-encode % x != % x", tc.name, re, b)
			}
		}
	}
	tiCheck(t, "G", &ti.TiSeqG{Id: "20200101000000Z", Value: ti.TiSeqGValue{Present: ti.TiSeqGValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqG, "TiSeqG")
	for _, tc := range []struct {
		name, id, canonId string
		val               ti.TiSeqGValue
	}{
		{"G offset", "20200101010000+0100", "20200101000000Z", ti.TiSeqGValue{Present: ti.TiSeqGValuePrBOOLEAN, BOOLEAN: &tr}},
		{"G frac", "20210101120000.50Z", "20210101120000.5Z", ti.TiSeqGValue{Present: ti.TiSeqGValuePrINTEGER09, INTEGER09: &n7}},
	} {
		v := &ti.TiSeqG{Id: tc.id, Value: tc.val}
		b, err := v.Encode()
		if err != nil {
			t.Fatalf("%s: encode: %v", tc.name, err)
		}
		back, err := ti.DecodeTiSeqG(b)
		if err != nil {
			t.Fatalf("%s: decode: %v", tc.name, err)
		}
		if back.Id != tc.canonId || !reflect.DeepEqual(back.Value, tc.val) {
			t.Fatalf("%s: got %+v, want id=%q val=%+v", tc.name, back, tc.canonId, tc.val)
		}
		if bin := converter0(); bin != "" {
			if re := convPDU(t, bin, "TiSeqG", b, "-iaper", "-oaper"); !bytes.Equal(re, b) {
				t.Errorf("%s: C re-encode % x != % x", tc.name, re, b)
			}
		}
	}
	{
		def := &ti.TiSeqGDef{T: "20200101010000+0100", U: "200101010000+0100"}
		b, err := def.Encode()
		if err != nil {
			t.Fatalf("TiSeqGDef Encode: %v", err)
		}
		got, err := ti.DecodeTiSeqGDef(b)
		if err != nil {
			t.Fatalf("TiSeqGDef Decode: %v", err)
		}
		if got.T != "20200101000000Z" || got.U != "2001010000Z" {
			t.Fatalf("TiSeqGDef roundtrip: got (%q, %q)", got.T, got.U)
		}
	}
	tiCheck(t, "T named id", &ti.TiSeqT{Id: []byte{1, 2}, Value: ti.TiSeqTValue{Present: ti.TiSeqTValuePrINTEGER09, INTEGER09: &n7}},
		nil, ti.DecodeTiSeqT, "TiSeqT")
	tiCheck(t, "T named id 1", &ti.TiSeqT{Id: []byte{1}, Value: ti.TiSeqTValue{Present: ti.TiSeqTValuePrBOOLEAN, BOOLEAN: &tr}},
		nil, ti.DecodeTiSeqT, "TiSeqT")
	balanced(t, "tableids")
}

// An id of no row is ErrIOCUnknown, an id with the alternative of another row
// ErrIOCMismatch, a value without an alternative ErrChoiceNothing.
func TestTableIdsErrors(t *testing.T) {
	tr := true
	n7 := int64(7)
	bv := ti.TiSeqOValue{Present: ti.TiSeqOValuePrBOOLEAN, BOOLEAN: &tr}
	_, err := (&ti.TiSeqO{Id: []byte{0x99}, Value: bv}).Encode()
	wantErr(t, "O unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqO{Id: []byte{}, Value: bv}).Encode()
	wantErr(t, "O empty id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqO{Id: []byte{0xab, 0}, Value: bv}).Encode()
	wantErr(t, "O longer id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqO{Id: []byte{1, 2}, Value: bv}).Encode()
	wantErr(t, "O id of another row", err, rt.ErrIOCMismatch)
	_, err = (&ti.TiSeqO{Id: []byte{0xab}}).Encode()
	wantErr(t, "O no alternative", err, rt.ErrChoiceNothing)
	_, err = (&ti.TiSeqOx{Id: []byte{0x99}, Value: ti.TiSeqOxValue{Present: ti.TiSeqOxValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "Ox unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqS{Id: "ABC", Value: ti.TiSeqSValue{Present: ti.TiSeqSValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "S unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqS{Id: "abc", Value: ti.TiSeqSValue{Present: ti.TiSeqSValuePrINTEGER09, INTEGER09: &n7}}).Encode()
	wantErr(t, "S mismatch", err, rt.ErrIOCMismatch)
	_, err = (&ti.TiSeqR{Id: 2, Value: ti.TiSeqRValue{Present: ti.TiSeqRValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "R unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ti.TiSeqR{Id: math.Copysign(0, -1), Value: ti.TiSeqRValue{Present: ti.TiSeqRValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "R minus zero is not zero", err, rt.ErrIOCMismatch)
	_, err = (&ti.TiSeqB{Id: false, Value: ti.TiSeqBValue{Present: ti.TiSeqBValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "B mismatch", err, rt.ErrIOCMismatch)
	_, err = (&ti.TiSeqOopt{Id: []byte{0x99}}).Encode()
	wantErr(t, "Oopt absent, unknown id", err, rt.ErrIOCUnknown)

	// decoding: the id of a wire that is in no row is refused by the C decoder
	b, err := (&ti.TiSeqO{Id: []byte{0xab}, Value: bv}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	b[1] = 0x77
	_, err = ti.DecodeTiSeqO(b)
	wantErr(t, "decode unknown id", err, rt.ErrDecode)
}

// The id alone, with the table constraint of the object set: a CHOICE
// alternative, the element of a SEQUENCE OF and a type of its own.
func TestTableIdsConstrained(t *testing.T) {
	tiCheck(t, "ChO id", &ti.TiChO{Present: ti.TiChOPrId, Id: &[]byte{0xab}}, nil, ti.DecodeTiChO, "TiChO")
	tiCheck(t, "ChO n", &ti.TiChO{Present: ti.TiChOPrN}, nil, ti.DecodeTiChO, "TiChO")
	tiCheck(t, "SofS", &ti.TiSofS{"abc", `x"y`}, nil, ti.DecodeTiSofS, "TiSofS")
	tr := ti.TiTopB(true)
	tiCheck(t, "TopB", &tr, nil, ti.DecodeTiTopB, "TiTopB")
	_, err := (&ti.TiChO{Present: ti.TiChOPrId, Id: &[]byte{0x42}}).Encode()
	wantErr(t, "ChO id of no object", err, rt.ErrConstraint)
	_, err = (&ti.TiSofS{"abc", "zzz"}).Encode()
	wantErr(t, "SofS id of no object", err, rt.ErrConstraint)
	balanced(t, "tableids-constrained")
}

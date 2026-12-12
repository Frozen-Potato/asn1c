package e2e

import (
	"testing"

	t2 "asn1cgo.test/go/tableids2"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Tables whose id is an OBJECT IDENTIFIER, a RELATIVE-OID or a constructed
// value (tests/e2e/tableids2.asn, KNOWN-ISSUES row 239): the id selects the
// open type as in C, ids being equal when their abstract values are. Every
// value is encoded by Go, decoded back by Go and re-encoded bit-exact by the
// C converter (pmCheck). Hand-computed APER:
//
//	T2SeqO { 1 2 3 } TRUE        -> 02 2a 03 01 80
func TestTableIds2Oid(t *testing.T) {
	tr, fa := true, false
	n7 := int64(7)
	hi := "hi"
	bv := t2.T2SeqOValue{Present: t2.T2SeqOValuePrBOOLEAN, BOOLEAN: &tr}
	iv := t2.T2SeqOValue{Present: t2.T2SeqOValuePrINTEGER09, INTEGER09: &n7}
	sv := t2.T2SeqOValue{Present: t2.T2SeqOValuePrUTF8String, UTF8String: &hi}
	pmCheck(t, "O 1.2.3", &t2.T2SeqO{Id: []uint64{1, 2, 3}, Value: bv}, []byte{0x02, 0x2a, 0x03, 0x01, 0x80}, t2.DecodeT2SeqO, "T2SeqO")
	pmCheck(t, "O 1.2.840.113549", &t2.T2SeqO{Id: []uint64{1, 2, 840, 113549}, Value: iv}, nil, t2.DecodeT2SeqO, "T2SeqO")
	pmCheck(t, "O 2.999.max", &t2.T2SeqO{Id: []uint64{2, 999, 4294967295}, Value: sv}, nil, t2.DecodeT2SeqO, "T2SeqO")
	pmCheck(t, "Ox", &t2.T2SeqOx{Id: []uint64{1, 2, 3}, Value: t2.T2SeqOxValue{Present: t2.T2SeqOxValuePrBOOLEAN, BOOLEAN: &fa}}, nil, t2.DecodeT2SeqOx, "T2SeqOx")
	pmCheck(t, "Oopt present", &t2.T2SeqOopt{Id: []uint64{1, 2, 3}, Value: &t2.T2SeqOoptValue{Present: t2.T2SeqOoptValuePrBOOLEAN, BOOLEAN: &tr}}, nil, t2.DecodeT2SeqOopt, "T2SeqOopt")
	pmCheck(t, "Oopt absent", &t2.T2SeqOopt{Id: []uint64{1, 2, 840, 113549}}, nil, t2.DecodeT2SeqOopt, "T2SeqOopt")
	pmCheck(t, "Set", &t2.T2SetO{Id: []uint64{1, 2, 840, 113549}, Value: t2.T2SetOValue{Present: t2.T2SetOValuePrINTEGER09, INTEGER09: &n7}}, nil, t2.DecodeT2SetO, "T2SetO")
	rv := func(id []uint64, v t2.T2SeqRValue) *t2.T2SeqR { return &t2.T2SeqR{Id: id, Value: v} }
	pmCheck(t, "R 1.2", rv([]uint64{1, 2}, t2.T2SeqRValue{Present: t2.T2SeqRValuePrBOOLEAN, BOOLEAN: &tr}), nil, t2.DecodeT2SeqR, "T2SeqR")
	pmCheck(t, "R 3", rv([]uint64{3}, t2.T2SeqRValue{Present: t2.T2SeqRValuePrINTEGER09, INTEGER09: &n7}), nil, t2.DecodeT2SeqR, "T2SeqR")
	pmCheck(t, "R 4.5.6", rv([]uint64{4, 5, 6}, t2.T2SeqRValue{Present: t2.T2SeqRValuePrUTF8String, UTF8String: &hi}), nil, t2.DecodeT2SeqR, "T2SeqR")

	_, err := (&t2.T2SeqO{Id: []uint64{1, 2, 4}, Value: bv}).Encode()
	wantErr(t, "O unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqO{Id: []uint64{1, 2}, Value: bv}).Encode()
	wantErr(t, "O prefix of an id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqO{Id: []uint64{1, 2, 3, 4}, Value: bv}).Encode()
	wantErr(t, "O longer id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqO{Id: []uint64{1, 2, 840, 113549}, Value: bv}).Encode()
	wantErr(t, "O id of another row", err, rt.ErrIOCMismatch)
	_, err = (&t2.T2SeqO{Id: []uint64{1, 2, 3}}).Encode()
	wantErr(t, "O no alternative", err, rt.ErrChoiceNothing)
	_, err = (&t2.T2SeqOopt{Id: []uint64{2, 9}}).Encode()
	wantErr(t, "Oopt absent, unknown id", err, rt.ErrIOCUnknown)
	_, err = rv([]uint64{3, 1}, t2.T2SeqRValue{Present: t2.T2SeqRValuePrBOOLEAN, BOOLEAN: &tr}).Encode()
	wantErr(t, "R unknown id", err, rt.ErrIOCUnknown)
	_, err = rv([]uint64{1, 2}, t2.T2SeqRValue{Present: t2.T2SeqRValuePrINTEGER09, INTEGER09: &n7}).Encode()
	wantErr(t, "R mismatch", err, rt.ErrIOCMismatch)

	// decoding: an id of the wire that is in no row is refused by the C decoder
	b, err := (&t2.T2SeqO{Id: []uint64{1, 2, 3}, Value: bv}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	b[3] = 0x77
	_, err = t2.DecodeT2SeqO(b)
	wantErr(t, "decode unknown id", err, rt.ErrDecode)

	// the id alone, with the table constraint of the object set
	pmCheck(t, "ChO id", &t2.T2ChO{Present: t2.T2ChOPrId, Id: &[]uint64{1, 2, 3}}, nil, t2.DecodeT2ChO, "T2ChO")
	pmCheck(t, "ChO n", &t2.T2ChO{Present: t2.T2ChOPrN}, nil, t2.DecodeT2ChO, "T2ChO")
	pmCheck(t, "SofO", &t2.T2SofO{{1, 2, 3}, {2, 999, 4294967295}}, nil, t2.DecodeT2SofO, "T2SofO")
	top := t2.T2TopO{1, 2, 3}
	pmCheck(t, "TopO", &top, nil, t2.DecodeT2TopO, "T2TopO")
	_, err = (&t2.T2SofO{{1, 2, 3}, {2, 7}}).Encode()
	wantErr(t, "SofO id of no object", err, rt.ErrConstraint)
	balanced(t, "tableids2-oid")
}

// the values the composite id tests point to
var (
	t2tr, t2n7, t2hi             = true, int64(7), "hi"
	t2one, t2two, t2four, t2five = int64(1), int64(2), int64(4), int64(5)
	t2ab, t2x                    = "ab", "x"
)

// The id of an object is one abstract value written one way (X.682 10.19 a):
// a SET OF in another order, a SET in another order, a member that holds its
// DEFAULT and a member that is absent are the same id as the row's, the
// elements of a SEQUENCE OF are ordered. The id kinds: P SEQUENCE, T SET,
// C CHOICE, L SEQUENCE OF, M SET OF, E extensible SEQUENCE, D DEFAULT member,
// N nested.

func TestTableIds2CompositeP(t *testing.T) {
	pmCheck(t, "P row 0", &t2.T2SeqP{Id: t2.T2Pair{A: 1, B: true}, Value: t2.T2SeqPValue{Present: t2.T2SeqPValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqP, "T2SeqP")
	pmCheck(t, "P row 1", &t2.T2SeqP{Id: t2.T2Pair{A: 2, B: false}, Value: t2.T2SeqPValue{Present: t2.T2SeqPValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqP, "T2SeqP")
	pmCheck(t, "P row 2", &t2.T2SeqP{Id: t2.T2Pair{A: 3, B: true}, Value: t2.T2SeqPValue{Present: t2.T2SeqPValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqP, "T2SeqP")
	_, err := (&t2.T2SeqP{Id: t2.T2Pair{A: 4, B: true}, Value: t2.T2SeqPValue{Present: t2.T2SeqPValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "P unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqP{Id: t2.T2Pair{A: 1, B: true}, Value: t2.T2SeqPValue{Present: t2.T2SeqPValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "P mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-P")
}

func TestTableIds2CompositeT(t *testing.T) {
	pmCheck(t, "T row 0", &t2.T2SeqT{Id: t2.T2Uset{X: 1, Y: true}, Value: t2.T2SeqTValue{Present: t2.T2SeqTValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqT, "T2SeqT")
	pmCheck(t, "T row 1", &t2.T2SeqT{Id: t2.T2Uset{X: 2, Y: false}, Value: t2.T2SeqTValue{Present: t2.T2SeqTValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqT, "T2SeqT")
	pmCheck(t, "T row 2", &t2.T2SeqT{Id: t2.T2Uset{X: 3, Y: true}, Value: t2.T2SeqTValue{Present: t2.T2SeqTValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqT, "T2SeqT")
	_, err := (&t2.T2SeqT{Id: t2.T2Uset{X: 1, Y: false}, Value: t2.T2SeqTValue{Present: t2.T2SeqTValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "T unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqT{Id: t2.T2Uset{X: 1, Y: true}, Value: t2.T2SeqTValue{Present: t2.T2SeqTValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "T mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-T")
}

func TestTableIds2CompositeC(t *testing.T) {
	pmCheck(t, "C row 0", &t2.T2SeqC{Id: t2.T2Uch{Present: t2.T2UchPrN, N: &t2one}, Value: t2.T2SeqCValue{Present: t2.T2SeqCValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqC, "T2SeqC")
	pmCheck(t, "C row 1", &t2.T2SeqC{Id: t2.T2Uch{Present: t2.T2UchPrS, S: &t2ab}, Value: t2.T2SeqCValue{Present: t2.T2SeqCValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqC, "T2SeqC")
	pmCheck(t, "C row 2", &t2.T2SeqC{Id: t2.T2Uch{Present: t2.T2UchPrN, N: &t2five}, Value: t2.T2SeqCValue{Present: t2.T2SeqCValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqC, "T2SeqC")
	_, err := (&t2.T2SeqC{Id: t2.T2Uch{Present: t2.T2UchPrN, N: &t2two}, Value: t2.T2SeqCValue{Present: t2.T2SeqCValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "C unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqC{Id: t2.T2Uch{Present: t2.T2UchPrN, N: &t2one}, Value: t2.T2SeqCValue{Present: t2.T2SeqCValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "C mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-C")
}

func TestTableIds2CompositeL(t *testing.T) {
	pmCheck(t, "L row 0", &t2.T2SeqL{Id: t2.T2Ulist{1, 2}, Value: t2.T2SeqLValue{Present: t2.T2SeqLValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqL, "T2SeqL")
	pmCheck(t, "L row 1", &t2.T2SeqL{Id: t2.T2Ulist{2, 1}, Value: t2.T2SeqLValue{Present: t2.T2SeqLValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqL, "T2SeqL")
	pmCheck(t, "L row 2", &t2.T2SeqL{Id: nil, Value: t2.T2SeqLValue{Present: t2.T2SeqLValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqL, "T2SeqL")
	_, err := (&t2.T2SeqL{Id: t2.T2Ulist{1}, Value: t2.T2SeqLValue{Present: t2.T2SeqLValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "L unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqL{Id: t2.T2Ulist{1, 2}, Value: t2.T2SeqLValue{Present: t2.T2SeqLValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "L mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-L")
}

func TestTableIds2CompositeM(t *testing.T) {
	pmCheck(t, "M row 0", &t2.T2SeqM{Id: t2.T2Umset{1, 2}, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqM, "T2SeqM")
	// the elements of a SET OF are in any order: {2, 1} is the id of row 0,
	// the PER encoding sorts them
	{
		b, err := (&t2.T2SeqM{Id: t2.T2Umset{2, 1}, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
		if err != nil {
			t.Fatal(err)
		}
		back, err := t2.DecodeT2SeqM(b)
		if err != nil || len(back.Id) != 2 || back.Id[0] != 1 || back.Id[1] != 2 || back.Value.Present != t2.T2SeqMValuePrBOOLEAN {
			t.Errorf("M {2, 1}: %+v, %v", back, err)
		}
	}
	pmCheck(t, "M row 2", &t2.T2SeqM{Id: t2.T2Umset{3}, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqM, "T2SeqM")
	pmCheck(t, "M row 3", &t2.T2SeqM{Id: nil, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqM, "T2SeqM")
	_, err := (&t2.T2SeqM{Id: t2.T2Umset{1}, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "M unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqM{Id: t2.T2Umset{1, 2}, Value: t2.T2SeqMValue{Present: t2.T2SeqMValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "M mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-M")
}

func TestTableIds2CompositeE(t *testing.T) {
	pmCheck(t, "E row 0", &t2.T2SeqE{Id: t2.T2Ext{A: 1}, Value: t2.T2SeqEValue{Present: t2.T2SeqEValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqE, "T2SeqE")
	pmCheck(t, "E row 1", &t2.T2SeqE{Id: t2.T2Ext{A: 2}, Value: t2.T2SeqEValue{Present: t2.T2SeqEValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqE, "T2SeqE")
	pmCheck(t, "E row 2", &t2.T2SeqE{Id: t2.T2Ext{A: 3}, Value: t2.T2SeqEValue{Present: t2.T2SeqEValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqE, "T2SeqE")
	_, err := (&t2.T2SeqE{Id: t2.T2Ext{A: 4}, Value: t2.T2SeqEValue{Present: t2.T2SeqEValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "E unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqE{Id: t2.T2Ext{A: 1}, Value: t2.T2SeqEValue{Present: t2.T2SeqEValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "E mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-E")
}

func TestTableIds2CompositeD(t *testing.T) {
	pmCheck(t, "D row 0", &t2.T2SeqD{Id: t2.T2Dflt{A: 1, B: true}, Value: t2.T2SeqDValue{Present: t2.T2SeqDValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqD, "T2SeqD")
	pmCheck(t, "D row 1", &t2.T2SeqD{Id: t2.T2Dflt{A: 2, B: false}, Value: t2.T2SeqDValue{Present: t2.T2SeqDValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqD, "T2SeqD")
	pmCheck(t, "D row 2", &t2.T2SeqD{Id: t2.T2Dflt{A: 3, B: true, C: &t2four}, Value: t2.T2SeqDValue{Present: t2.T2SeqDValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqD, "T2SeqD")
	_, err := (&t2.T2SeqD{Id: t2.T2Dflt{A: 3, B: true}, Value: t2.T2SeqDValue{Present: t2.T2SeqDValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "D unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqD{Id: t2.T2Dflt{A: 1, B: true}, Value: t2.T2SeqDValue{Present: t2.T2SeqDValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "D mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-D")
}

func TestTableIds2CompositeN(t *testing.T) {
	pmCheck(t, "N row 0", &t2.T2SeqN{Id: t2.T2Nest{P: t2.T2Pair{A: 1, B: true}, Ch: t2.T2Uch{Present: t2.T2UchPrN, N: &t2one}, L: t2.T2Ulist{1}}, Value: t2.T2SeqNValue{Present: t2.T2SeqNValuePrBOOLEAN, BOOLEAN: &t2tr}}, nil, t2.DecodeT2SeqN, "T2SeqN")
	pmCheck(t, "N row 1", &t2.T2SeqN{Id: t2.T2Nest{P: t2.T2Pair{A: 2, B: false}, Ch: t2.T2Uch{Present: t2.T2UchPrS, S: &t2x}}, Value: t2.T2SeqNValue{Present: t2.T2SeqNValuePrINTEGER09, INTEGER09: &t2n7}}, nil, t2.DecodeT2SeqN, "T2SeqN")
	pmCheck(t, "N row 2", &t2.T2SeqN{Id: t2.T2Nest{P: t2.T2Pair{A: 3, B: true}, Ch: t2.T2Uch{Present: t2.T2UchPrN, N: &t2two}, L: t2.T2Ulist{2, 3}}, Value: t2.T2SeqNValue{Present: t2.T2SeqNValuePrUTF8String, UTF8String: &t2hi}}, nil, t2.DecodeT2SeqN, "T2SeqN")
	_, err := (&t2.T2SeqN{Id: t2.T2Nest{P: t2.T2Pair{A: 3, B: true}, Ch: t2.T2Uch{Present: t2.T2UchPrN, N: &t2two}, L: t2.T2Ulist{3, 2}}, Value: t2.T2SeqNValue{Present: t2.T2SeqNValuePrBOOLEAN, BOOLEAN: &t2tr}}).Encode()
	wantErr(t, "N unknown id", err, rt.ErrIOCUnknown)
	_, err = (&t2.T2SeqN{Id: t2.T2Nest{P: t2.T2Pair{A: 1, B: true}, Ch: t2.T2Uch{Present: t2.T2UchPrN, N: &t2one}, L: t2.T2Ulist{1}}, Value: t2.T2SeqNValue{Present: t2.T2SeqNValuePrINTEGER09, INTEGER09: &t2n7}}).Encode()
	wantErr(t, "N mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "tableids2-N")
}

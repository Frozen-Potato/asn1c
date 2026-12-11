package e2e

import (
	"bytes"
	"os"
	"reflect"
	"testing"

	pm "asn1cgo.test/go/ptrmembers"
)

// Mandatory members written with RepresentAsPointer (tests/e2e/ptrmember.asn,
// test 310). The C tree slot is a pointer, the Go field a plain value: Encode
// allocates the slot, Decode follows it. The expected APER bytes are
// hand-computed; the C converter re-encodes every vector bit-exact.
//
//	PmSeq a {k, d 3}, z    -> 60    (a preamble 0, k 1, z 1)
//	PmSeq a {k, d 5}, z    -> d6    (preamble 1, k 1, d 0101, z 1)
//	PmChoice a k, z        -> 60    PmChoice a n 5, z -> ac
//	PmList a [1 2], z      -> 02 12 80
//	PmEnum a y, z          -> c0    PmNest b {k, d 4}, c 0, z -> 50
//	PmOpt a absent, z      -> 40    PmOpt a {k}, z -> e0
//	PmNull z               -> 80    PmNullNest {k}, z -> c0
//	PmScalarAlt a 5        -> 01 40 PmScalarAlt c (NULL) -> 08
//
// converter0 is the C converter, "" when the test is run without it.
func converter0() string { return os.Getenv("ASN1CGO_C_CONVERTER") }

type pmEnc interface {
	Encode() ([]byte, error)
}

func pmCheck[T any](t *testing.T, name string, v *T, want []byte, dec func([]byte) (*T, error), pdu string) {
	t.Helper()
	b, err := any(v).(pmEnc).Encode()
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

func TestPtrMembers(t *testing.T) {
	tr := true
	five := int64(5)
	pmCheck(t, "PmSeq d default", &pm.PmSeq{A: pm.PmSeqA{K: true, D: 3}, Z: true}, []byte{0x60}, pm.DecodePmSeq, "PmSeq")
	pmCheck(t, "PmSeq d 5", &pm.PmSeq{A: pm.PmSeqA{K: true, D: 5}, Z: true}, []byte{0xd6}, pm.DecodePmSeq, "PmSeq")
	pmCheck(t, "PmSet d default", &pm.PmSet{A: pm.PmSetA{K: true, D: 3}, Z: true}, []byte{0x60}, pm.DecodePmSet, "PmSet")
	pmCheck(t, "PmSet d 5", &pm.PmSet{A: pm.PmSetA{K: true, D: 5}, Z: true}, []byte{0xd6}, pm.DecodePmSet, "PmSet")
	pmCheck(t, "PmChoice k", &pm.PmChoice{A: pm.PmChoiceA{Present: pm.PmChoiceAPrK, K: &tr}, Z: true}, []byte{0x60}, pm.DecodePmChoice, "PmChoice")
	pmCheck(t, "PmChoice n", &pm.PmChoice{A: pm.PmChoiceA{Present: pm.PmChoiceAPrN, N: &five}, Z: true}, []byte{0xac}, pm.DecodePmChoice, "PmChoice")
	pmCheck(t, "PmList", &pm.PmList{A: pm.PmListA{1, 2}, Z: true}, []byte{0x02, 0x12, 0x80}, pm.DecodePmList, "PmList")
	pmCheck(t, "PmSetOf", &pm.PmSetOf{A: pm.PmSetOfA{{K: true}, {K: true}}, Z: true}, nil, pm.DecodePmSetOf, "PmSetOf")
	pmCheck(t, "PmEnum", &pm.PmEnum{A: pm.PmEnumAY, Z: true}, []byte{0xc0}, pm.DecodePmEnum, "PmEnum")
	pmCheck(t, "PmNest", &pm.PmNest{A: pm.PmNestA{B: pm.PmNestAB{K: true, D: 4}}, Z: true}, []byte{0x50}, pm.DecodePmNest, "PmNest")
	pmCheck(t, "PmNest d 9", &pm.PmNest{A: pm.PmNestA{B: pm.PmNestAB{K: true, D: 9}, C: true}, Z: true}, nil, pm.DecodePmNest, "PmNest")
	pmCheck(t, "PmOpt absent", &pm.PmOpt{Z: true}, []byte{0x40}, pm.DecodePmOpt, "PmOpt")
	pmCheck(t, "PmOpt present", &pm.PmOpt{A: &pm.PmOptA{K: true}, Z: true}, []byte{0xe0}, pm.DecodePmOpt, "PmOpt")
	pmCheck(t, "PmExt absent", &pm.PmExt{Z: true}, nil, pm.DecodePmExt, "PmExt")
	pmCheck(t, "PmExt present", &pm.PmExt{Z: true, Ext1: &pm.PmExtExt1{A: pm.PmExtExt1A{K: true}, B: &pm.PmExtExt1B{K: true}}}, nil, pm.DecodePmExt, "PmExt")
	pmCheck(t, "PmExt b absent", &pm.PmExt{Z: false, Ext1: &pm.PmExtExt1{A: pm.PmExtExt1A{K: true}}}, nil, pm.DecodePmExt, "PmExt")
	pmCheck(t, "PmDef default", &pm.PmDef{A: pm.PmDefADefault(), Z: true}, nil, pm.DecodePmDef, "PmDef")
	pmCheck(t, "PmDef other", &pm.PmDef{A: pm.PmDefA{K: false, D: 8}, Z: true}, nil, pm.DecodePmDef, "PmDef")
	pmCheck(t, "PmRef", &pm.PmRef{A: pm.PmPt{X: 2, Y: 7}, Z: true}, nil, pm.DecodePmRef, "PmRef")
	pmCheck(t, "PmRef y", &pm.PmRef{A: pm.PmPt{X: 2, Y: 1}, Z: true}, nil, pm.DecodePmRef, "PmRef")
	pmCheck(t, "PmLst", &pm.PmLst{{A: pm.PmLstMemberA{K: true, D: 3}, Z: true}, {A: pm.PmLstMemberA{K: false, D: 6}}}, nil, pm.DecodePmLst, "PmLst")
	pmCheck(t, "PmOwn", &pm.PmOwn{A: pm.PmOwnA{P: pm.PmOwnAPDefault(), K: true}, Z: true}, nil, pm.DecodePmOwn, "PmOwn")
	pmCheck(t, "PmAlt x", &pm.PmAlt{Present: pm.PmAltPrX, X: &pm.PmAltX{A: pm.PmAltXA{K: true, D: 9}, Z: true}}, nil, pm.DecodePmAlt, "PmAlt")
	pmCheck(t, "PmLeaf", &pm.PmLeaf{A: true, B: 7, C: -4999999999, D: []byte{1, 2, 3}, E: "hi",
		F: pm.BitString{Bytes: []byte{0xa0}, BitsUnused: 4}, G: []uint64{1, 2, 840, 5}, I: 9, J: pm.PmColGreen,
		L: pm.PmOct{9, 8}, Z: true}, nil, pm.DecodePmLeaf, "PmLeaf")
	pmCheck(t, "PmLeaf zero", &pm.PmLeaf{F: pm.BitString{Bytes: []byte{0}, BitsUnused: 4}, G: []uint64{1, 2}}, nil, pm.DecodePmLeaf, "PmLeaf")
	pmCheck(t, "PmNull", &pm.PmNull{Z: true}, []byte{0x80}, pm.DecodePmNull, "PmNull")
	pmCheck(t, "PmNull z false", &pm.PmNull{}, []byte{0x00}, pm.DecodePmNull, "PmNull")
	pmCheck(t, "PmNullSet", &pm.PmNullSet{Z: true}, []byte{0x80}, pm.DecodePmNullSet, "PmNullSet")
	pmCheck(t, "PmNullNest", &pm.PmNullNest{A: pm.PmNullNestA{K: true}, Z: true}, []byte{0xc0}, pm.DecodePmNullNest, "PmNullNest")
	balanced(t, "ptrmember")
}

// RepresentAsPointer on the scalar alternatives of a CHOICE: the C union
// member and the Go field are both pointers (rows 221, 222).
func TestPtrScalarAlts(t *testing.T) {
	n5, big, e, f := int64(5), int64(-4999999999), pm.PmScalarAltEY, 1.5
	tr, s, bs := true, "hi", "AB"
	oct, oid := []byte{1, 2, 3}, []uint64{1, 2, 840, 5}
	bits := pm.BitString{Bytes: []byte{0xa0}, BitsUnused: 4}
	pn, pc, po := pm.PmNum(9), pm.PmColGreen, pm.PmOct{9, 8}
	gt := "20260102030405Z"
	ext := int64(7)
	chk := func(name string, v *pm.PmScalarAlt, want []byte) {
		t.Helper()
		pmCheck(t, name, v, want, pm.DecodePmScalarAlt, "PmScalarAlt")
	}
	chk("a", &pm.PmScalarAlt{Present: pm.PmScalarAltPrA, A: &n5}, []byte{0x01, 0x40})
	chk("b", &pm.PmScalarAlt{Present: pm.PmScalarAltPrB, B: &tr}, nil)
	chk("c", &pm.PmScalarAlt{Present: pm.PmScalarAltPrC}, []byte{0x08})
	chk("d", &pm.PmScalarAlt{Present: pm.PmScalarAltPrD, D: &oct}, nil)
	chk("e", &pm.PmScalarAlt{Present: pm.PmScalarAltPrE, E: &e}, nil)
	chk("f", &pm.PmScalarAlt{Present: pm.PmScalarAltPrF, F: &f}, nil)
	chk("g", &pm.PmScalarAlt{Present: pm.PmScalarAltPrG, G: &s}, nil)
	chk("h", &pm.PmScalarAlt{Present: pm.PmScalarAltPrH, H: &oid}, nil)
	chk("i", &pm.PmScalarAlt{Present: pm.PmScalarAltPrI, I: &bits}, nil)
	chk("j", &pm.PmScalarAlt{Present: pm.PmScalarAltPrJ, J: &big}, nil)
	chk("k", &pm.PmScalarAlt{Present: pm.PmScalarAltPrK, K: &bs}, nil)
	chk("l", &pm.PmScalarAlt{Present: pm.PmScalarAltPrL, L: &gt}, nil)
	chk("m", &pm.PmScalarAlt{Present: pm.PmScalarAltPrM, M: &pn}, nil)
	chk("n", &pm.PmScalarAlt{Present: pm.PmScalarAltPrN, N: &pc}, nil)
	chk("o", &pm.PmScalarAlt{Present: pm.PmScalarAltPrO, O: &po}, nil)
	chk("p", &pm.PmScalarAlt{Present: pm.PmScalarAltPrP, P: &[]uint64{3, 4}}, nil)
	chk("q", &pm.PmScalarAlt{Present: pm.PmScalarAltPrQ, Q: &big}, nil)
	chk("r", &pm.PmScalarAlt{Present: pm.PmScalarAltPrR, R: &ext}, nil)
	// a present alternative with a nil pointer is refused, not encoded
	if _, err := (&pm.PmScalarAlt{Present: pm.PmScalarAltPrA}).Encode(); err == nil {
		t.Errorf("PmScalarAlt a with a nil pointer encoded")
	}
	seq := func(name string, v *pm.PmScalarSeq) {
		t.Helper()
		pmCheck(t, name, v, nil, pm.DecodePmScalarSeq, "PmScalarSeq")
	}
	seq("seq a", &pm.PmScalarSeq{C: pm.PmScalarSeqC{Present: pm.PmScalarSeqCPrA, A: &n5}, Z: true})
	seq("seq b", &pm.PmScalarSeq{C: pm.PmScalarSeqC{Present: pm.PmScalarSeqCPrB}, Z: true})
	seq("seq s", &pm.PmScalarSeq{C: pm.PmScalarSeqC{Present: pm.PmScalarSeqCPrS, S: &pm.PmScalarSeqCS{K: true}}})
	pmCheck(t, "PmNullRef", &pm.PmNullRef{Z: true}, []byte{0x40}, pm.DecodePmNullRef, "PmNullRef")
	kw := func(name string, v *pm.PmKwAlt) {
		t.Helper()
		pmCheck(t, name, v, nil, pm.DecodePmKwAlt, "PmKwAlt")
	}
	kw("kw default", &pm.PmKwAlt{Present: pm.PmKwAltPrDefault})
	kw("kw int", &pm.PmKwAlt{Present: pm.PmKwAltPrInt, Int: &n5})
	kw("kw present", &pm.PmKwAlt{Present: pm.PmKwAltPrPresent, PresentAlt: &tr})
	kw("kw ref", &pm.PmKwAlt{Present: pm.PmKwAltPrRef})
	balanced(t, "ptrmember-alts")
}

// The ASN.1 defaults of members below a pointer member are the ones the
// decoder uses: absent from the wire, they decode to the Default values.
func TestPtrMembersDefaults(t *testing.T) {
	if pm.PmSeqADDefault != 3 || pm.PmSetADDefault != 3 || pm.PmNestABDDefault != 4 ||
		pm.PmDefADDefault != 3 || pm.PmLstMemberADDefault != 3 || pm.PmAltXADDefault != 3 {
		t.Errorf("default constants differ")
	}
	if got, want := pm.PmDefADefault(), (pm.PmDefA{K: true, D: 3}); got != want {
		t.Errorf("PmDefADefault = %+v, want %+v", got, want)
	}
	if got, want := pm.PmOwnAPDefault(), (pm.PmPt{X: 1, Y: 7}); got != want {
		t.Errorf("PmOwnAPDefault = %+v, want %+v", got, want)
	}
	// APER 60 is a = {k true, d absent}, z true
	v, err := pm.DecodePmSeq([]byte{0x60})
	if err != nil || v.A.D != pm.PmSeqADDefault || !v.A.K || !v.Z {
		t.Errorf("DecodePmSeq(60) = %+v, %v", v, err)
	}
	n, err := pm.DecodePmNest([]byte{0x50})
	if err != nil || n.A.B.D != pm.PmNestABDDefault || !n.A.B.K || n.A.C || !n.Z {
		t.Errorf("DecodePmNest(50) = %+v, %v", n, err)
	}
	balanced(t, "ptrmember-defaults")
}

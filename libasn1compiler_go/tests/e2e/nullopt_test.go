package e2e

import (
	"testing"

	no "asn1cgo.test/go/nullopt"
)

// An OPTIONAL NULL member (tests/e2e/nullopt.asn, KNOWN-ISSUES row 238):
// present it is a non-nil *struct{}, absent nil, in every codec. The APER
// bytes are hand-computed (the preamble bit is 1 when the NULL is present and
// a NULL has no further bits); the C converter re-encodes every vector
// bit-exact.
//
//	NoSeq b present, z    -> c0     NoSeq b absent, z -> 40
//	NoTwo a, b, z         -> d0 (preamble 1 1 0, then z 1)
func TestNullOptional(t *testing.T) {
	p := &struct{}{}
	pmCheck(t, "NoSeq present", &no.NoSeq{B: p, Z: true}, []byte{0xc0}, no.DecodeNoSeq, "NoSeq")
	pmCheck(t, "NoSeq absent", &no.NoSeq{Z: true}, []byte{0x40}, no.DecodeNoSeq, "NoSeq")
	pmCheck(t, "NoSeq present z false", &no.NoSeq{B: p}, []byte{0x80}, no.DecodeNoSeq, "NoSeq")
	// preamble a b c, then z: 1 1 0 1 -> d0
	pmCheck(t, "NoTwo a b", &no.NoTwo{A: p, B: p, Z: true}, []byte{0xd0}, no.DecodeNoTwo, "NoTwo")
	pmCheck(t, "NoTwo b", &no.NoTwo{B: p, Z: true}, []byte{0x50}, no.DecodeNoTwo, "NoTwo")
	pmCheck(t, "NoTwo a", &no.NoTwo{A: p, Z: true}, []byte{0x90}, no.DecodeNoTwo, "NoTwo")
	pmCheck(t, "NoTwo none", &no.NoTwo{Z: true}, []byte{0x10}, no.DecodeNoTwo, "NoTwo")
	c := int64(5)
	pmCheck(t, "NoTwo all", &no.NoTwo{A: p, B: p, C: &c, Z: true}, nil, no.DecodeNoTwo, "NoTwo")
	pmCheck(t, "NoPtr present", &no.NoPtr{B: p, Z: true}, []byte{0xc0}, no.DecodeNoPtr, "NoPtr")
	pmCheck(t, "NoPtr absent", &no.NoPtr{Z: true}, []byte{0x40}, no.DecodeNoPtr, "NoPtr")
	pmCheck(t, "NoSet present", &no.NoSet{B: p, Z: true}, []byte{0xc0}, no.DecodeNoSet, "NoSet")
	pmCheck(t, "NoSet absent", &no.NoSet{Z: true}, []byte{0x40}, no.DecodeNoSet, "NoSet")
	pmCheck(t, "NoNest present", &no.NoNest{D: &no.NoNestD{E: p}, Z: true}, nil, no.DecodeNoNest, "NoNest")
	pmCheck(t, "NoNest inner absent", &no.NoNest{D: &no.NoNestD{}, Z: true}, nil, no.DecodeNoNest, "NoNest")
	pmCheck(t, "NoNest absent", &no.NoNest{Z: true}, nil, no.DecodeNoNest, "NoNest")
	pmCheck(t, "NoExt present", &no.NoExt{Z: true, E: p}, nil, no.DecodeNoExt, "NoExt")
	pmCheck(t, "NoExt absent", &no.NoExt{Z: true}, nil, no.DecodeNoExt, "NoExt")
	pmCheck(t, "NoGrp present", &no.NoGrp{Z: true, Ext1: &no.NoGrpExt1{G: p, H: true}}, nil, no.DecodeNoGrp, "NoGrp")
	pmCheck(t, "NoGrp g absent", &no.NoGrp{Z: true, Ext1: &no.NoGrpExt1{H: true}}, nil, no.DecodeNoGrp, "NoGrp")
	pmCheck(t, "NoRef present", &no.NoRef{B: &no.NullT{}, Z: true}, []byte{0xc0}, no.DecodeNoRef, "NoRef")
	pmCheck(t, "NoRef absent", &no.NoRef{Z: true}, []byte{0x40}, no.DecodeNoRef, "NoRef")
	pmCheck(t, "NoList", &no.NoList{{B: p, Z: true}, {Z: true}, {B: p}}, nil, no.DecodeNoList, "NoList")
	pmCheck(t, "NoCh s", &no.NoCh{Present: no.NoChPrS, S: &no.NoInner{B: p, Z: true}}, nil, no.DecodeNoCh, "NoCh")
	// UPER: the same bits
	for _, v := range []*no.NoSeq{{B: p, Z: true}, {Z: true}} {
		b, err := v.EncodeUPER()
		if err != nil {
			t.Fatal(err)
		}
		back, err := no.DecodeUPERNoSeq(b)
		if err != nil || (back.B != nil) != (v.B != nil) || back.Z != v.Z {
			t.Errorf("NoSeq UPER % x: %+v, %v", b, back, err)
		}
	}
	balanced(t, "nullopt")
}

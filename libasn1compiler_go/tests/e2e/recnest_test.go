package e2e

import (
	"testing"

	rn "asn1cgo.test/go/recnest"
)

// Types recursive through an inline CHOICE inside an inline SEQUENCE or SET
// (tests/e2e/recnest.asn, test 311). The generated flat header has to compile
// (the type is named in its own nested structs) and values nested a few
// levels deep round-trip. The expected APER bytes are hand-computed; the C
// converter re-encodes every vector bit-exact.
//
//	RnA a.c n false, k 1              -> a0   (choice index 1, n 0, k 1)
//	RnA a.c t {a.c n false, k 0}, k 1 -> 48   (index 0, inner index 1, n 0, k 0, k 1)
//	RnD a.b.c n false, j 0, k 1       -> 90   (index 1, n 0, j 0, k 1)
func TestRecNest(t *testing.T) {
	fl := false
	inner := func(k bool) rn.RnA {
		return rn.RnA{A: rn.RnAA{C: rn.RnAAC{Present: rn.RnAACPrN, N: &fl}}, K: k}
	}
	in := inner(false)
	pmCheck(t, "RnA n", &rn.RnPA{V: rn.RnA{A: rn.RnAA{C: rn.RnAAC{Present: rn.RnAACPrN, N: &fl}}, K: true}}, []byte{0xa0}, rn.DecodeRnPA, "RnPA")
	pmCheck(t, "RnA t", &rn.RnPA{V: rn.RnA{A: rn.RnAA{C: rn.RnAAC{Present: rn.RnAACPrT, T: &in}}, K: true}}, []byte{0x48}, rn.DecodeRnPA, "RnPA")
	deep := rn.RnA{A: rn.RnAA{C: rn.RnAAC{Present: rn.RnAACPrT, T: &rn.RnA{A: rn.RnAA{C: rn.RnAAC{Present: rn.RnAACPrT, T: &in}}, K: true}}}}
	pmCheck(t, "RnA deep", &rn.RnPA{V: deep}, nil, rn.DecodeRnPA, "RnPA")

	sIn := rn.RnS{A: rn.RnSA{C: rn.RnSAC{Present: rn.RnSACPrN, N: &fl}}, K: true}
	pmCheck(t, "RnS", &rn.RnPS{V: rn.RnS{A: rn.RnSA{C: rn.RnSAC{Present: rn.RnSACPrT, T: &sIn}}}}, nil, rn.DecodeRnPS, "RnPS")

	dIn := rn.RnD{A: rn.RnDA{B: rn.RnDAB{C: rn.RnDABC{Present: rn.RnDABCPrN, N: &fl}}}, K: true}
	pmCheck(t, "RnD n", &rn.RnPD{V: dIn}, []byte{0x90}, rn.DecodeRnPD, "RnPD")
	pmCheck(t, "RnD t", &rn.RnPD{V: rn.RnD{A: rn.RnDA{B: rn.RnDAB{C: rn.RnDABC{Present: rn.RnDABCPrT, T: &dIn}}, J: true}, K: true}}, nil, rn.DecodeRnPD, "RnPD")

	lIn := rn.RnL{A: rn.RnLA{C: rn.RnLAC{Present: rn.RnLACPrN, N: &fl}}, K: true}
	lt := rn.RnLACT{lIn, lIn}
	pmCheck(t, "RnL", &rn.RnPL{V: rn.RnL{A: rn.RnLA{C: rn.RnLAC{Present: rn.RnLACPrT, T: &lt}}}}, nil, rn.DecodeRnPL, "RnPL")

	oIn := rn.RnO{A: rn.RnOA{S: rn.RnOAS{{Present: rn.RnOASMemberPrN, N: &fl}}}, K: true}
	pmCheck(t, "RnO", &rn.RnPO{V: rn.RnO{A: rn.RnOA{S: rn.RnOAS{{Present: rn.RnOASMemberPrT, T: &oIn}, {Present: rn.RnOASMemberPrN, N: &fl}}}}}, nil, rn.DecodeRnPO, "RnPO")

	m2 := rn.RnM2{B: rn.RnM2B{C: rn.RnM2BC{Present: rn.RnM2BCPrN, N: &fl}}, K: true}
	pmCheck(t, "RnM1", &rn.RnPM1{V: rn.RnM1{A: rn.RnM1A{C: rn.RnM1AC{Present: rn.RnM1ACPrT, T: &m2}}}}, nil, rn.DecodeRnPM1, "RnPM1")
	m1 := rn.RnM1{A: rn.RnM1A{C: rn.RnM1AC{Present: rn.RnM1ACPrN, N: &fl}}, K: true}
	pmCheck(t, "RnM2", &rn.RnPM2{V: rn.RnM2{B: rn.RnM2B{C: rn.RnM2BC{Present: rn.RnM2BCPrT, T: &m1}}}}, nil, rn.DecodeRnPM2, "RnPM2")

	x := rn.RnX{{C: rn.RnXMemberC{Present: rn.RnXMemberCPrN, N: &fl}}}
	pmCheck(t, "RnX", &rn.RnPX{V: rn.RnX{{C: rn.RnXMemberC{Present: rn.RnXMemberCPrT, T: &x}}}}, nil, rn.DecodeRnPX, "RnPX")

	cIn := rn.RnC{Present: rn.RnCPrK, K: new(bool)}
	pmCheck(t, "RnC", &rn.RnPC{V: rn.RnC{Present: rn.RnCPrA, A: &rn.RnCA{C: rn.RnCAC{Present: rn.RnCACPrT, T: &cIn}}}}, nil, rn.DecodeRnPC, "RnPC")

	// two lists that contain each other
	pmCheck(t, "RnP", &rn.RnPP{V: rn.RnP{rn.RnQ{nil, rn.RnP{nil}}, nil}}, nil, rn.DecodeRnPP, "RnPP")
	balanced(t, "recnest")
}

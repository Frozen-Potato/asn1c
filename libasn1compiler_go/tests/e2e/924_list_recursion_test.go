package e2e

import (
	"testing"

	r924 "asn1cgo.test/go/g924rec"
)

// Row 465 (924-list-recursion.asn): a type that refers to itself through a list
// inside instances of parameterized types (SEQUENCE OF, SET OF, the list
// template in another module) and through lists of other types. Each value
// round-trips in Go (APER, UPER) and the C converter re-encodes the Go bytes to
// the same bytes.
func TestListRecursion(t *testing.T) {
	leafR := r924.G924R{I: 3}
	r := r924.G924R{I: 1, R: r924.G924PairP0{P: r924.G924PairP0P{
		{W: r924.G924PairP1{P: r924.G924PairP1P{leafR, {I: 4}}}},
		{W: r924.G924PairP1{}},
	}}}
	s := r924.G924S{I: 2, R: r924.G924SPairP0{P: r924.G924SPairP0P{
		{W: r924.G924SPairP1{P: r924.G924SPairP1P{{I: 5}}}},
	}}}
	x := r924.G924X{I: 6, R: r924.G924TPairP0{P: r924.G924TPairP0P{
		{W: r924.G924TPairP1{P: r924.G924TPairP1P{{I: 7, R: r924.G924TPairP0{P: r924.G924TPairP0P{{}}}}}}},
	}}}
	d := r924.G924D{I: 8, R: r924.G924DPair{P: r924.G924DPairP{
		{W: r924.G924DPair2{P: r924.G924DPair2P{{I: 9}}}},
	}}}
	full := r924.G924Top{R: r, S: s, X: x, D: d}
	empty := r924.G924Top{R: r924.G924R{I: 255}}
	crossRun(t, []homeCase{
		homeMk("924/full", "G924Top", &full, r924.DecodeG924Top, r924.DecodeUPERG924Top),
		homeMk("924/empty", "G924Top", &empty, r924.DecodeG924Top, r924.DecodeUPERG924Top),
	})
}

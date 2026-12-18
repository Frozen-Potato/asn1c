package e2e

import (
	"testing"

	r922 "asn1cgo.test/go/g922rows"
)

// Row 461 audit (922-ioc-rows.asn): a table of 300 objects. The converters
// kept the first 256 rows only: an id above 256 was an unknown id to them.
// Each case round-trips in Go (APER, UPER) and the C converter re-encodes the
// Go bytes to the same bytes.
func TestIocRows300(t *testing.T) {
	var cs []homeCase
	add := func(name string, v r922.G922M) {
		cs = append(cs, homeMk("922/"+name, "G922M", &v, r922.DecodeG922M, r922.DecodeUPERG922M))
	}
	add("1", r922.NewG922MId1(7))
	add("255", r922.NewG922MId255(r922.G922A{A: 255}))
	add("256", r922.NewG922MId256(256))
	add("257", r922.NewG922MId257(1000))
	add("290", r922.NewG922MId290(0))
	add("291", r922.NewG922MId291(r922.G922A{A: 9}))
	add("300", r922.NewG922MId300(r922.G922A{A: 1}))
	crossRun(t, cs)
}

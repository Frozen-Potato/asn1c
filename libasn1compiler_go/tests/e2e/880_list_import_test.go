package e2e

import (
	"bytes"
	"testing"

	a880 "asn1cgo.test/go/g880al"
	f880 "asn1cgo.test/go/g880four"
	i880 "asn1cgo.test/go/g880inst"
	l880 "asn1cgo.test/go/g880lib"
	o880 "asn1cgo.test/go/g880one"
	h880 "asn1cgo.test/go/g880three"
	m880 "asn1cgo.test/go/g880tmpl"
	w880 "asn1cgo.test/go/g880two"
)

// crossRun: each value is encoded in APER and UPER in Go, decoded back in Go,
// and re-encoded by the C converter (which must give the same bytes).
func crossRun(t *testing.T, cases []homeCase) {
	t.Helper()
	bin := converter(t)
	for _, c := range cases {
		a, err := c.enc()
		if err != nil {
			t.Errorf("%s: APER encode: %v", c.name, err)
			continue
		}
		if err := c.dec(a); err != nil {
			t.Errorf("%s: APER decode % x: %v", c.name, a, err)
		}
		u, err := c.encU()
		if err != nil {
			t.Errorf("%s: UPER encode: %v", c.name, err)
			continue
		}
		if err := c.decU(u); err != nil {
			t.Errorf("%s: UPER decode % x: %v", c.name, u, err)
		}
		si := siCase{name: c.name, pdu: c.pdu}
		if re, ok := siConv(t, bin, si, a, "-iaper", "-oaper"); ok && !bytes.Equal(re, a) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, a)
		}
		if re, ok := siConv(t, bin, si, u, "-iper", "-oper"); ok && !bytes.Equal(re, u) {
			t.Errorf("%s: C UPER re-encode % x != Go % x", c.name, re, u)
		}
	}
}

func list880B(ns ...int64) []l880.G880B {
	var r []l880.G880B
	for _, n := range ns {
		r = append(r, l880.G880B{N: n})
	}
	return r
}

func val880M3() *h880.G880M3 {
	yes, five := true, int64(5)
	return &h880.G880M3{
		C: &h880.G880M3C{{Present: l880.G880CPrA, A: &five}, {Present: l880.G880CPrB, B: &yes}},
		S: h880.G880M3S{L: h880.G880M3SL{{N: 1}, {N: 2, M: &yes}}},
		I: h880.G880M3I{1, 5}, Z: true}
}

func val880M6() *i880.G880M6 {
	five := int64(5)
	return &i880.G880M6{A: list880B(3, 4), B: &m880.G880LstP1{{Present: l880.G880CPrA, A: &five}}}
}

// Row 451 (880-list-import.asn): the element of a list, the target of an alias
// and the actual parameter of an instance are types of another package.
func TestImportElem(t *testing.T) {
	l1, l4 := o880.G880L1(list880B(0, 255)), f880.G880L4{list880B(1), list880B(2, 3)}
	l2 := w880.G880L2{{l880.G880EGreen}, {l880.G880ERed, l880.G880EGreen}}
	l6 := i880.G880L6{list880B(7), list880B(8, 9)}
	ae, ai := a880.G880AEGreen, a880.G880AI(5)
	ab := a880.G880AB{Bytes: []byte{0x40}, BitsUnused: 4}
	ao, al := a880.G880AO{1, 2, 3}, a880.G880AL(list880B(6, 7))
	crossRun(t, []homeCase{
		homeMk("880/L1", "G880L1", &l1, o880.DecodeG880L1, o880.DecodeUPERG880L1),
		homeMk("880/L2", "G880L2", &l2, w880.DecodeG880L2, w880.DecodeUPERG880L2),
		homeMk("880/M3", "G880M3", val880M3(), h880.DecodeG880M3, h880.DecodeUPERG880M3),
		homeMk("880/M3/absent", "G880M3", &h880.G880M3{S: h880.G880M3S{L: h880.G880M3SL{{N: 7}}}, I: h880.G880M3I{0}}, h880.DecodeG880M3, h880.DecodeUPERG880M3),
		homeMk("880/L4", "G880L4", &l4, f880.DecodeG880L4, f880.DecodeUPERG880L4),
		homeMk("880/AE", "G880AE", &ae, a880.DecodeG880AE, a880.DecodeUPERG880AE),
		homeMk("880/AI", "G880AI", &ai, a880.DecodeG880AI, a880.DecodeUPERG880AI),
		homeMk("880/AB", "G880AB", &ab, a880.DecodeG880AB, a880.DecodeUPERG880AB),
		homeMk("880/AO", "G880AO", &ao, a880.DecodeG880AO, a880.DecodeUPERG880AO),
		homeMk("880/AL", "G880AL", &al, a880.DecodeG880AL, a880.DecodeUPERG880AL),
		homeMk("880/M6", "G880M6", val880M6(), i880.DecodeG880M6, i880.DecodeUPERG880M6),
		homeMk("880/L6", "G880L6", &l6, i880.DecodeG880L6, i880.DecodeUPERG880L6),
	})
}

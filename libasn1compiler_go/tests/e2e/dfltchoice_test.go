package e2e

import (
	"reflect"
	"testing"

	dc "asn1cgo.test/go/defaultchoice"
)

// A CHOICE value as a DEFAULT (tests/e2e/dfltchoice.asn, test 330, the Go half
// of check-320). The APER bytes are hand-computed; pmCheck decodes them in
// Go and has the C converter re-encode them bit-exact.
//
//	DcU all defaults, z   -> 10     (preamble 000, z)
//	DcU c n:2, z          -> 85     (preamble 100, index 00, n 10, z)
//	DcT a default, b      -> 40     DcT a {c n:1}, b -> 8c
func TestDefaultChoice(t *testing.T) {
	n3, n1, n2, n4 := int64(3), int64(1), int64(2), int64(4)
	tr, fa := true, false
	hi := "hi"
	chN := func(v *int64) dc.DcCh { return dc.DcCh{Present: dc.DcChPrN, N: v} }

	// the Default funcs
	if got, want := dc.DcTADefault(), (dc.DcS{C: chN(&n3)}); !reflect.DeepEqual(got, want) {
		t.Errorf("DcTADefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcUCDefault(), chN(&n3); !reflect.DeepEqual(got, want) {
		t.Errorf("DcUCDefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcUDDefault(), (dc.DcCh{Present: dc.DcChPrS, S: &hi}); !reflect.DeepEqual(got, want) {
		t.Errorf("DcUDDefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcUIDefault(), (dc.DcUI{Present: dc.DcUIPrX, X: &n4}); !reflect.DeepEqual(got, want) {
		t.Errorf("DcUIDefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcVCDefault(), (dc.DcCh{Present: dc.DcChPrB, B: &tr}); !reflect.DeepEqual(got, want) {
		t.Errorf("DcVCDefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcVWEDefault(), chN(&n1); !reflect.DeepEqual(got, want) {
		t.Errorf("DcVWEDefault = %+v, want %+v", got, want)
	}
	if got, want := dc.DcYRefDefault(), (dc.DcS{C: dc.DcCh{Present: dc.DcChPrB, B: &fa}}); !reflect.DeepEqual(got, want) {
		t.Errorf("DcYRefDefault = %+v, want %+v", got, want)
	}

	u := func(c, d dc.DcCh, i dc.DcUI) *dc.DcU { return &dc.DcU{C: c, D: d, I: i, Z: true} }
	ux := dc.DcUI{Present: dc.DcUIPrX, X: &n4}
	pmCheck(t, "U defaults", u(dc.DcUCDefault(), dc.DcUDDefault(), dc.DcUIDefault()), []byte{0x10}, dc.DecodeDcU, "DcU")
	pmCheck(t, "U c n:2", u(chN(&n2), dc.DcUDDefault(), ux), []byte{0x85}, dc.DecodeDcU, "DcU")
	pmCheck(t, "U d b", u(dc.DcUCDefault(), dc.DcCh{Present: dc.DcChPrB, B: &tr}, ux), nil, dc.DecodeDcU, "DcU")
	pmCheck(t, "U i y", u(dc.DcUCDefault(), dc.DcUDDefault(), dc.DcUI{Present: dc.DcUIPrY}), nil, dc.DecodeDcU, "DcU")
	// a wire without the members: the decoder applies the DEFAULTs
	d, err := dc.DecodeDcU([]byte{0x10})
	if err != nil || !reflect.DeepEqual(d, u(dc.DcUCDefault(), dc.DcUDDefault(), dc.DcUIDefault())) {
		t.Errorf("DecodeDcU(10) = %+v, %v", d, err)
	}

	pmCheck(t, "T default", &dc.DcT{A: dc.DcTADefault(), B: true}, []byte{0x40}, dc.DecodeDcT, "DcT")
	pmCheck(t, "T n:1", &dc.DcT{A: dc.DcS{C: chN(&n1)}, B: true}, []byte{0x8c}, dc.DecodeDcT, "DcT")
	pmCheck(t, "V defaults", &dc.DcV{C: dc.DcVCDefault(), W: dc.DcVW{E: dc.DcVWEDefault(), F: true}}, nil, dc.DecodeDcV, "DcV")
	pmCheck(t, "V other", &dc.DcV{C: chN(&n2), W: dc.DcVW{E: chN(&n3)}}, nil, dc.DecodeDcV, "DcV")
	pmCheck(t, "W a", &dc.DcW{Present: dc.DcWPrA, A: &dc.DcWA{C: chN(&n2), K: true}}, nil, dc.DecodeDcW, "DcW")
	pmCheck(t, "W a other", &dc.DcW{Present: dc.DcWPrA, A: &dc.DcWA{C: chN(&n3)}}, nil, dc.DecodeDcW, "DcW")
	pmCheck(t, "W b", &dc.DcW{Present: dc.DcWPrB}, nil, dc.DecodeDcW, "DcW")
	pmCheck(t, "X", &dc.DcX{{C: chN(&n1), K: true}, {C: chN(&n3)}}, nil, dc.DecodeDcX, "DcX")
	pmCheck(t, "Y defaults", &dc.DcY{Ref: dc.DcYRefDefault(), P: chN(&n2), Z: true}, nil, dc.DecodeDcY, "DcY")
	pmCheck(t, "Y other", &dc.DcY{Ref: dc.DcS{C: chN(&n1)}, P: dc.DcCh{Present: dc.DcChPrB, B: &tr}}, nil, dc.DecodeDcY, "DcY")
	pmCheck(t, "Ext", &dc.DcExt{Z: true, C: chN(&n3)}, nil, dc.DecodeDcExt, "DcExt")
	pmCheck(t, "Ext other", &dc.DcExt{C: chN(&n1)}, nil, dc.DecodeDcExt, "DcExt")
	balanced(t, "dfltchoice")
}

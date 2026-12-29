package e2e

import (
	"bytes"
	"testing"

	vs "asn1cgo.test/go/modulevaluesettypeconstraint"
)

// X.680 16.8: the constraint of the type of a value set holds also where only
// constraints name the set: Ax is encoded as Hx.
func TestValueSetTypeConstraint(t *testing.T) {
	same := func(name string, a, h []byte, ae, he error) {
		t.Helper()
		if ae != nil || he != nil || !bytes.Equal(a, h) {
			t.Errorf("%s: %x (%v), by hand %x (%v)", name, a, ae, h, he)
		}
	}
	for _, v := range []int64{0, 4, 6, 10} {
		a, h := vs.Aa(v), vs.Ha(v)
		x, xe := a.EncodeUPER()
		y, ye := h.EncodeUPER()
		same("Aa", x, y, xe, ye)
		if len(x) != 1 {
			t.Errorf("Aa %d: %x, want 4 bits", v, x)
		}
		back, err := vs.DecodeUPERAa(x)
		if err != nil || *back != a {
			t.Errorf("Aa %d: decoded %v (%v)", v, back, err)
		}
	}
	for _, v := range []int64{2, 4, 8} {
		a, h := vs.Ab(v), vs.Hb(v)
		x, xe := a.EncodeUPER()
		y, ye := h.EncodeUPER()
		same("Ab", x, y, xe, ye)
	}
	for _, v := range []string{"ab", "ff"} {
		a, h := vs.Ad(v), vs.Hd(v)
		x, xe := a.EncodeUPER()
		y, ye := h.EncodeUPER()
		same("Ad", x, y, xe, ye)
	}
}

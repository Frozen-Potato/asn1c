package modulesetofdefaultforms

// The DEFAULT of a SET OF does not depend on the form of its elements: a
// [[ ]] group which is absent or written with the DEFAULT values (X.680
// 25.13). Minus zero is not the DEFAULT 0 (X.680 21.3 NOTE).

import (
	"bytes"
	"math"
	"testing"
)

// check compares APER and UPER with the expected octets
func check(t *testing.T, what string, a interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}, aper, uper []byte) {
	t.Helper()
	got, err := a.Encode()
	if err != nil || !bytes.Equal(got, aper) {
		t.Errorf("%s: APER % x, %v", what, got, err)
	}
	got, err = a.EncodeUPER()
	if err != nil || !bytes.Equal(got, uper) {
		t.Errorf("%s: UPER % x, %v", what, got, err)
	}
}

func TestSetOfDefaultForms(t *testing.T) {
	a := NewA()
	a.G = AG{{A: 1}, {A: 1, Ext1: &GrpExt1{G: 3}}}
	check(t, "group absent", a, []byte{0}, []byte{0})
}

func TestSetOfDefaultMinusZero(t *testing.T) {
	z := NewZero()
	check(t, "zero", z, []byte{0}, []byte{0})
	minus := math.Copysign(0, -1)
	z.S = ZeroS{minus}
	z.Q.R = minus
	check(t, "minus zero", z,
		[]byte{0xc0, 0x01, 0x01, 0x43, 0x80, 0x01, 0x43},
		[]byte{0xc0, 0x40, 0x50, 0xe0, 0x28, 0x60})
}

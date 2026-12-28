package modulevalues

import (
	"bytes"
	"errors"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// A member "CL.&val ({S}{@id})" is an open type by the type field (X.681
// 14.4): the octets are those of the twin written with "CL.&T". The value is
// that of the selected object (X.682 10.6 b, 10.20).

func TestValues(t *testing.T) {
	five, six := int64(5), int64(6)

	for _, f := range []func() (a, ta []byte, ae, te error){
		func() (a, ta []byte, ae, te error) {
			v := &A{1, AValue{Present: AValuePrINTEGER, INTEGER: &five}}
			w := &TA{1, TAValue{Present: TAValuePrINTEGER, INTEGER: &five}}
			a, ae = v.EncodeUPER()
			ta, te = w.EncodeUPER()
			return
		},
		func() (a, ta []byte, ae, te error) {
			v := &A{1, AValue{Present: AValuePrINTEGER, INTEGER: &five}}
			w := &TA{1, TAValue{Present: TAValuePrINTEGER, INTEGER: &five}}
			a, ae = v.Encode()
			ta, te = w.Encode()
			return
		},
	} {
		a, ta, ae, te := f()
		if ae != nil || te != nil || !bytes.Equal(a, ta) {
			t.Errorf("A %X, %v; TA %X, %v", a, ae, ta, te)
			continue
		}
	}

	good := &A{1, AValue{Present: AValuePrINTEGER, INTEGER: &five}}
	b, err := good.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	got, err := DecodeUPERA(b)
	if err != nil || got.Value.INTEGER == nil || *got.Value.INTEGER != 5 {
		t.Errorf("decode %X: %+v, %v", b, got, err)
	}

	// not the value of the object: refused both ways
	bad := &A{1, AValue{Present: AValuePrINTEGER, INTEGER: &six}}
	if _, err := bad.EncodeUPER(); !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("encode 6: %v", err)
	}
	twin := &TA{1, TAValue{Present: TAValuePrINTEGER, INTEGER: &six}}
	tb, err := twin.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	if _, err := DecodeUPERA(tb); !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("decode %X: %v", tb, err)
	}

	// the object of id 3 has no value of the field
	none := &A{3, AValue{Present: AValuePrINTEGER, INTEGER: &five}}
	if _, err := none.EncodeUPER(); !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("encode id 3: %v", err)
	}
}

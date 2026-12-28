package moduleseveralat

import (
	"encoding/hex"
	"errors"
	"reflect"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// A component relation with several "@" (X.682 10.7): the row is one which
// has the value of every referenced component (10.19, 10.20). The UPER
// octets are those of the C encoder.

type severalPDU[T any] interface {
	*T
	EncodeUPER() ([]byte, error)
}

func severalGood[T any, P severalPDU[T]](t *testing.T, in P, octets string,
	dec func([]byte) (*T, error)) {
	t.Helper()
	enc, err := in.EncodeUPER()
	if err != nil || hex.EncodeToString(enc) != octets {
		t.Errorf("%+v: encode: %x, %v", *in, enc, err)
		return
	}
	got, err := dec(enc)
	if err != nil || !reflect.DeepEqual(P(got), in) {
		t.Errorf("%+v: decode: %+v, %v", *in, got, err)
	}
}

func severalBad[T any, P severalPDU[T]](t *testing.T, in P) {
	t.Helper()
	if b, err := in.EncodeUPER(); !errors.Is(err, rt.ErrConstraint) &&
		!errors.Is(err, rt.ErrEncode) && !errors.Is(err, rt.ErrIOCUnknown) {
		t.Errorf("%+v: encode: %x, %v", *in, b, err)
	}
}

func TestSeveralAt(t *testing.T) {
	yes, five, ten := true, int64(5), int64(10)
	three := func(a int64, b int32, c byte, n *int64) *Three {
		return &Three{A: a, B: b, C: []byte{c}, N: n}
	}

	v := three(1, 0, 0xaa, &ten)
	v.Value = ThreeValue{Present: ThreeValuePrBOOLEAN, BOOLEAN: &yes}
	severalGood(t, v, "8080806a8042806000", DecodeUPERThree)
	v = three(2, 1, 0xbb, nil)
	v.Value = ThreeValue{Present: ThreeValuePrINTEGER, INTEGER: &five}
	severalGood(t, v, "0081406ec0804140", DecodeUPERThree)

	// the row of these keys has another type, or there is none
	v = three(1, 0, 0xbb, nil)
	v.Value = ThreeValue{Present: ThreeValuePrBOOLEAN, BOOLEAN: &yes}
	severalBad(t, v)
	v = three(2, 1, 0xaa, nil)
	v.Value = ThreeValue{Present: ThreeValuePrINTEGER, INTEGER: &five}
	severalBad(t, v)
	// n is not the value of the row: no field is UNIQUE and the set is
	// extensible, so that is not an error (X.681 12.9, E.2)
	v = three(1, 0, 0xbb, &ten)
	v.Value = ThreeValue{Present: ThreeValuePrINTEGER, INTEGER: &five}
	severalGood(t, v, "8080806ec04280804140", DecodeUPERThree)

	// a referenced component is absent (X.682 10.18)
	o := &Opt{C: []byte{0xaa},
		Value: &OptValue{Present: OptValuePrBOOLEAN, BOOLEAN: &yes}}
	severalBad(t, o)
}

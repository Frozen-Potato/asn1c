package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/module2740"
)

// The values of a REAL held as a float are in the object set tables
// (X.682 10.6 b, 10.19 to 10.21): they select the open type and are checked.
func ftRT[T any](t *testing.T, name string, ok bool, v *T,
	enc func(*T) ([]byte, error), dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := enc(v)
	if ok != (err == nil) {
		t.Errorf("%s %+v: want accepted=%v, encode: %v", name, v, ok, err)
		return
	}
	if !ok {
		return
	}
	back, err := dec(b)
	if err != nil || !reflect.DeepEqual(back, v) {
		t.Errorf("%s: decode: got=%+v err=%v want=%+v", name, back, err, v)
	}
}

func TestFloatTable(t *testing.T) {
	for _, c := range []struct {
		a  int64
		v  m.F
		ok bool
	}{{1, 1, true}, {1, 2, false}, {2, 2, true}} {
		ftRT(t, "First", c.ok, &m.First{A: c.a, V: c.v},
			(*m.First).EncodeUPER, m.DecodeUPERFirst)
	}
	for _, v := range []m.F{1, 2, 3, 4} {
		ftRT(t, "Further", v <= 2, &m.Further{V: v},
			(*m.Further).Encode, m.DecodeFurther)
	}
	ftRT(t, "Other", false, &m.Other{A: 2}, (*m.Other).Encode, m.DecodeOther)

	n, yes := int64(5), true
	k := m.Keyed{R: 1, Value: m.KeyedValue{Present: m.KeyedValuePrINTEGER, INTEGER: &n}}
	ftRT(t, "Keyed", true, &k, (*m.Keyed).EncodeUPER, m.DecodeUPERKeyed)
	k = m.Keyed{R: 1.5, Value: m.KeyedValue{Present: m.KeyedValuePrBOOLEAN, BOOLEAN: &yes}}
	ftRT(t, "Keyed", true, &k, (*m.Keyed).EncodeJER, m.DecodeJERKeyed)
}

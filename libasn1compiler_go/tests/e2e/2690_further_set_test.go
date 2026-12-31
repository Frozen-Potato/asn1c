package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/module2690"
)

// A further object set on a component which "@" names, or on the name of a
// parameterized type (X.682 10.15, X.680 49.1): both sets apply, so id 3,
// which only the first one has, is not encoded.
func fsRT[T any](t *testing.T, name string, ok bool, v *T,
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

func TestFurtherSetOfReference(t *testing.T) {
	p1, p2, p3 := m.NewParamId1(5), m.NewParamId2(true), m.NewParamId3()
	fsRT(t, "Param", true, &p1, (*m.Param).EncodeUPER, m.DecodeUPERParam)
	fsRT(t, "Param", true, &p2, (*m.Param).EncodeUPER, m.DecodeUPERParam)
	fsRT(t, "Param", false, &p3, (*m.Param).EncodeUPER, m.DecodeUPERParam)
	n1, n3 := m.NewNamedId1(5), m.NewNamedId3()
	fsRT(t, "Named", true, &n1, (*m.Named).EncodeUPER, m.DecodeUPERNamed)
	fsRT(t, "Named", false, &n3, (*m.Named).EncodeUPER, m.DecodeUPERNamed)
	c3 := m.NewChainId3()
	fsRT(t, "Chain", false, &c3, (*m.Chain).Encode, m.DecodeChain)
	o3 := m.NewOpenId3()
	fsRT(t, "Open", true, &o3, (*m.Open).Encode, m.DecodeOpen)

	for _, id := range []m.S1{1, 2, 3} {
		a := m.Alone{A: id}
		fsRT(t, "Alone", id < 3, &a, (*m.Alone).Encode, m.DecodeAlone)
		l := m.Listed{A: m.ListedA{id}}
		fsRT(t, "Listed", id < 3, &l, (*m.Listed).EncodeJER, m.DecodeJERListed)
	}
}

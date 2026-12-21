package e2e

import (
	"reflect"
	"testing"

	pcy "asn1cgo.test/go/pcy"
)

// Row 544: instances of parameterized types that use each other around a
// cycle (P1 holds P2, P2 holds P3, P3 refers to P1{INTEGER}) compile; the
// members that close a cycle of the headers are pointers in C, which the
// Go value does not show. A value with the instance P1{INTEGER} inside
// round-trips through APER, UPER and JER.
func TestPcycleRoundTrip(t *testing.T) {
	for _, withB := range []bool{false, true} {
		inner := pcy.P3P1{A: pcy.P3P1A{{1, 2}, {3}}}
		if withB {
			inner.B = &pcy.P1P1{A: pcy.P2P1{A: pcy.P3P1{A: pcy.P3P1A{{7}}}}}
		}
		u := pcy.U3{A: pcy.P2P0{A: pcy.P3P0{
			A: pcy.P3P0A{{true, false}, {true}},
			B: &pcy.P1P1{A: pcy.P2P1{A: inner}},
		}}}
		enc := []func() ([]byte, error){u.Encode, u.EncodeUPER, u.EncodeJER}
		dec := []func([]byte) (*pcy.U3, error){pcy.DecodeU3, pcy.DecodeUPERU3, pcy.DecodeJERU3}
		for i := range enc {
			b, err := enc[i]()
			if err != nil {
				t.Fatalf("encode %d: %v", i, err)
			}
			got, err := dec[i](b)
			if err != nil || !reflect.DeepEqual(*got, u) {
				t.Fatalf("codec %d: got=%+v err=%v want=%+v", i, got, err, u)
			}
		}
	}
}

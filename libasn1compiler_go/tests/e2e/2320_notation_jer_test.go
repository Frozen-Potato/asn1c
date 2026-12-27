// The JER side of 2320_notation_test.go: names and round trip.
package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/mod2320v"
)

func Test2320NotationJER(t *testing.T) {
	p := m.NewPt2320Id2(100)
	out, err := p.EncodeJER()
	if err != nil || string(out) != `{"id":2,"v":100}` {
		t.Fatalf("Pt2320: %s %v", out, err)
	}
	if back, err := m.DecodeJERPt2320(out); err != nil || !reflect.DeepEqual(*back, p) {
		t.Errorf("Pt2320 decode: %+v %v", back, err)
	}
	f := m.From2320{A: 7, B: 3, C: 6}
	out, err = f.EncodeJER()
	if err != nil || string(out) != `{"a":7,"b":3,"c":6}` {
		t.Fatalf("From2320: %s %v", out, err)
	}
	if back, err := m.DecodeJERFrom2320(out); err != nil || *back != f {
		t.Errorf("From2320 decode: %+v %v", back, err)
	}
}

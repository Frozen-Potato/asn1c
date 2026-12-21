package e2e

import (
	"reflect"
	"testing"

	oc "asn1cgo.test/go/opencycle"
)

// KNOWN-ISSUES rows 534, 535, 536 with JER (1385-open-cycle.asn): the nested
// values of 1385_open_cycle_test.go round-trip.
func TestOpenCycleJER(t *testing.T) {
	want := ocTop()
	b, err := want.EncodeJER()
	if err != nil {
		t.Fatalf("encode: %v", err)
	}
	got, err := oc.DecodeJEROcTop(b)
	if err != nil {
		t.Fatalf("decode: %v", err)
	}
	if !reflect.DeepEqual(got, want) {
		t.Fatalf("round trip differs\n got %+v\nwant %+v", got, want)
	}
}

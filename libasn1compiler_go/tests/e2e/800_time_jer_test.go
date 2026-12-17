package e2e

import (
	"reflect"
	"testing"

	tm "asn1cgo.test/go/timewire"
)

func TestUsefulTimeJER(t *testing.T) {
	clock, stamp := tm.ClockFace("15:27:46"), tm.Timestamp("1985-04-12T10:15:30")
	v := tm.Payload{Start: "1985-04-12", Elapsed: "PT72H", Clock: &clock, Stamp: &stamp}
	b, err := v.EncodeJER()
	if err != nil {
		t.Fatal(err)
	}
	got, err := tm.DecodeJERPayload(b)
	if err != nil || !reflect.DeepEqual(got, &v) {
		t.Fatalf("JER round trip: %s => %v (%v)", b, got, err)
	}
	t.Logf("JER %s", b)
}

package e2e

import (
	"testing"

	tm "asn1cgo.test/go/timeparts"
)

func checkParts(t *testing.T, v *tm.Pair, encode func() ([]byte, error), decode func([]byte) (*tm.Pair, error)) {
	t.Helper()
	b, err := encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := decode(b)
	if err != nil || got == nil || *got != *v {
		t.Fatalf("round trip %x got %v (%v)", b, got, err)
	}
}

func TestTimeParts(t *testing.T) {
	v := tm.Pair{Span: "P7D", Repeat: "R15/P1D"}
	checkParts(t, &v, v.Encode, tm.DecodePair)
	checkParts(t, &v, v.EncodeUPER, tm.DecodeUPERPair)
}

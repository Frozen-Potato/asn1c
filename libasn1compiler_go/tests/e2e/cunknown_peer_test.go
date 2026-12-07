package e2e

import (
	"bytes"
	"testing"

	cu "asn1cgo.test/go/cunknown"
)

// The test vectors of cunknown_test.go, encoded by the newer version of the
// module (tests/e2e/cunknown-peer.asn, compiled without
// -fopen-type-unknown): copied into that generated module by
// tests/run-e2e.sh together with cunknown_vectors_test.go.
func TestChoiceUnknownPeerVectors(t *testing.T) {
	d := []byte{1, 2, 3}
	yes := true
	vals := map[string]cu.Msg{
		"c": {Present: cu.MsgPrC, C: &yes},
		"d": {Present: cu.MsgPrD, D: &d},
		"e": {Present: cu.MsgPrE, E: &cu.MsgE{P: 42, Q: "hi"}},
	}
	for name, m := range vals {
		w := &cu.Wrap{X: 5, M: m, Y: true}
		a, err := w.Encode()
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		u, err := w.EncodeUPER()
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		j, err := w.EncodeJER()
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		v := cuVectors[name]
		if !bytes.Equal(a, v.aper) || !bytes.Equal(u, v.uper) || !bytes.Equal(j, v.jer) {
			t.Errorf("%s: encodes as APER %x UPER %x JER %s", name, a, u, j)
		}
	}
	f := &cu.Fixed{Present: cu.FixedPrC, C: &yes}
	j, err := f.EncodeJER()
	if err != nil || !bytes.Equal(j, cuFixedJER) {
		t.Errorf("Fixed: %s (%v)", j, err)
	}
}

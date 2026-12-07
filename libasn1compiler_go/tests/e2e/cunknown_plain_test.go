package e2e

import (
	"testing"

	cu "asn1cgo.test/go/cunknown"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Without -fopen-type-unknown (tests/e2e/cunknown.asn): the decoders skip an
// alternative that a newer version added to an extensible CHOICE and return
// the value without an alternative, which cannot be encoded; a CHOICE with no
// extension marker still refuses it. Copied into the generated module by
// tests/run-e2e.sh (run_choice_unknown).
func TestChoiceUnknownSkipped(t *testing.T) {
	codecs := []struct {
		name string
		vec  func(cuVector) []byte
		dec  func([]byte) (*cu.Wrap, error)
		enc  func(*cu.Wrap) ([]byte, error)
	}{
		{"APER", func(v cuVector) []byte { return v.aper }, cu.DecodeWrap, (*cu.Wrap).Encode},
		{"UPER", func(v cuVector) []byte { return v.uper }, cu.DecodeUPERWrap, (*cu.Wrap).EncodeUPER},
		{"JER", func(v cuVector) []byte { return v.jer }, cu.DecodeJERWrap, (*cu.Wrap).EncodeJER},
	}
	for name, vec := range cuVectors {
		for _, c := range codecs {
			w, err := c.dec(c.vec(vec))
			if err != nil {
				t.Fatalf("%s %s: %v", c.name, name, err)
			}
			if w.X != 5 || !w.Y || w.M.Present != cu.MsgPrNothing ||
				w.M.A != nil || w.M.B != nil {
				t.Fatalf("%s %s: %+v", c.name, name, w)
			}
			if _, err := c.enc(w); err == nil {
				t.Errorf("%s %s: a value with no alternative encoded", c.name, name)
			}
		}
	}
	if f, err := cu.DecodeJERFixed(cuFixedJER); err == nil {
		t.Fatalf("Fixed accepted an unknown alternative: %+v", f)
	}
	if n := rt.ArenaBalance(); n != 0 {
		t.Fatalf("arena balance %d", n)
	}
}

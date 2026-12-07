package e2e

import (
	"bytes"
	"testing"

	cu "asn1cgo.test/go/cunknown"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// asn1c -fopen-type-unknown (tests/e2e/cunknown.asn): an alternative of an
// extensible CHOICE that a newer version of the module added
// (cunknown_vectors_test.go) decodes as the Unknown alternative, keeps the
// octets and the codec it was received with, and encodes again unchanged
// with that codec only. Copied into the generated module by
// tests/run-e2e.sh (run_choice_unknown).

type cuCodec struct {
	name  string
	codec rt.Codec
	vec   func(cuVector) []byte
	dec   func([]byte) (*cu.Wrap, error)
	enc   func(*cu.Wrap) ([]byte, error)
}

func cuCodecs() []cuCodec {
	return []cuCodec{
		{"APER", rt.CodecAPER, func(v cuVector) []byte { return v.aper },
			cu.DecodeWrap, (*cu.Wrap).Encode},
		{"UPER", rt.CodecUPER, func(v cuVector) []byte { return v.uper },
			cu.DecodeUPERWrap, (*cu.Wrap).EncodeUPER},
		{"JER", rt.CodecJER, func(v cuVector) []byte { return v.jer },
			cu.DecodeJERWrap, (*cu.Wrap).EncodeJER},
	}
}

func TestChoiceUnknownKept(t *testing.T) {
	index := map[string]int64{"c": 0, "d": 1, "e": 2}
	for name, vec := range cuVectors {
		for _, c := range cuCodecs() {
			in := c.vec(vec)
			w, err := c.dec(in)
			if err != nil {
				t.Fatalf("%s %s: %v", c.name, name, err)
			}
			// what follows the CHOICE is read
			if w.X != 5 || !w.Y {
				t.Fatalf("%s %s: %+v", c.name, name, w)
			}
			u := w.M.Unknown
			if w.M.Present != cu.MsgPrUnknown || u == nil || u.Codec != c.codec ||
				len(u.Bytes) == 0 {
				t.Fatalf("%s %s: m %+v", c.name, name, w.M)
			}
			want := int64(0)
			if c.codec != rt.CodecJER {
				want = index[name]
			}
			if u.Index != want {
				t.Fatalf("%s %s: index %d, want %d", c.name, name, u.Index, want)
			}
			out, err := c.enc(w)
			if err != nil || !bytes.Equal(out, in) {
				t.Fatalf("%s %s: encoded back as %x (%v), received %x", c.name, name, out, err, in)
			}
			// every other codec refuses it
			for _, o := range cuCodecs() {
				if o.name != c.name {
					if _, err := o.enc(w); err == nil {
						t.Errorf("%s %s: a %s value encoded as %s", c.name, name, c.name, o.name)
					}
				}
			}
			// the same value built by hand from the kept octets
			h := &cu.Wrap{X: 5, Y: true, M: cu.Msg{Present: cu.MsgPrUnknown,
				Unknown: &rt.ChoiceUnknown{Codec: c.codec, Index: u.Index,
					Bytes: append([]byte(nil), u.Bytes...)}}}
			if out, err := c.enc(h); err != nil || !bytes.Equal(out, in) {
				t.Fatalf("%s %s: built by hand: %x (%v)", c.name, name, out, err)
			}
		}
	}
	if n := rt.ArenaBalance(); n != 0 {
		t.Fatalf("arena balance %d", n)
	}
}

func TestChoiceUnknownKnownAlternatives(t *testing.T) {
	a := int64(7)
	s := "abc"
	for _, m := range []cu.Msg{
		{Present: cu.MsgPrA, A: &a},
		{Present: cu.MsgPrB, B: &s},
	} {
		w := &cu.Wrap{X: 3, M: m, Y: false}
		for _, c := range cuCodecs() {
			b, err := c.enc(w)
			if err != nil {
				t.Fatalf("%s: %v", c.name, err)
			}
			d, err := c.dec(b)
			if err != nil || d.M.Present != m.Present || d.M.Unknown != nil {
				t.Fatalf("%s: %+v (%v)", c.name, d, err)
			}
		}
	}
}

func TestChoiceUnknownErrors(t *testing.T) {
	for name, m := range map[string]cu.Msg{
		"nil":       {Present: cu.MsgPrUnknown},
		"no codec":  {Present: cu.MsgPrUnknown, Unknown: &rt.ChoiceUnknown{Bytes: []byte{0x80}}},
		"no octets": {Present: cu.MsgPrUnknown, Unknown: &rt.ChoiceUnknown{Codec: rt.CodecAPER}},
		"nothing":   {Present: cu.MsgPrNothing},
	} {
		w := &cu.Wrap{X: 1, M: m}
		if _, err := w.Encode(); err == nil {
			t.Errorf("%s: encoded", name)
		}
	}
	// a CHOICE with no extension marker still refuses what it does not have
	if f, err := cu.DecodeJERFixed(cuFixedJER); err == nil {
		t.Fatalf("Fixed accepted an unknown alternative: %+v", f)
	}
	if n := rt.ArenaBalance(); n != 0 {
		t.Fatalf("arena balance %d", n)
	}
	if rt.CodecXER.String() != "XER" {
		t.Fatalf("Codec.String")
	}
}

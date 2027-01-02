package e2e

import (
	"bytes"
	"testing"

	ut "asn1cgo.test/go/moduleunlistedtables"
)

// A value which no listed type decodes is the Unknown alternative only where
// every table constraint may permit it (tests/e2e/1074-unlisted-tables.asn).
// Copied into the generated module by tests/run-e2e.sh (run_unlisted_tables).

// v is a SEQUENCE { x INTEGER (5), y INTEGER (6) }, which no set lists
func vectors(id byte) (per, jer []byte) {
	per = []byte{1, id, 4, 1, 5, 1, 6}
	jer = []byte(`{"id":` + string(rune('0'+id)) + `,"v":{"x":5,"y":6}}`)
	return
}

type value interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

// decode gives the value and whether v is Unknown
type decoders struct {
	name                  string
	kept                  map[byte]bool
	aper, uper, jerDecode func([]byte) (value, bool, error)
}

func dec[P value](f func([]byte) (P, error),
	unknown func(P) bool) func([]byte) (value, bool, error) {
	return func(in []byte) (value, bool, error) {
		p, err := f(in)
		if err != nil {
			return nil, false, err
		}
		return p, unknown(p), nil
	}
}

func TestUnlistedTables(t *testing.T) {
	linked := func(p *ut.Linked) bool {
		return p.Value.Present == ut.LinkedValuePrUnknown && p.Value.Unknown != nil
	}
	related := func(p *ut.Related) bool {
		return p.Value.Present == ut.RelatedValuePrUnknown && p.Value.Unknown != nil
	}
	listed := func(p *ut.Listed) bool {
		return p.Value.Present == ut.ListedValuePrUnknown && p.Value.Unknown != nil
	}
	group := func(p *ut.ByGroup) bool {
		return p.Value.Present == ut.ByGroupValuePrUnknown && p.Value.Unknown != nil
	}
	for _, d := range []decoders{
		{"Linked", map[byte]bool{1: true}, dec(ut.DecodeLinked, linked),
			dec(ut.DecodeUPERLinked, linked), dec(ut.DecodeJERLinked, linked)},
		{"Related", map[byte]bool{1: true}, dec(ut.DecodeRelated, related),
			dec(ut.DecodeUPERRelated, related), dec(ut.DecodeJERRelated, related)},
		{"Listed", map[byte]bool{}, dec(ut.DecodeListed, listed),
			dec(ut.DecodeUPERListed, listed), dec(ut.DecodeJERListed, listed)},
		{"ByGroup", map[byte]bool{1: true, 2: true}, dec(ut.DecodeByGroup, group),
			dec(ut.DecodeUPERByGroup, group), dec(ut.DecodeJERByGroup, group)},
	} {
		for _, id := range []byte{1, 2} {
			per, jer := vectors(id)
			for c, f := range []func([]byte) (value, bool, error){
				d.aper, d.uper, d.jerDecode} {
				in := per
				if c == 2 {
					in = jer
				}
				v, unknown, err := f(in)
				if !d.kept[id] {
					if err == nil {
						t.Errorf("%s id %d codec %d: accepted", d.name, id, c)
					}
					continue
				}
				if err != nil || !unknown {
					t.Errorf("%s id %d codec %d: unknown=%v err=%v",
						d.name, id, c, unknown, err)
					continue
				}
				out, err := [](func() ([]byte, error)){
					v.Encode, v.EncodeUPER, v.EncodeJER}[c]()
				if err != nil || !bytes.Equal(in, out) {
					t.Errorf("%s id %d codec %d: %x %v, want %x",
						d.name, id, c, out, err, in)
				}
			}
		}
	}
}

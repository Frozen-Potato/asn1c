package e2e

import (
	"reflect"
	"testing"

	c "asn1cgo.test/go/constraints2570"
	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Single values written in a type's own assignment (X.680 51.2), types named
// like skeleton types, and the type constraint of an open type (X.680 51.6),
// which is not checked for values of PER (X.691 11.2.1).
func TestConstraints2570(t *testing.T) {
	for _, v := range []int64{1, 900} {
		b, err := (&c.Own{A: v}).Encode()
		if err != nil {
			t.Fatalf("Own %d: %v", v, err)
		}
		if back, err := c.DecodeOwn(b); err != nil || back.A != v {
			t.Errorf("Own %d: decode %+v %v", v, back, err)
		}
	}
	if _, err := (&c.Own{A: 2}).Encode(); err == nil {
		t.Error("Own 2: encoded")
	}
	if _, err := c.DecodeJEROwn([]byte(`{"a":2}`)); err == nil {
		t.Error("Own 2: decoded")
	}

	n := &c.Named{Oid: 5, Oid2: []uint64{1, 2, 3},
		Bits: c.Constraints2570BITSTRING{1},
		Bits2: c.BitString{Bytes: []byte{0xa0}, BitsUnused: 5},
		Pdv: c.Constraints2570EMBEDDEDPDV{X: 7}}
	b, err := n.Encode()
	if err != nil {
		t.Fatalf("Named: %v", err)
	}
	if back, err := c.DecodeNamed(b); err != nil || !reflect.DeepEqual(back, n) {
		t.Errorf("Named: decode %+v %v", back, err)
	}

	for _, h := range []struct {
		json  string
		valid bool
	}{{"7", true}, {"true", false}} {
		v := &c.Holder{V: rt.OpenTypeRaw{Codec: rt.CodecJER, Bytes: []byte(h.json)}}
		if _, err := v.EncodeJER(); (err == nil) != h.valid {
			t.Errorf("Holder %s: encode %v", h.json, err)
		}
		_, err := c.DecodeJERHolder([]byte(`{"v":` + h.json + `}`))
		if (err == nil) != h.valid {
			t.Errorf("Holder %s: decode %v", h.json, err)
		}
	}
	// PER octets do not tell their type: not checked
	v := &c.Holder{V: rt.OpenTypeRaw{Codec: rt.CodecAPER, Bytes: []byte{0xff}}}
	b, err = v.Encode()
	if err != nil {
		t.Fatalf("Holder aper: %v", err)
	}
	if _, err := c.DecodeHolder(b); err != nil {
		t.Errorf("Holder aper: decode %v", err)
	}
}

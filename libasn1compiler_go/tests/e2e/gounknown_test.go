package e2e

import (
	"bytes"
	"testing"

	gu "asn1cgo.test/go/gounknown"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// asn1c -fopen-type-unknown with an open type inside an extension addition
// group and inside an inline SEQUENCE (tests/e2e/gounknown.asn): the values of
// an id that a newer version of the module added (gounknown_vectors_test.go)
// decode as the Unknown alternative of their open type, keep the octets and
// the codec they were received with, and encode again unchanged with that
// codec only. Copied into the generated module by tests/run-e2e.sh
// (run_open_type_unknown).

type guCodec struct {
	name  string
	codec rt.Codec
	vec   func(guVector) []byte
	dec   map[string]func([]byte) (any, error)
	enc   func(v any) ([]byte, error)
}

func guCodecs() []guCodec {
	d := func(f1, f2, f3, f4, f5 func([]byte) (any, error)) map[string]func([]byte) (any, error) {
		return map[string]func([]byte) (any, error){"same": f1, "root": f2, "back": f3, "iseq": f4, "dot": f5}
	}
	return []guCodec{
		{"APER", rt.CodecAPER, func(v guVector) []byte { return v.aper },
			d(func(b []byte) (any, error) { return gu.DecodeUGSame(b) },
				func(b []byte) (any, error) { return gu.DecodeUGRoot(b) },
				func(b []byte) (any, error) { return gu.DecodeUGBack(b) },
				func(b []byte) (any, error) { return gu.DecodeUISeq(b) },
				func(b []byte) (any, error) { return gu.DecodeUDot(b) }),
			func(v any) ([]byte, error) { return v.(interface{ Encode() ([]byte, error) }).Encode() }},
		{"UPER", rt.CodecUPER, func(v guVector) []byte { return v.uper },
			d(func(b []byte) (any, error) { return gu.DecodeUPERUGSame(b) },
				func(b []byte) (any, error) { return gu.DecodeUPERUGRoot(b) },
				func(b []byte) (any, error) { return gu.DecodeUPERUGBack(b) },
				func(b []byte) (any, error) { return gu.DecodeUPERUISeq(b) },
				func(b []byte) (any, error) { return gu.DecodeUPERUDot(b) }),
			func(v any) ([]byte, error) { return v.(interface{ EncodeUPER() ([]byte, error) }).EncodeUPER() }},
		{"JER", rt.CodecJER, func(v guVector) []byte { return v.jer },
			d(func(b []byte) (any, error) { return gu.DecodeJERUGSame(b) },
				func(b []byte) (any, error) { return gu.DecodeJERUGRoot(b) },
				func(b []byte) (any, error) { return gu.DecodeJERUGBack(b) },
				func(b []byte) (any, error) { return gu.DecodeJERUISeq(b) },
				func(b []byte) (any, error) { return gu.DecodeJERUDot(b) }),
			func(v any) ([]byte, error) { return v.(interface{ EncodeJER() ([]byte, error) }).EncodeJER() }},
	}
}

func guRaw(t *testing.T, what string, c guCodec, r *rt.OpenTypeRaw) {
	t.Helper()
	if r == nil || r.Codec != c.codec || len(r.Bytes) == 0 {
		t.Fatalf("%s %s: unknown value %+v", c.name, what, r)
	}
}

func TestGroupOpenUnknown(t *testing.T) {
	for _, c := range guCodecs() {
		for _, name := range []string{"same", "root", "back", "iseq", "dot"} {
			in := c.vec(guVectors[name])
			v, err := c.dec[name](in)
			if err != nil {
				t.Fatalf("%s %s: %v", c.name, name, err)
			}
			switch p := v.(type) {
			case *gu.UGSame:
				e := p.Ext1
				if !p.A || e == nil || e.Gid != 4 || e.Gprio != gu.UPrioNotify ||
					e.Value.Present != gu.UGSameExt1ValuePrUnknown {
					t.Fatalf("%s %s: %+v", c.name, name, p)
				}
				guRaw(t, name, c, e.Value.Unknown)
			case *gu.UGRoot:
				if p.Rid != 4 || p.Ext1 == nil || p.Ext1.Value.Present != gu.UGRootExt1ValuePrUnknown {
					t.Fatalf("%s %s: %+v", c.name, name, p)
				}
				guRaw(t, name, c, p.Ext1.Value.Unknown)
			case *gu.UGBack:
				if p.Ext1 == nil || p.Ext1.Bid != 4 || p.Value.Present != gu.UGBackValuePrUnknown {
					t.Fatalf("%s %s: %+v", c.name, name, p)
				}
				guRaw(t, name, c, p.Value.Unknown)
			case *gu.UISeq:
				if !p.A || p.Inner.Iid != 4 || p.Inner.Iprio != gu.UPrioNotify ||
					p.Inner.Value.Present != gu.UISeqInnerValuePrUnknown {
					t.Fatalf("%s %s: %+v", c.name, name, p)
				}
				guRaw(t, name, c, p.Inner.Value.Unknown)
			case *gu.UDot:
				if !p.A || p.N.Did != 4 || p.Value.Present != gu.UDotValuePrUnknown {
					t.Fatalf("%s %s: %+v", c.name, name, p)
				}
				guRaw(t, name, c, p.Value.Unknown)
			default:
				t.Fatalf("%s %s: %T", c.name, name, v)
			}
			out, err := c.enc(v)
			if err != nil || !bytes.Equal(out, in) {
				t.Fatalf("%s %s: encoded back as %x (%v), received %x", c.name, name, out, err, in)
			}
			// the kept octets belong to the codec they came in
			for _, o := range guCodecs() {
				if o.name != c.name {
					if _, err := o.enc(v); err == nil {
						t.Errorf("%s %s: a %s value encoded as %s", c.name, name, c.name, o.name)
					}
				}
			}
		}
	}
	if n := rt.ArenaBalance(); n != 0 {
		t.Fatalf("arena balance %d", n)
	}
}

// A known id still decodes as its alternative.
func TestGroupOpenUnknownKnownIds(t *testing.T) {
	v := &gu.UGSame{A: true, Ext1: &gu.UGSameExt1{Gid: 1, Gprio: gu.UPrioReject}}
	n := int64(5)
	v.Ext1.Value = gu.UGSameExt1Value{Present: gu.UGSameExt1ValuePrINTEGER0255, INTEGER0255: &n}
	b, err := v.Encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := gu.DecodeUGSame(b)
	if err != nil || got.Ext1 == nil || got.Ext1.Value.Present != gu.UGSameExt1ValuePrINTEGER0255 ||
		*got.Ext1.Value.INTEGER0255 != 5 {
		t.Fatalf("decoded %+v (%v)", got, err)
	}
	// an id the set does not have, sent with a known alternative, is refused
	bad := &gu.UGSame{A: true, Ext1: &gu.UGSameExt1{Gid: 7, Gprio: gu.UPrioReject, Value: v.Ext1.Value}}
	if _, err := bad.Encode(); err == nil {
		t.Error("id 7 as INTEGER encoded")
	}
}

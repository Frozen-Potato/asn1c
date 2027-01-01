package e2e

import (
	"bytes"
	"testing"

	lu "asn1cgo.test/go/golinkedunlisted"
)

// A value that no listed type of an extensible linked object set decodes
// (tests/e2e/1055-linked-unlisted.asn) is the Unknown alternative. Copied
// into the generated module by tests/run-e2e.sh (run_linked_unlisted).

// The value is a SEQUENCE { x INTEGER (5), y INTEGER (6) }, which no set
// lists: APER and UPER with the open type length 4, and JER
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

func roundTrip(t *testing.T, name string, in []byte, v value,
	enc func() ([]byte, error)) {
	t.Helper()
	out, err := enc()
	if err != nil || !bytes.Equal(in, out) {
		t.Fatalf("%s: %x %v, want %x", name, out, err, in)
	}
}

func TestUnlisted(t *testing.T) {
	for _, id := range []byte{1, 2} {
		per, jer := vectors(id)
		for _, codec := range []string{"APER", "UPER", "JER"} {
			in := per
			if codec == "JER" {
				in = jer
			}
			var v value
			var err error
			var unknown bool
			switch {
			case id == 1:
				var p *lu.T
				switch codec {
				case "APER":
					p, err = lu.DecodeT(in)
				case "UPER":
					p, err = lu.DecodeUPERT(in)
				default:
					p, err = lu.DecodeJERT(in)
				}
				if err == nil {
					v, unknown = p, p.Value.Present == lu.TValuePrUnknown && p.Value.Unknown != nil
				}
			default:
				var p *lu.U
				switch codec {
				case "APER":
					p, err = lu.DecodeU(in)
				case "UPER":
					p, err = lu.DecodeUPERU(in)
				default:
					p, err = lu.DecodeJERU(in)
				}
				if err == nil {
					v, unknown = p, p.Value.Present == lu.UValuePrUnknown && p.Value.Unknown != nil
				}
			}
			if err != nil || !unknown {
				t.Fatalf("%s id %d: unknown=%v err=%v", codec, id, unknown, err)
			}
			enc := v.EncodeJER
			if codec == "APER" {
				enc = v.Encode
			} else if codec == "UPER" {
				enc = v.EncodeUPER
			}
			roundTrip(t, codec, in, v, enc)
		}
	}
}

// An Unknown value read for id 1 is refused with the ids of a closed linked
// set (3), and of the listed type of another id
func TestUnlistedRefused(t *testing.T) {
	per, _ := vectors(1)
	p, err := lu.DecodeT(per)
	if err != nil {
		t.Fatal(err)
	}
	p.Id = 3
	if b, err := p.Encode(); err == nil {
		t.Fatalf("id 3 encoded: %x", b)
	}
	bad, _ := vectors(3)
	if q, err := lu.DecodeT(bad); err == nil {
		t.Fatalf("id 3 decoded: %+v", q)
	}
}

// Values of the listed types are decoded as those
func TestListed(t *testing.T) {
	n, yes := int64(5), true
	for _, p := range []*lu.T{
		{Id: 1, Value: lu.TValue{Present: lu.TValuePrINTEGER, INTEGER: &n}},
		{Id: 1, Value: lu.TValue{Present: lu.TValuePrBOOLEAN, BOOLEAN: &yes}},
	} {
		b, err := p.EncodeJER()
		if err != nil {
			t.Fatal(err)
		}
		q, err := lu.DecodeJERT(b)
		if err != nil || q.Value.Present != p.Value.Present {
			t.Fatalf("%s: %+v %v", b, q, err)
		}
	}
}

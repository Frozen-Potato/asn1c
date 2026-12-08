package e2e

import (
	"bytes"
	"testing"

	gu "asn1cgo.test/go/gounknown"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// asn1c -fopen-type-unknown with a list of open types (tests/e2e/gounknown.asn,
// UList: lvals SET OF UCLS.&Type({UObjs}{@lid})): the elements of an id that
// a newer version of the module added (gounknown_vectors_test.go, "list")
// decode as the Unknown alternative of each element, keep the octets and the
// codec they were received with, and encode again unchanged with that codec
// only. Copied into the generated module by tests/run-e2e.sh
// (run_open_type_unknown).
func TestListOpenUnknown(t *testing.T) {
	vec := guVectors["list"]
	for _, c := range []struct {
		name  string
		codec rt.Codec
		in    []byte
		dec   func([]byte) (*gu.UList, error)
		enc   func(*gu.UList) ([]byte, error)
	}{
		{"APER", rt.CodecAPER, vec.aper, gu.DecodeUList, (*gu.UList).Encode},
		{"UPER", rt.CodecUPER, vec.uper, gu.DecodeUPERUList, (*gu.UList).EncodeUPER},
		{"JER", rt.CodecJER, vec.jer, gu.DecodeJERUList, (*gu.UList).EncodeJER},
	} {
		v, err := c.dec(c.in)
		if err != nil {
			t.Fatalf("%s: %v", c.name, err)
		}
		if v.Lid != 4 || len(v.Lvals) != 2 {
			t.Fatalf("%s: %+v", c.name, v)
		}
		for i, e := range v.Lvals {
			if e.Present != gu.UListLvalsMemberPrUnknown || e.Unknown == nil ||
				e.Unknown.Codec != c.codec || len(e.Unknown.Bytes) == 0 {
				t.Fatalf("%s element %d: %+v", c.name, i, e)
			}
		}
		out, err := c.enc(v)
		if err != nil || !bytes.Equal(out, c.in) {
			t.Fatalf("%s: encoded back as %x (%v), received %x", c.name, out, err, c.in)
		}
		// the kept octets belong to the codec they came in
		for _, o := range []struct {
			name string
			enc  func(*gu.UList) ([]byte, error)
		}{{"APER", (*gu.UList).Encode}, {"UPER", (*gu.UList).EncodeUPER}, {"JER", (*gu.UList).EncodeJER}} {
			if o.name != c.name {
				if _, err := o.enc(v); err == nil {
					t.Errorf("%s: a %s value encoded as %s", c.name, c.name, o.name)
				}
			}
		}
	}
	if n := rt.ArenaBalance(); n != 0 {
		t.Fatalf("arena balance %d", n)
	}
}

// A known id still decodes as its alternative, for every element; an id that
// the set does not have is refused with an element of a known alternative.
func TestListOpenUnknownKnownIds(t *testing.T) {
	n := int64(5)
	v := &gu.UList{Lid: 1, Lvals: gu.UListLvals{
		{Present: gu.UListLvalsMemberPrINTEGER0255, INTEGER0255: &n},
		{Present: gu.UListLvalsMemberPrINTEGER0255, INTEGER0255: &n}}}
	b, err := v.Encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := gu.DecodeUList(b)
	if err != nil || len(got.Lvals) != 2 || got.Lvals[1].Present != gu.UListLvalsMemberPrINTEGER0255 ||
		*got.Lvals[1].INTEGER0255 != 5 {
		t.Fatalf("decoded %+v (%v)", got, err)
	}
	bad := &gu.UList{Lid: 7, Lvals: v.Lvals}
	if _, err := bad.Encode(); err == nil {
		t.Error("id 7 as INTEGER encoded")
	}
	mixed := &gu.UList{Lid: 1, Lvals: gu.UListLvals{v.Lvals[0], {Present: gu.UListLvalsMemberPrUTF8StringSIZE08}}}
	if _, err := mixed.Encode(); err == nil {
		t.Error("a mixed list encoded")
	}
}

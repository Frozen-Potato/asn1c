package e2e

import (
	"bytes"
	"testing"

	ok "asn1cgo.test/go/outerkeyopen"
)

// An open type whose key stands outside its pair (tests/e2e/792-outer-key-open.asn,
// X.682 10.7, 10.10): a value whose alternative is not the one the row of the
// key has, or whose key is in no row of a closed object set, is refused by the
// APER, UPER and JER encoders, as it is when the key is inside the pair. (The
// module has no extensible object set: an id in no row is legal there, X.681 12.9.)
//
// APER bytes (hand-computed): the UTF8String id is a length octet and the
// characters, then the SET OF count, the key of the pair in the same form, then
// the open type: a length octet and the encoding of the value (INTEGER 0 is
// 01 00; Pl { a 0 } is the absent-b bit, padding, then 01 00; NULL is empty,
// which X.691 11.1.3.1 turns into one octet 00).
//
//	aaa, x: INTEGER 0     -> 03 61 61 61  01  01 78  02 01 00
//	b,   x: Pl { a 0 }    -> 01 62        01  01 78  03 00 01 00
//	z,   x: NULL          -> 01 7a        01  01 78  01 00
func TestOuterKeyOpen(t *testing.T) {
	zero := int64(0)
	val := func(kind string) ok.OkMapAnyMMemberValue {
		switch kind {
		case "INTEGER":
			return ok.OkMapAnyMMemberValue{Present: ok.OkMapAnyMMemberValuePrINTEGER, INTEGER: &zero}
		case "Pl":
			return ok.OkMapAnyMMemberValue{Present: ok.OkMapAnyMMemberValuePrPl, Pl: &ok.Pl{}}
		}
		return ok.OkMapAnyMMemberValue{Present: ok.OkMapAnyMMemberValuePrNULL}
	}
	mk := func(id, kind string) *ok.OkMapAny {
		return &ok.OkMapAny{Id: id, M: ok.OkMapAnyM{{Key: "x", Value: val(kind)}}}
	}
	legal := []struct {
		id, kind string
		want     []byte
	}{
		{"aaa", "INTEGER", []byte{3, 'a', 'a', 'a', 1, 1, 'x', 2, 1, 0}},
		{"b", "Pl", []byte{1, 'b', 1, 1, 'x', 3, 0, 1, 0}},
		{"z", "NULL", []byte{1, 'z', 1, 1, 'x', 1, 0}},
	}
	for _, c := range legal {
		v := mk(c.id, c.kind)
		b, err := v.Encode()
		if err != nil || !bytes.Equal(b, c.want) {
			t.Errorf("%s/%s: APER % x, %v, want % x", c.id, c.kind, b, err, c.want)
		}
		u, err := v.EncodeUPER()
		if err != nil {
			t.Errorf("%s/%s: UPER: %v", c.id, c.kind, err)
		} else if back, err := ok.DecodeUPEROkMapAny(u); err != nil || back.Id != c.id {
			t.Errorf("%s/%s: UPER decode %+v, %v", c.id, c.kind, back, err)
		}
		if _, err := v.EncodeJER(); err != nil {
			t.Errorf("%s/%s: JER: %v", c.id, c.kind, err)
		}
	}
	// the key selects another row, or none
	for _, c := range [][2]string{
		{"aaa", "Pl"}, {"aaa", "NULL"}, {"b", "INTEGER"}, {"b", "NULL"},
		{"z", "INTEGER"}, {"z", "Pl"}, {"q", "INTEGER"}, {"q", "Pl"}, {"q", "NULL"},
	} {
		v := mk(c[0], c[1])
		if b, err := v.Encode(); err == nil {
			t.Errorf("%s/%s: APER wrote % x", c[0], c[1], b)
		}
		if b, err := v.EncodeUPER(); err == nil {
			t.Errorf("%s/%s: UPER wrote % x", c[0], c[1], b)
		}
		if b, err := v.EncodeJER(); err == nil {
			t.Errorf("%s/%s: JER wrote %s", c[0], c[1], b)
		}
	}

	// the same over the elements of a SEQUENCE OF (no OBJECT map), and with the id
	// constrained once more ("aaa") as in the module of test 740
	one := int64(1)
	s := &ok.OkSeq{Id: "b", M: ok.OkSeqM{{Key: "k", Value: ok.OkSeqMMemberValue{Present: ok.OkSeqMMemberValuePrINTEGER, INTEGER: &one}}}}
	if b, err := s.Encode(); err == nil {
		t.Errorf("OkSeq b/INTEGER: APER wrote % x", b)
	}
	m := &ok.OkMap{Id: "aaa", M: ok.OkMapM{{Key: "x", Value: ok.OkMapMMemberValue{Present: ok.OkMapMMemberValuePrINTEGER, INTEGER: &zero}}}}
	b, err := m.Encode()
	if err != nil || !bytes.Equal(b, []byte{3, 'a', 'a', 'a', 1, 1, 'x', 2, 1, 0}) {
		t.Errorf("OkMap: % x, %v", b, err)
	}
	m.Id = "b"
	if b, err := m.Encode(); err == nil {
		t.Errorf("OkMap b: APER wrote % x", b)
	}

	// the key inside the pair, the reference
	in := ok.OkIn{{Key: "aaa", Value: ok.OkInMemberValue{Present: ok.OkInMemberValuePrPl, Pl: &ok.Pl{}}}}
	if b, err := in.Encode(); err == nil {
		t.Errorf("OkIn aaa/Pl: APER wrote % x", b)
	}
	in = ok.OkIn{{Key: "aaa", Value: ok.OkInMemberValue{Present: ok.OkInMemberValuePrINTEGER, INTEGER: &zero}}}
	if _, err := in.Encode(); err != nil {
		t.Errorf("OkIn aaa/INTEGER: %v", err)
	}
}

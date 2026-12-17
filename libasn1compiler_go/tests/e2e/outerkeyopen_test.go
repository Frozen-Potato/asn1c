package e2e

import (
	"bytes"
	"errors"
	"testing"

	ok "asn1cgo.test/go/outerkeyopen"
	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// An open type whose key stands outside its pair (tests/e2e/792-outer-key-open.asn,
// X.682 10.7, 10.10): a value whose alternative is not the one the row of the
// key has, or whose key is in no row of a closed object set, is refused by the
// APER, UPER and JER encoders, as it is when the key is inside the pair. An id in no
// row of an extensible object set is legal there (X.681 12.9), but the decoders
// cannot read it: TestOuterKeyExtensible.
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

// An extensible object set: the Go encoders refuse an id in no row whose open
// type value stands outside the pair, as with the key inside the pair
// (ErrIOCUnknown). A legal value keeps its bytes. X.691 14.2: the id is a
// length octet and the characters, the value an open type (length, octets).
func TestOuterKeyExtensible(t *testing.T) {
	zero := int64(0)
	type enc interface {
		Encode() ([]byte, error)
		EncodeUPER() ([]byte, error)
		EncodeJER() ([]byte, error)
	}
	refused := func(name string, v enc) {
		for i, f := range []func() ([]byte, error){v.Encode, v.EncodeUPER, v.EncodeJER} {
			if b, err := f(); !errors.Is(err, rt.ErrIOCUnknown) {
				t.Errorf("%s codec %d: % x, %v, want ErrIOCUnknown", name, i, b, err)
			}
		}
	}
	legal := func(name string, v enc, aper []byte) {
		b, err := v.Encode()
		if err != nil || (aper != nil && !bytes.Equal(b, aper)) {
			t.Errorf("%s: APER % x, %v, want % x", name, b, err, aper)
		}
		if _, err := v.EncodeUPER(); err != nil {
			t.Errorf("%s: UPER: %v", name, err)
		}
		if _, err := v.EncodeJER(); err != nil {
			t.Errorf("%s: JER: %v", name, err)
		}
	}
	// "q" is in no row of Ke, "z" is in a row of Ks but in none of Ke
	for _, id := range []string{"q", "z"} {
		refused("ExMap "+id, &ok.ExMap{Id: id, M: ok.ExMapM{{Key: "x",
			Value: ok.ExMapMMemberValue{Present: ok.ExMapMMemberValuePrINTEGER, INTEGER: &zero}}}})
		refused("ExList "+id, &ok.ExList{Id: id, M: ok.ExListM{{Present: ok.ExListMMemberPrINTEGER, INTEGER: &zero}}})
		refused("ExDeep "+id, &ok.ExDeep{Id: id, M: ok.ExDeepM{Value: &ok.ExDeepMValue{Present: ok.ExDeepMValuePrINTEGER, INTEGER: &zero}}})
		idc := id
		refused("ExOpt "+id, &ok.ExOpt{Id: &idc, M: ok.ExOptM{Value: &ok.ExOptMValue{Present: ok.ExOptMValuePrINTEGER, INTEGER: &zero}}})
		refused("ExTwo "+id, &ok.ExTwo{A: id, B: "aaa",
			M: ok.ExTwoM{Value: ok.ExTwoMValue{Present: ok.ExTwoMValuePrINTEGER, INTEGER: &zero}},
			N: ok.ExTwoN{Value: ok.ExTwoNValue{Present: ok.ExTwoNValuePrINTEGER, INTEGER: &zero}}})
		// no open type value: nothing needs the id to be in a row
		legal("ExList empty "+id, &ok.ExList{Id: id}, append(append([]byte{1}, id...), 0))
		legal("ExDeep absent "+id, &ok.ExDeep{Id: id}, nil)
		legal("ExOpt absent "+id, &ok.ExOpt{Id: &idc}, nil)
	}
	// the decoders refuse what is refused above
	if v, err := ok.DecodeExList([]byte{1, 'q', 1, 2, 1, 0}); err == nil {
		t.Errorf("ExList q: decoded %+v", v)
	}
	legal("ExList aaa", &ok.ExList{Id: "aaa", M: ok.ExListM{{Present: ok.ExListMMemberPrINTEGER, INTEGER: &zero}}},
		[]byte{3, 'a', 'a', 'a', 1, 2, 1, 0})
	legal("ExTwo aaa", &ok.ExTwo{A: "aaa", B: "aaa",
		M: ok.ExTwoM{Value: ok.ExTwoMValue{Present: ok.ExTwoMValuePrINTEGER, INTEGER: &zero}},
		N: ok.ExTwoN{Value: ok.ExTwoNValue{Present: ok.ExTwoNValuePrINTEGER, INTEGER: &zero}}}, nil)
}

// KNOWN-ISSUES rows 824, 826, 835: a parameterized object set in a table
// constraint, an extensible object set as actual parameter, TypeFromObject.
// The octets are those of check-2320 to check-2322 (C).
package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/mod2320v"
)

func Test2320Notation(t *testing.T) {
	check := func(name string, v any, want string, enc func() ([]byte, error),
		dec func([]byte) (any, error)) {
		t.Helper()
		out, err := enc()
		if err != nil || string(out) != want {
			t.Errorf("%s: %x %v, want %x", name, out, err, want)
			return
		}
		back, err := dec(out)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s decode: %+v %v", name, back, err)
		}
	}

	p := m.NewPt2320Id2(100)
	check("Pt2320 APER", &p, "\x01\x02\x01\x64", p.Encode,
		func(b []byte) (any, error) { return m.DecodePt2320(b) })
	check("Pt2320 UPER", &p, "\x01\x02\x01\x64", p.EncodeUPER,
		func(b []byte) (any, error) { return m.DecodeUPERPt2320(b) })

	// An id which the extensible set does not have is not refused by the
	// constraint (X.681 12.9); the two it has are decoded to their types.
	e := m.Ext2320{S: m.NewP2320P0Id1(5)}
	check("Ext2320 APER", &e, "\x01\x01\x01\xa0", e.Encode,
		func(b []byte) (any, error) { return m.DecodeExt2320(b) })
	check("Ext2320 UPER", &e, "\x01\x01\x01\xa0", e.EncodeUPER,
		func(b []byte) (any, error) { return m.DecodeUPERExt2320(b) })
	n := m.Ext2320{S: m.NewP2320P0Id5()}
	check("Ext2320 NULL", &n, "\x01\x05\x01\x00", n.Encode,
		func(b []byte) (any, error) { return m.DecodeExt2320(b) })

	f := m.From2320{A: 7, B: 3, C: m.From2320CDefault}
	check("From2320 APER", &f, "\x76", f.Encode,
		func(b []byte) (any, error) { return m.DecodeFrom2320(b) })
	f.C = 6
	check("From2320 APER c", &f, "\xf6\x01\x06", f.Encode,
		func(b []byte) (any, error) { return m.DecodeFrom2320(b) })
	check("From2320 UPER c", &f, "\xf6\x02\x0c", f.EncodeUPER,
		func(b []byte) (any, error) { return m.DecodeUPERFrom2320(b) })
	bad := m.From2320{A: 8, B: 3, C: 5}
	if _, err := bad.Encode(); err == nil {
		t.Error("From2320.a = 8 encoded")
	}
}

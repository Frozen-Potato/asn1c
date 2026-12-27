// KNOWN-ISSUES row 799: an assignment of an instance with an open type member
// directly in it has a Go name, and entry points where it is a PDU. The octets
// are those of the C code of the module (its converter, -iper and -iaper).
package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	no "asn1cgo.test/go/modulenamedopeninstance"
	use "asn1cgo.test/go/modulenamedopeninstanceuse"
)

type niPDU interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func niCheck[T niPDU](t *testing.T, v T, uper, aper string,
	decodeUPER, decode func([]byte) (T, error)) {
	t.Helper()
	for _, c := range []struct {
		want   string
		enc    func() ([]byte, error)
		decode func([]byte) (T, error)
	}{{uper, v.EncodeUPER, decodeUPER}, {aper, v.Encode, decode}} {
		b, err := c.enc()
		if err != nil {
			t.Errorf("%T: %v", v, err)
			continue
		}
		if got := hex.EncodeToString(b); got != c.want {
			t.Errorf("%T: %s, C %s", v, got, c.want)
		}
		w, _ := hex.DecodeString(c.want)
		back, err := c.decode(w)
		if err != nil {
			t.Errorf("%T: %s: %v", v, c.want, err)
		} else if !reflect.DeepEqual(back, v) {
			t.Errorf("%T: %s: decoded %+v, want %+v", v, c.want, back, v)
		}
	}
}

func TestNamedOpenInstance(t *testing.T) {
	p := func(v int64) *int64 { return &v }
	q := func(v bool) *bool { return &v }
	niCheck(t, &no.NiTA{Id: 1, Value: no.NiSetValue{Present: no.NiSetValuePrINTEGER, INTEGER: p(int64(-300))}},
		"01010302fed4", "01010302fed4",
		no.DecodeUPERNiTA, no.DecodeNiTA)
	niCheck(t, &no.NiTA{Id: 2, Value: no.NiSetValue{Present: no.NiSetValuePrBOOLEAN, BOOLEAN: q(true)}},
		"01020180", "01020180",
		no.DecodeUPERNiTA, no.DecodeNiTA)
	niCheck(t, &no.NiTG{Id: 1, Value: no.NiSetValue{Present: no.NiSetValuePrINTEGER, INTEGER: p(int64(-300))}},
		"01010302fed4", "01010302fed4",
		no.DecodeUPERNiTG, no.DecodeNiTG)
	niCheck(t, &no.NiTG{Id: 2, Value: no.NiSetValue{Present: no.NiSetValuePrBOOLEAN, BOOLEAN: q(true)}},
		"01020180", "01020180",
		no.DecodeUPERNiTG, no.DecodeNiTG)
	niCheck(t, &no.NiTT{Id: 1, Value: no.NiPTP0Value{Present: no.NiPTP0ValuePrINTEGER, INTEGER: p(int64(-300))}},
		"01010302fed4", "01010302fed4",
		no.DecodeUPERNiTT, no.DecodeNiTT)
	niCheck(t, &no.NiTT{Id: 2, Value: no.NiPTP0Value{Present: no.NiPTP0ValuePrBOOLEAN, BOOLEAN: q(true)}},
		"01020180", "01020180",
		no.DecodeUPERNiTT, no.DecodeNiTT)
	niCheck(t, &no.NiMsg2{Id: 1, Value: no.NiMsgValue{Present: no.NiMsgValuePrINTEGER, INTEGER: p(int64(-300))}},
		"01010302fed4", "01010302fed4",
		no.DecodeUPERNiMsg2, no.DecodeNiMsg2)
	niCheck(t, &no.NiMsg2{Id: 2, Value: no.NiMsgValue{Present: no.NiMsgValuePrBOOLEAN, BOOLEAN: q(true)}},
		"01020180", "01020180",
		no.DecodeUPERNiMsg2, no.DecodeNiMsg2)
	niCheck(t, &no.NiTB2{Id: 1, Value: no.NiPBP0Value{Present: no.NiPBP0ValuePrINTEGER, INTEGER: p(int64(-300))}, Y: 7},
		"01010302fed40107", "01010302fed40107",
		no.DecodeUPERNiTB2, no.DecodeNiTB2)
	niCheck(t, &no.NiTB2{Id: 2, Value: no.NiPBP0Value{Present: no.NiPBP0ValuePrBOOLEAN, BOOLEAN: q(true)}, Y: 7},
		"010201800107", "010201800107",
		no.DecodeUPERNiTB2, no.DecodeNiTB2)
	niCheck(t, &use.NiUX{Id: 1, Value: no.NiSetValue{Present: no.NiSetValuePrINTEGER, INTEGER: p(int64(-300))}},
		"01010302fed4", "01010302fed4",
		use.DecodeUPERNiUX, use.DecodeNiUX)
	niCheck(t, &use.NiUX{Id: 2, Value: no.NiSetValue{Present: no.NiSetValuePrBOOLEAN, BOOLEAN: q(true)}},
		"01020180", "01020180",
		use.DecodeUPERNiUX, use.DecodeNiUX)
}

// The names which are no PDU are types; the members keep the name of the
// object set.
func TestNamedOpenInstanceTypes(t *testing.T) {
	set := no.NiSet{Id: 1}
	h := no.NiHolder{M: set, N: no.NiSet(no.NiTS2(set)), Q: no.NiHolderQ{no.NiSet(no.NiTS(set))}}
	h.P = no.NiPBP0(no.NiTB(h.P))
	if h.M.Id != h.N.Id || h.M.Id != h.Q[0].Id {
		t.Error("conversion changed the value")
	}
}

// Lists of an instance named by object sets alone have entry points too.
func TestNamedOpenInstanceLists(t *testing.T) {
	i := int64(-300)
	b := true
	s1 := no.NiSet{Id: 1, Value: no.NiSetValue{Present: no.NiSetValuePrINTEGER, INTEGER: &i}}
	s2 := no.NiSet{Id: 2, Value: no.NiSetValue{Present: no.NiSetValuePrBOOLEAN, BOOLEAN: &b}}
	m1 := no.NiPIP0Member{Id: 1, Value: no.NiPIP0MemberValue{Present: no.NiPIP0MemberValuePrINTEGER, INTEGER: &i}}
	m2 := no.NiPIP0Member{Id: 2, Value: no.NiPIP0MemberValue{Present: no.NiPIP0MemberValuePrBOOLEAN, BOOLEAN: &b}}
	niCheck(t, &no.NiTL2{s1, s2},
		"404040c0bfb50040806000", "4001010302fed401020180",
		no.DecodeUPERNiTL2, no.DecodeNiTL2)
	niCheck(t, &no.NiTU{s1},
		"0101010302fed4", "0101010302fed4",
		no.DecodeUPERNiTU, no.DecodeNiTU)
	niCheck(t, &no.NiTI{m1, m2},
		"0201010302fed401020180", "0201010302fed401020180",
		no.DecodeUPERNiTI, no.DecodeNiTI)
	niCheck(t, &use.NiUL{s2, s1},
		"40408060004040c0bfb500", "400102018001010302fed4",
		use.DecodeUPERNiUL, use.DecodeNiUL)
}

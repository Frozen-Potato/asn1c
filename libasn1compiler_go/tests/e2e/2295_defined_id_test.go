// KNOWN-ISSUES row 821: the id of a table is a member of a defined type which
// names the class field. The octets are those of X.691 worked by hand, which
// the C code of the module gives too (check-2295).
package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	m "asn1cgo.test/go/mod2295a"
)

type pdu2295 interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func check2295[T pdu2295](t *testing.T, v T, aper, uper string,
	decode, decodeUPER func([]byte) (T, error)) {
	t.Helper()
	for _, x := range []struct {
		want   string
		enc    func() ([]byte, error)
		decode func([]byte) (T, error)
	}{{aper, v.Encode, decode}, {uper, v.EncodeUPER, decodeUPER}} {
		out, err := x.enc()
		if err != nil || hex.EncodeToString(out) != x.want {
			t.Fatalf("%T encode: %x %v, want %s", v, out, err, x.want)
		}
		back, err := x.decode(out)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Fatalf("%T decode: %+v %v, want %+v", v, back, err, v)
		}
	}
}

func Test2295DefinedID(t *testing.T) {
	n, f, yes, no := int64(42), int64(5), true, false

	ta := m.NewTa2295Id1(n)
	check2295(t, &ta, "040154", "0402a8", m.DecodeTa2295, m.DecodeUPERTa2295)
	bad := ta
	bad.Id = 3 // no object of S2295
	if out, err := bad.Encode(); err == nil {
		t.Fatalf("Ta2295 id 3 encoded: %x", out)
	}
	if v, err := m.DecodeTa2295([]byte{0x0c, 0x01, 0x54}); err == nil {
		t.Fatalf("Ta2295 id 3 decoded: %+v", v)
	}
	bad.Id = 2 // the object of BOOLEAN
	if out, err := bad.Encode(); err == nil {
		t.Fatalf("Ta2295 id 2 with an INTEGER encoded: %x", out)
	}

	tb := &m.Tb2295{Type: 2, Value: &m.Tb2295Value{
		Present: m.Tb2295ValuePrBOOLEAN, BOOLEAN: &yes}}
	check2295(t, tb, "840180", "840300", m.DecodeTb2295, m.DecodeUPERTb2295)
	check2295(t, &m.Tb2295{Type: 2}, "04", "04", m.DecodeTb2295,
		m.DecodeUPERTb2295)

	c := m.Top2295(7)
	tc := &m.Tc2295{Id: 300, C: &c, Value: &m.Tc2295Value{
		Present: m.Tc2295ValuePrINTEGER0100, INTEGER0100: &f}}
	check2295(t, tc, "60012c010a0007", "696008500e", m.DecodeTc2295,
		m.DecodeUPERTc2295)

	td := &m.Td2295{N: m.Td2295N{Id: 400}, Value: m.Td2295Value{
		Present: m.Td2295ValuePrBOOLEAN, BOOLEAN: &no}}
	check2295(t, td, "01900100", "64004000", m.DecodeTd2295,
		m.DecodeUPERTd2295)

	te := &m.Te2295{Id: 400, In: m.Te2295In{Value: m.Te2295InValue{
		Present: m.Te2295InValuePrBOOLEAN, BOOLEAN: &yes}}}
	check2295(t, te, "01900180", "64006000", m.DecodeTe2295,
		m.DecodeUPERTe2295)

	tf := &m.Tf2295{
		{Id: 300, Value: m.Tf2295MemberValue{
			Present: m.Tf2295MemberValuePrINTEGER0100, INTEGER0100: &f}},
		{Id: 400, Value: m.Tf2295MemberValue{
			Present: m.Tf2295MemberValuePrBOOLEAN, BOOLEAN: &yes}},
	}
	check2295(t, tf, "02012c010a01900180", "024b004299001800",
		m.DecodeTf2295, m.DecodeUPERTf2295)

	th := &m.Th2295{Id: 2, Value: m.S2295Value{
		Present: m.S2295ValuePrBOOLEAN, BOOLEAN: &yes}}
	check2295(t, th, "200180", "201800", m.DecodeTh2295,
		m.DecodeUPERTh2295)

	ti := &m.Ti2295{Present: m.Ti2295PrA, A: &m.Ti2295A{Id: 400,
		Value: m.Ti2295AValue{Present: m.Ti2295AValuePrBOOLEAN,
			BOOLEAN: &yes}}}
	check2295(t, ti, "0001900180", "32003000", m.DecodeTi2295,
		m.DecodeUPERTi2295)

	three := int64(3)
	tj := m.NewTj2295Id5(three)
	check2295(t, &tj, "01050160", "01050160", m.DecodeTj2295,
		m.DecodeUPERTj2295)
	tj.A = m.Uns2295(^uint64(0)) // no component holds the id -1
	tj.Value = m.Tj2295Value{Present: m.Tj2295ValuePrBOOLEAN, BOOLEAN: &yes}
	if out, err := tj.Encode(); err == nil {
		t.Fatalf("Tj2295 id 2^64-1 encoded: %x", out)
	}
}

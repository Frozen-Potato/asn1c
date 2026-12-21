package e2e

import (
	"reflect"
	"testing"

	oc "asn1cgo.test/go/opencycle"
)

// KNOWN-ISSUES rows 534, 535, 536: types that contain each other through the
// object set of an open type (1385-open-cycle.asn). The alternative of the
// value union that refers back to the type with the open type is a pointer in
// the C structure and in the flat structure; the Go field of an alternative is
// a pointer in every case. Nested values round-trip through APER and UPER.

func ocB(v bool) *bool   { return &v }
func ocI(v int64) *int64 { return &v }
func ocBool(v bool) oc.OcEValue {
	return oc.OcEValue{Present: oc.OcEValuePrBOOLEAN, BOOLEAN: ocB(v)}
}

func ocTop() *oc.OcTop {
	// a type in its own open type (row 534), three levels deep
	self := oc.OcSelf{Id: 6, Value: oc.OcSelfValue{
		Present: oc.OcSelfValuePrOcSelf,
		OcSelf: &oc.OcSelf{Id: 6, Value: oc.OcSelfValue{
			Present: oc.OcSelfValuePrOcSelf,
			OcSelf: &oc.OcSelf{Id: 1, Value: oc.OcSelfValue{
				Present: oc.OcSelfValuePrBOOLEAN, BOOLEAN: ocB(true)}}}}}}
	// a SEQUENCE OF the type with the open type (row 535)
	inner := oc.OcOps{
		{Id: 3, Value: oc.OcOpValue{Present: oc.OcOpValuePrINTEGER0255, INTEGER0255: ocI(9)}},
		{Id: 2, Value: oc.OcOpValue{Present: oc.OcOpValuePrOcOps, OcOps: &oc.OcOps{
			{Id: 1, Value: oc.OcOpValue{Present: oc.OcOpValuePrBOOLEAN, BOOLEAN: ocB(true)}}}}},
	}
	ops := oc.OcOps{
		{Id: 1, Value: oc.OcOpValue{Present: oc.OcOpValuePrBOOLEAN, BOOLEAN: ocB(false)}},
		{Id: 2, Value: oc.OcOpValue{Present: oc.OcOpValuePrOcOps, OcOps: &inner}},
	}
	// the X.501 Attribute (row 535)
	attr := oc.OcAttr{Type: 2, Values: oc.OcAttrValues{
		{Present: oc.OcAttrValuesMemberPrOcAttr, OcAttr: &oc.OcAttr{Type: 2,
			Values: oc.OcAttrValues{
				{Present: oc.OcAttrValuesMemberPrOcAttr, OcAttr: &oc.OcAttr{Type: 3,
					Values: oc.OcAttrValues{
						{Present: oc.OcAttrValuesMemberPrINTEGER0255, INTEGER0255: ocI(200)},
					}}},
			}}},
	}}
	// two types in the open type of each other (row 536)
	e := oc.OcE{Id: 2, Value: oc.OcEValue{Present: oc.OcEValuePrOcE,
		OcE: &oc.OcE{Id: 3, Value: oc.OcEValue{Present: oc.OcEValuePrOcF,
			OcF: &oc.OcF{Id: 2, Value: oc.OcFValue{Present: oc.OcFValuePrOcE,
				OcE: &oc.OcE{Id: 1, Value: ocBool(true)}}}}}}}
	f := oc.OcF{Id: 3, Value: oc.OcFValue{Present: oc.OcFValuePrOcF,
		OcF: &oc.OcF{Id: 2, Value: oc.OcFValue{Present: oc.OcFValuePrOcE,
			OcE: &oc.OcE{Id: 1, Value: ocBool(false)}}}}}
	// a cycle of three types through two sets
	hleaf := oc.OcH3{Id: 1, Value: oc.OcH3Value{
		Present: oc.OcH3ValuePrBOOLEAN, BOOLEAN: ocB(true)}}
	hmid := &oc.OcH1{Id: 2, Value: oc.OcH1Value{
		Present: oc.OcH1ValuePrOcH2, OcH2: &oc.OcH2{X: hleaf}}}
	h := oc.OcH1{Id: 2, Value: oc.OcH1Value{
		Present: oc.OcH1ValuePrOcH2,
		OcH2: &oc.OcH2{X: oc.OcH3{Id: 2, Value: oc.OcH3Value{
			Present: oc.OcH3ValuePrOcH1, OcH1: hmid}}}}}
	// through a CHOICE, an OPTIONAL open type and a type written in the object
	inl := &oc.OcKVSEQUENCEOOcK2NINTEGER09{
		O: oc.OcK2{Id: 2, Value: oc.OcK2Value{
			Present: oc.OcK2ValuePrOcK, OcK: &oc.OcK{Id: 2}}},
		N: 5,
	}
	kin := &oc.OcK{Id: 3, Value: &oc.OcKValue{
		Present:                 oc.OcKValuePrSEQUENCEOOcK2NINTEGER09,
		SEQUENCEOOcK2NINTEGER09: inl,
	}}
	ch := &oc.OcCh{Present: oc.OcChPrK, K: &oc.OcK2{Id: 2, Value: oc.OcK2Value{
		Present: oc.OcK2ValuePrOcK, OcK: kin}}}
	k := oc.OcK{Id: 2, Value: &oc.OcKValue{Present: oc.OcKValuePrOcCh, OcCh: ch}}
	k2 := oc.OcK2{Id: 2, Value: oc.OcK2Value{Present: oc.OcK2ValuePrOcK,
		OcK: &oc.OcK{Id: 2, Value: &oc.OcKValue{Present: oc.OcKValuePrOcCh,
			OcCh: &oc.OcCh{Present: oc.OcChPrB, B: ocB(true)}}}}}
	return &oc.OcTop{Self: self, Ops: ops, Attr: attr, E: e, F: f, H: h, K: k, K2: k2}
}

func TestOpenCycle(t *testing.T) {
	want := ocTop()
	for name, c := range map[string]struct {
		enc func() ([]byte, error)
		dec func([]byte) (*oc.OcTop, error)
	}{
		"APER": {want.Encode, oc.DecodeOcTop},
		"UPER": {want.EncodeUPER, oc.DecodeUPEROcTop},
	} {
		b, err := c.enc()
		if err != nil {
			t.Fatalf("%s: encode: %v", name, err)
		}
		got, err := c.dec(b)
		if err != nil {
			t.Fatalf("%s: decode: %v", name, err)
		}
		if !reflect.DeepEqual(got, want) {
			t.Fatalf("%s: round trip differs\n got %+v\nwant %+v", name, got, want)
		}
		// every prefix is refused or decoded, never a crash
		for n := 0; n < len(b); n++ {
			_, _ = c.dec(b[:n])
		}
	}
}

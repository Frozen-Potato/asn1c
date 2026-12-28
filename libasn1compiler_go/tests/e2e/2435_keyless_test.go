package m2435

import (
	"reflect"
	"testing"
)

// An object without the key field of an open type is selected by no key value
// (X.681 13.1, X.682 10.19).

type coder interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

func good[T coder](t *testing.T, what string, in T,
	aper, uper, jer func([]byte) (T, error)) {
	t.Helper()
	for _, c := range []struct {
		enc func() ([]byte, error)
		dec func([]byte) (T, error)
	}{{in.Encode, aper}, {in.EncodeUPER, uper}, {in.EncodeJER, jer}} {
		b, err := c.enc()
		if err != nil {
			t.Errorf("%s: not encoded: %v", what, err)
			continue
		}
		out, err := c.dec(b)
		if err != nil || !reflect.DeepEqual(out, in) {
			t.Errorf("%s: %x decoded as %+v, %v", what, b, out, err)
		}
	}
}

func bad(t *testing.T, what string, in coder) {
	t.Helper()
	for _, enc := range []func() ([]byte, error){in.Encode, in.EncodeUPER, in.EncodeJER} {
		if b, err := enc(); err == nil {
			t.Errorf("%s: encoded as %x", what, b)
		}
	}
}

func TestKeyless(t *testing.T) {
	yes, n := true, int64(7)
	oct := []byte{1}
	// closed set
	good(t, "Mc 10", &Mc{B: 10, Value: McValue{Present: McValuePrBOOLEAN, BOOLEAN: &yes}},
		DecodeMc, DecodeUPERMc, DecodeJERMc)
	good(t, "Mc 30", &Mc{B: 30, Value: McValue{Present: McValuePrINTEGER, INTEGER: &n}},
		DecodeMc, DecodeUPERMc, DecodeJERMc)
	bad(t, "Mc 99", &Mc{B: 99, Value: McValue{Present: McValuePrBOOLEAN, BOOLEAN: &yes}})
	bad(t, "Mc 10 NULL", &Mc{B: 10, Value: McValue{Present: McValuePrNULL}})
	bad(t, "Mc 30 OCTET STRING", &Mc{B: 30, Value: McValue{Present: McValuePrOCTETSTRING, OCTETSTRING: &oct}})
	bad(t, "Mc 10 nothing", &Mc{B: 10})
	// the open type OPTIONAL
	good(t, "Oc 10", &Oc{B: 10, Value: &OcValue{Present: OcValuePrBOOLEAN, BOOLEAN: &yes}},
		DecodeOc, DecodeUPEROc, DecodeJEROc)
	good(t, "Oc 10 absent", &Oc{B: 10}, DecodeOc, DecodeUPEROc, DecodeJEROc)
	bad(t, "Oc 99 absent", &Oc{B: 99})
	bad(t, "Oc 10 NULL", &Oc{B: 10, Value: &OcValue{Present: OcValuePrNULL}})
	// extensible set, the object without the key first
	good(t, "Mx 10", &Mx{B: 10, Value: MxValue{Present: MxValuePrBOOLEAN, BOOLEAN: &yes}},
		DecodeMx, DecodeUPERMx, DecodeJERMx)
	good(t, "Mx 30", &Mx{B: 30, Value: MxValue{Present: MxValuePrINTEGER, INTEGER: &n}},
		DecodeMx, DecodeUPERMx, DecodeJERMx)
	bad(t, "Mx 10 NULL", &Mx{B: 10, Value: MxValue{Present: MxValuePrNULL}})
	bad(t, "Mx 99", &Mx{B: 99, Value: MxValue{Present: MxValuePrBOOLEAN, BOOLEAN: &yes}})
	good(t, "Ox 30", &Ox{B: 30, Value: &OxValue{Present: OxValuePrINTEGER, INTEGER: &n}},
		DecodeOx, DecodeUPEROx, DecodeJEROx)
	good(t, "Ox 30 absent", &Ox{B: 30}, DecodeOx, DecodeUPEROx, DecodeJEROx)
	// keys of other kinds
	good(t, "Ss two", &Ss{S: "two", Value: SsValue{Present: SsValuePrBOOLEAN, BOOLEAN: &yes}},
		DecodeSs, DecodeUPERSs, DecodeJERSs)
	good(t, "Se blue", &Se{E: ColorBlue, Value: SeValue{Present: SeValuePrINTEGER, INTEGER: &n}},
		DecodeSe, DecodeUPERSe, DecodeJERSe)
	bad(t, "Se red", &Se{E: ColorRed, Value: SeValue{Present: SeValuePrINTEGER, INTEGER: &n}})
	good(t, "Si 1", &Si{I: 1, Value: SiValue{Present: SiValuePrOnly, Only: &Only{A: 5, C: true}}},
		DecodeSi, DecodeUPERSi, DecodeJERSi)
}

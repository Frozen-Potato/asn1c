package e2e

// Table constraints through link fields (X.681 13.4): the values of the
// associated table are encoded and decoded, others are refused.

import (
	"encoding/hex"
	"reflect"
	"testing"

	lt "asn1cgo.test/go/linktypes"
)

func ltRT[T any](t *testing.T, name string, v *T, aper, uper string,
	enc, uperEnc func(*T) ([]byte, error), dec, uperDec func([]byte) (*T, error)) {
	t.Helper()
	for _, c := range []struct {
		want string
		enc  func(*T) ([]byte, error)
		dec  func([]byte) (*T, error)
	}{{aper, enc, dec}, {uper, uperEnc, uperDec}} {
		got, err := c.enc(v)
		if err != nil || hex.EncodeToString(got) != c.want {
			t.Errorf("%s: encode: %x, %v, want %s", name, got, err, c.want)
			continue
		}
		back, err := c.dec(got)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s %s: decode: got=%+v err=%v", name, c.want, back, err)
		}
	}
}

func ltNo[T any](t *testing.T, name, h string, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := hex.DecodeString(h)
	if err != nil {
		t.Fatal(err)
	}
	if v, err := dec(b); err == nil {
		t.Errorf("%s %s: accepted: %+v", name, h, v)
	}
}

func TestLinkFieldTypes(t *testing.T) {
	yes, str, num, one, three := true, "a", int64(7), int64(1), int64(3)
	ltRT(t, "LtOne", &lt.LtOne{I: 1, Value: &lt.LtOneValue{Present: lt.LtOneValuePrBOOLEAN, BOOLEAN: &yes}}, "8001010180", "808080c000",
		(*lt.LtOne).Encode, (*lt.LtOne).EncodeUPER, lt.DecodeLtOne, lt.DecodeUPERLtOne)
	ltRT(t, "LtOne", &lt.LtOne{I: 2, Value: &lt.LtOneValue{Present: lt.LtOneValuePrIA5String, IA5String: &str}}, "800102020161", "80810100e100",
		(*lt.LtOne).Encode, (*lt.LtOne).EncodeUPER, lt.DecodeLtOne, lt.DecodeUPERLtOne)
	ltRT(t, "LtMany", &lt.LtMany{I: 1, A: &one, Value: &lt.LtManyValue{Present: lt.LtManyValuePrBOOLEAN, BOOLEAN: &yes}}, "c0010101010180", "c0404040406000",
		(*lt.LtMany).Encode, (*lt.LtMany).EncodeUPER, lt.DecodeLtMany, lt.DecodeUPERLtMany)
	ltRT(t, "LtMany", &lt.LtMany{I: 2, A: &three, Value: &lt.LtManyValue{Present: lt.LtManyValuePrINTEGER, INTEGER: &num}}, "c001020103020107", "c0408040c08041c0",
		(*lt.LtMany).Encode, (*lt.LtMany).EncodeUPER, lt.DecodeLtMany, lt.DecodeUPERLtMany)
	ltRT(t, "LtOpen", &lt.LtOpen{I: 1, A: 1}, "01010101", "01010101",
		(*lt.LtOpen).Encode, (*lt.LtOpen).EncodeUPER, lt.DecodeLtOpen, lt.DecodeUPERLtOpen)
	ltRT(t, "LtOpen", &lt.LtOpen{I: 9, A: 9}, "01090109", "01090109",
		(*lt.LtOpen).Encode, (*lt.LtOpen).EncodeUPER, lt.DecodeLtOpen, lt.DecodeUPERLtOpen)
	// no &err for id 3
	ltNo(t, "LtOne", "8001030180", lt.DecodeLtOne)
	ltNo(t, "LtOne", "808180c000", lt.DecodeUPERLtOne)
	// code 3 is not in the &Errs of id 1
	ltNo(t, "LtMany", "c001010103020107", lt.DecodeLtMany)
	ltNo(t, "LtMany", "c0404040c08041c0", lt.DecodeUPERLtMany)
	// the &Par of code 2 is no BOOLEAN
	ltNo(t, "LtMany", "c0010101020180", lt.DecodeLtMany)
	ltNo(t, "LtMany", "c0404040806000", lt.DecodeUPERLtMany)
	// code 3 with id 1
	ltNo(t, "LtOpen", "01010103", lt.DecodeLtOpen)
	ltNo(t, "LtOpen", "01010103", lt.DecodeUPERLtOpen)
	ltRT(t, "LtValue", &lt.LtValue{I: 1, N: 2}, "01010102", "01010102",
		(*lt.LtValue).Encode, (*lt.LtValue).EncodeUPER, lt.DecodeLtValue, lt.DecodeUPERLtValue)
	ltRT(t, "LtValue", &lt.LtValue{I: 2, N: 9}, "01020109", "01020109",
		(*lt.LtValue).Encode, (*lt.LtValue).EncodeUPER, lt.DecodeLtValue, lt.DecodeUPERLtValue)
	// 7 is not a value of the &Vs of id 1
	ltNo(t, "LtValue", "01010107", lt.DecodeLtValue)
	ltNo(t, "LtValue", "01010107", lt.DecodeUPERLtValue)
	if b, err := (&lt.LtValue{I: 1, N: 7}).Encode(); err == nil {
		t.Errorf("LtValue: refused value encoded: %x", b)
	}
	// the encoder refuses such a value too
	bad := &lt.LtMany{I: 1, A: &three, Value: &lt.LtManyValue{Present: lt.LtManyValuePrINTEGER, INTEGER: &num}}
	if b, err := bad.Encode(); err == nil {
		t.Errorf("LtMany: refused value encoded: %x", b)
	}
}

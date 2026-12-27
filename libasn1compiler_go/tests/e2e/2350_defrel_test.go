package moduledefrel

import (
	"bytes"
	"reflect"
	"testing"

	def "asn1cgo.test/go/moduledefreldef"
)

// The octets are made by hand from X.691; the C test check-2350 has the same.

func drelCheck[T any](t *testing.T, name string, in *T, enc func() ([]byte, error),
	want []byte, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := enc()
	if err != nil {
		t.Fatalf("%s: encode: %v", name, err)
	}
	if want != nil && !bytes.Equal(b, want) {
		t.Fatalf("%s: got %X, want %X", name, b, want)
	}
	if dec == nil {
		return
	}
	got, err := dec(b)
	if err != nil || !reflect.DeepEqual(got, in) {
		t.Fatalf("%s: decode %X: got=%+v err=%v", name, b, got, err)
	}
}

func TestRelationOverTable(t *testing.T) {
	x, yes, no := "x", true, false
	one := def.NewDRelOneId2(x)
	drelCheck(t, "one APER", &one, one.Encode,
		[]byte{0x80, 0x01, 0x02, 0x02, 0x01, 0x78}, def.DecodeDRelOne)
	drelCheck(t, "one UPER", &one, one.EncodeUPER,
		[]byte{0x80, 0x81, 0x01, 0x00, 0xF8, 0x00}, def.DecodeUPERDRelOne)
	drelCheck(t, "one JER", &one, one.EncodeJER, nil, def.DecodeJERDRelOne)
	absent := def.DRelOne{Id: 2}
	drelCheck(t, "absent APER", &absent, absent.Encode,
		[]byte{0x00, 0x01, 0x02}, def.DecodeDRelOne)

	tag := def.NewDRelTagId1(yes)
	drelCheck(t, "tag APER", &tag, tag.Encode,
		[]byte{0x01, 0x80, 0x01, 0x01}, def.DecodeDRelTag)
	drelCheck(t, "tag JER", &tag, tag.EncodeJER, nil, def.DecodeJERDRelTag)

	list := &DRelList{Id: 1, L: DRelListL{
		{Present: DRelListLMemberPrBOOLEAN, BOOLEAN: &yes},
		{Present: DRelListLMemberPrBOOLEAN, BOOLEAN: &no},
	}}
	drelCheck(t, "list APER", list, list.Encode,
		[]byte{0x01, 0x01, 0x02, 0x01, 0x80, 0x01, 0x00}, DecodeDRelList)
	drelCheck(t, "list JER", list, list.EncodeJER, nil, DecodeJERDRelList)
}

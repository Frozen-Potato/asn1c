package moduledefopen

import (
	"bytes"
	"reflect"
	"testing"

	def "asn1cgo.test/go/moduledefopendef"
)

// The octets are made by hand from X.691; the C test check-2306 has the same.

func dopenCheck[T any](t *testing.T, name string, in *T, enc func() ([]byte, error),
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

func TestOpenTypeOfDefinedType(t *testing.T) {
	x, yes, no := "x", true, false
	one := def.NewDOpenOneId2(x)
	dopenCheck(t, "one APER", &one, one.Encode,
		[]byte{0x80, 0x01, 0x02, 0x02, 0x01, 0x78}, def.DecodeDOpenOne)
	dopenCheck(t, "one UPER", &one, one.EncodeUPER,
		[]byte{0x80, 0x81, 0x01, 0x00, 0xF8, 0x00}, def.DecodeUPERDOpenOne)
	dopenCheck(t, "one JER", &one, one.EncodeJER, nil, def.DecodeJERDOpenOne)
	absent := def.DOpenOne{Id: 2}
	dopenCheck(t, "absent APER", &absent, absent.Encode,
		[]byte{0x00, 0x01, 0x02}, def.DecodeDOpenOne)

	tag := def.NewDOpenTagId1(yes)
	dopenCheck(t, "tag APER", &tag, tag.Encode,
		[]byte{0x01, 0x80, 0x01, 0x01}, def.DecodeDOpenTag)
	dopenCheck(t, "tag JER", &tag, tag.EncodeJER, nil, def.DecodeJERDOpenTag)

	list := &DOpenList{Id: 1, L: DOpenListL{
		{Present: DOpenListLMemberPrBOOLEAN, BOOLEAN: &yes},
		{Present: DOpenListLMemberPrBOOLEAN, BOOLEAN: &no},
	}}
	dopenCheck(t, "list APER", list, list.Encode,
		[]byte{0x01, 0x01, 0x02, 0x01, 0x80, 0x01, 0x00}, DecodeDOpenList)
	dopenCheck(t, "list JER", list, list.EncodeJER, nil, DecodeJERDOpenList)
}

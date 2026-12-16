package e2e

import (
	"bytes"
	"reflect"
	"testing"

	ek "asn1cgo.test/go/enumkeyopen"
	es "asn1cgo.test/go/enumkeyshade"
)

// An open type selected by the key of a named ENUMERATED type
// (tests/e2e/791-enum-key-open.asn; X.681 9.6, X.682 10.5, 10.7). The Go
// constructors write the selector as the constant of that type. The APER bytes
// are hand-computed: the enumerators are numbered in ascending order of their
// values (X.691 14.1, 14.2: Color is blue(-3)=0, red(5)=1, green(7)=2), then the
// open type is aligned and carries its own length (X.691 11.2.1).
//
//	P1 red 5       -> 01 | pad | 02 01 05          = 40 02 01 05
//	P1 green TRUE  -> 10 | pad | 01 80             = 80 01 80
//	P1 blue "q"    -> 00 | pad | 02 01 71          = 00 02 01 71
//	P2 one 1       -> ext bit 0, index 0, pad      = 00 02 01 01
//	P3 go 2        -> index 2 of 4 (two bits)      = 80 02 01 02
//	P3 int-a NULL  -> index 3; the empty encoding of NULL becomes one octet 00
//	                  (X.691 11.1.3.1, 11.2.1)          = c0 01 00
//	P4 dark 7      -> index 0 of 2 (one bit)       = 00 02 01 07
//	P6 c TRUE      -> index 2 of 3                 = 80 01 80
//	P8 red 5       -> OPTIONAL present, 01          = a0 02 01 05 (absent: 20)
//	P9 [red 5]     -> count 01, then 40 02 01 05   = 01 40 02 01 05
func TestEnumKeyOpen(t *testing.T) {
	five, seven, one, tr := int64(5), int64(7), int64(1), true
	cases := []struct {
		name string
		v    interface {
			Encode() ([]byte, error)
			EncodeUPER() ([]byte, error)
		}
		want []byte
		dec  func([]byte) (any, error)
		upd  func([]byte) (any, error)
	}{
		{"P1 red", ptr(ek.NewEkP1Red(five)), []byte{0x40, 2, 1, 5},
			func(b []byte) (any, error) { return ek.DecodeEkP1(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP1(b) }},
		{"P1 green", ptr(ek.NewEkP1Green(true)), []byte{0x80, 1, 0x80},
			func(b []byte) (any, error) { return ek.DecodeEkP1(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP1(b) }},
		{"P1 blue", ptr(ek.NewEkP1Blue("q")), []byte{0x00, 2, 1, 'q'},
			func(b []byte) (any, error) { return ek.DecodeEkP1(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP1(b) }},
		{"P2 one", ptr(ek.NewEkP2One(one)), []byte{0x00, 2, 1, 1},
			func(b []byte) (any, error) { return ek.DecodeEkP2(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP2(b) }},
		{"P3 go", ptr(ek.NewEkP3Go(2)), []byte{0x80, 2, 1, 2},
			func(b []byte) (any, error) { return ek.DecodeEkP3(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP3(b) }},
		{"P3 int-a", ptr(ek.NewEkP3IntA()), []byte{0xc0, 1, 0},
			func(b []byte) (any, error) { return ek.DecodeEkP3(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP3(b) }},
		{"P4 dark", ptr(ek.NewEkP4Dark(seven)), []byte{0x00, 2, 1, 7},
			func(b []byte) (any, error) { return ek.DecodeEkP4(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP4(b) }},
		{"P5 red", ptr(ek.NewEkP5Red(five)), []byte{0x40, 2, 1, 5},
			func(b []byte) (any, error) { return ek.DecodeEkP5(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP5(b) }},
		{"P6 c", ptr(ek.NewEkP6Id2(tr)), []byte{0x80, 1, 0x80},
			func(b []byte) (any, error) { return ek.DecodeEkP6(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP6(b) }},
		{"P8 red", ptr(ek.NewEkP8Red(five)), []byte{0xa0, 2, 1, 5},
			func(b []byte) (any, error) { return ek.DecodeEkP8(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP8(b) }},
		{"P8 absent", &ek.EkP8{Id: ek.EkColorRed}, []byte{0x20},
			func(b []byte) (any, error) { return ek.DecodeEkP8(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP8(b) }},
		{"P9", &ek.EkP9{ek.NewEkP9MemberRed(five)}, []byte{1, 0x40, 2, 1, 5},
			func(b []byte) (any, error) { return ek.DecodeEkP9(b) }, func(b []byte) (any, error) { return ek.DecodeUPEREkP9(b) }},
	}
	for _, c := range cases {
		b, err := c.v.Encode()
		if err != nil || !bytes.Equal(b, c.want) {
			t.Errorf("%s: APER % x, %v, want % x", c.name, b, err, c.want)
			continue
		}
		got, err := c.dec(b)
		if err != nil || !reflect.DeepEqual(got, c.v) {
			t.Errorf("%s: APER decode %+v, %v, want %+v", c.name, got, err, c.v)
		}
		u, err := c.v.EncodeUPER()
		if err != nil {
			t.Errorf("%s: UPER encode: %v", c.name, err)
			continue
		}
		got, err = c.upd(u)
		if err != nil || !reflect.DeepEqual(got, c.v) {
			t.Errorf("%s: UPER decode %+v, %v, want %+v", c.name, got, err, c.v)
		}
	}

	// the selector is the constant of the enumerated type
	if ek.NewEkP1Red(five).Id != ek.EkColorRed || ek.NewEkP1Blue("q").Id != ek.EkColorBlue ||
		ek.NewEkP2Two(true).Id != ek.EkExtTwo || ek.NewEkP3FuncX(true).Id != ek.EkMangleFuncX ||
		ek.NewEkP3Type(1).Id != ek.EkMangleType || ek.NewEkP4Light(true).Id != es.EkShadeLight ||
		ek.NewEkP5Green(true).Id != ek.EkColorGreen || ek.NewEkP9MemberRed(1).Id != ek.EkColorRed {
		t.Error("a constructor selected another enumerator")
	}

	// the key outside the SEQUENCE of the value
	p7 := ek.EkP7{Id: ek.EkColorRed, W: ek.EkP7W{Value: ek.EkP7WValue{Present: ek.EkP7WValuePrINTEGER, INTEGER: &five}}}
	if b, err := p7.Encode(); err != nil || !bytes.Equal(b, []byte{0x40, 2, 1, 5}) {
		t.Errorf("P7: % x, %v", b, err)
	}
	p7.Id = ek.EkColorGreen
	if _, err := p7.Encode(); err == nil {
		t.Error("P7: the enumerator green selects BOOLEAN, INTEGER was encoded")
	}

	// an enumerator that selects another alternative is refused
	bad := ek.EkP1{Id: ek.EkColorGreen, Value: ek.EkP1Value{Present: ek.EkP1ValuePrINTEGER, INTEGER: &five}}
	if _, err := bad.Encode(); err == nil {
		t.Error("P1: green with INTEGER was encoded")
	}
	if _, err := bad.EncodeUPER(); err == nil {
		t.Error("P1: green with INTEGER was encoded by UPER")
	}
}

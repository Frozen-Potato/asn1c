package m2450

import (
	"reflect"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

type pdu[T any] interface {
	*T
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func round[T any, P pdu[T]](t *testing.T, what string, in P,
	aper, uper func([]byte) (*T, error)) {
	t.Helper()
	enc := []func() ([]byte, error){in.Encode, in.EncodeUPER}
	dec := []func([]byte) (*T, error){aper, uper}
	for i := range enc {
		b, err := enc[i]()
		if err != nil {
			t.Fatalf("%s: encode: %v", what, err)
		}
		back, err := dec[i](b)
		if err != nil || !reflect.DeepEqual(back, (*T)(in)) {
			t.Fatalf("%s: decode %x: %+v, %v", what, b, back, err)
		}
	}
}

func TestSecondValueField(t *testing.T) {
	one := NewQIId1(-3)
	two := NewQIId2(true)
	if one.B != 5 || two.B != 1000000000000 {
		t.Fatalf("constructors: %d %d", one.B, two.B)
	}
	round(t, "QI 1", &one, DecodeQI, DecodeUPERQI)
	round(t, "QI 2", &two, DecodeQI, DecodeUPERQI)
	b1, b2 := NewQBId1(3), NewQBId2(true)
	if !b1.B || b2.B {
		t.Fatal("constructors: QB")
	}
	round(t, "QB 1", &b1, DecodeQB, DecodeUPERQB)
	round(t, "QB 2", &b2, DecodeQB, DecodeUPERQB)
	// no literal of the field's type: the caller sets it
	s := NewQSId1(3)
	s.B = "p"
	round(t, "QS", &s, DecodeQS, DecodeUPERQS)
	two.B = 6
	if _, err := two.EncodeUPER(); err == nil {
		t.Error("a value of another object is accepted")
	}
}

func TestOptionalOutside(t *testing.T) {
	five, seven := int64(5), int64(7)
	yes := true
	in := OIn{Value: OInValue{Present: OInValuePrBOOLEAN, BOOLEAN: &yes}}
	round(t, "absent", &O{Id: 1, In: in}, DecodeO, DecodeUPERO)
	in.N, in.O, in.P, in.Q = &five, &seven, &five, &five
	round(t, "present", &O{Id: 1, In: in}, DecodeO, DecodeUPERO)
	in.N = &seven
	if _, err := (&O{Id: 1, In: in}).EncodeUPER(); err == nil {
		t.Error("a value of no object is accepted")
	}
}

func TestEmptySet(t *testing.T) {
	in := &E{Id: 7, Value: EValue{Present: EValuePrUnknown,
		Unknown: &rt.OpenTypeRaw{Codec: rt.CodecUPER, Bytes: []byte{0x80}}}}
	b, err := in.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	back, err := DecodeUPERE(b)
	if err != nil || !reflect.DeepEqual(back, in) {
		t.Fatalf("decode %x: %+v, %v", b, back, err)
	}
}

// Object sets of which no object gives a type: only the unknown alternative
// of an extensible set has a value.
func TestNoType(t *testing.T) {
	round(t, "NB", &NB{Id: 1}, DecodeNB, DecodeUPERNB)
	round(t, "ND", &ND{Id: 1, Z: true}, DecodeND, DecodeUPERND)
	unk := &rt.OpenTypeRaw{Codec: rt.CodecUPER, Bytes: []byte{0x80}}
	nc := &NC{Id: 7, Value: NCValue{Present: NCValuePrUnknown, Unknown: unk}}
	b, err := nc.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	back, err := DecodeUPERNC(b)
	if err != nil || !reflect.DeepEqual(back, nc) {
		t.Fatalf("NC %x: %+v, %v", b, back, err)
	}
	nd := &ND{Id: 7, Value: &NDValue{Present: NDValuePrUnknown, Unknown: unk}}
	if b, err = nd.EncodeUPER(); err != nil {
		t.Fatal(err)
	}
	if back, err := DecodeUPERND(b); err != nil || !reflect.DeepEqual(back, nd) {
		t.Fatalf("ND %x: %+v, %v", b, back, err)
	}
	if b, err := (&NA{Id: 1}).EncodeUPER(); err == nil {
		t.Errorf("NA encoded: %x", b)
	}
}

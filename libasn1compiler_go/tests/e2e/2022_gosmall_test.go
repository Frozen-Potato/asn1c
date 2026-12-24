package modulegosmallshapes

import (
	"reflect"
	"strings"
	"testing"
)

// The package of 2022-gosmall.asn builds, and its values go through every
// codec and back: named elements of lists, values of big INTEGERs, open type
// alternatives with members of the same names, the labels of an object type
// written over several lines, and a value named t.

func gsInt(v int64) *int64 { return &v }
func gsBool(v bool) *bool  { return &v }

type gsValue interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

func gsRoundTrip[T gsValue](t *testing.T, in T, aper, uper, jer func([]byte) (T, error),
	xer func(T) ([]byte, error)) {
	t.Helper()
	for _, c := range []struct {
		name string
		enc  func() ([]byte, error)
		dec  func([]byte) (T, error)
	}{
		{"APER", in.Encode, aper},
		{"UPER", in.EncodeUPER, uper},
		{"JER", in.EncodeJER, jer},
	} {
		b, err := c.enc()
		if err != nil {
			t.Fatalf("%T %s: encode: %v", in, c.name, err)
		}
		got, err := c.dec(b)
		if err != nil || !reflect.DeepEqual(got, in) {
			t.Fatalf("%T %s: decode %X: got=%+v err=%v", in, c.name, b, got, err)
		}
	}
	if b, err := xer(in); err != nil || len(b) == 0 {
		t.Fatalf("%T XER: %q %v", in, b, err)
	}
}

func TestNamedElements(t *testing.T) {
	sq := NewNamedSqS()
	sq.X = 3
	in := &Named{
		Ch: NamedCh{{Present: NamedChCPrZ, Z: gsBool(true)},
			{Present: NamedChCPrN, N: gsInt(5)}},
		Sq:    NamedSq{*sq},
		Deep:  NamedDeep{{{X: 1}, {X: 255}}, {{X: 2}}},
		Mixed: NamedMixed{{{Y: true}}, {{Y: false}, {Y: true}}},
		Nums:  NamedNums{{1, 2}, {7}},
		Alt:   NamedAlt{Present: NamedAltPrL, L: &NamedAltL{{W: true}}},
	}
	gsRoundTrip(t, in, DecodeNamed, DecodeUPERNamed, DecodeJERNamed, xerNamed)

	l := &Listed{{X: 1}, {X: 7}}
	gsRoundTrip(t, l, DecodeListed, DecodeUPERListed, DecodeJERListed, xerListed)

	o := &OfInt{L: OfP0L{{V: 15}}}
	gsRoundTrip(t, o, DecodeOfInt, DecodeUPEROfInt, DecodeJEROfInt, xerOfInt)
}

func TestBigValues(t *testing.T) {
	for _, c := range []struct {
		big  Big
		text string
	}{
		{BigBigTop, "100000000000000000000000000000"},
		{BigBigBottom, "-100000000000000000000000000000"},
		{BigBigZero, "0"},
		{BigBigHigh, "128"},
	} {
		in := &Numbers{Big: c.big, Plain: PlainPlainMin, Uns: UnsignedUnsMax}
		gsRoundTrip(t, in, DecodeNumbers, DecodeUPERNumbers, DecodeJERNumbers, xerNumbers)
		b, err := in.EncodeJER()
		if err != nil || !strings.Contains(string(b), ":"+c.text+",") {
			t.Fatalf("JER of %s: %s %v", c.text, b, err)
		}
	}
	if uint64(PlainPlainBeyond) != 1<<63 || PlainPlainMax != 1<<63-1 {
		t.Fatal("values of Plain")
	}
}

func TestSameMemberNames(t *testing.T) {
	a := &Frame{I: 1, Value: FrameValue{
		Present: FrameValuePrSEQUENCEICLIdInnerWCLTypeInnerI,
		SEQUENCEICLIdInnerWCLTypeInnerI: &FrameVSEQUENCEICLIdInnerWCLTypeInnerI{I: 1,
			Value: FrameVSEQUENCEICLIdInnerWCLTypeInnerIValue{
				Present: FrameVSEQUENCEICLIdInnerWCLTypeInnerIValuePrINTEGER,
				INTEGER: gsInt(77)}}}}
	b := &Frame{I: 2, Value: FrameValue{
		Present: FrameValuePrSEQUENCEICLIdInnerWCLTypeInnerIEBOOLEAN,
		SEQUENCEICLIdInnerWCLTypeInnerIEBOOLEAN: &FrameVSEQUENCEICLIdInnerWCLTypeInnerIEBOOLEAN{I: 2,
			Value: FrameVSEQUENCEICLIdInnerWCLTypeInnerIEBOOLEANValue{
				Present: FrameVSEQUENCEICLIdInnerWCLTypeInnerIEBOOLEANValuePrBOOLEAN,
				BOOLEAN: gsBool(true)},
			E: true}}}
	for _, in := range []*Frame{a, b} {
		gsRoundTrip(t, in, DecodeFrame, DecodeUPERFrame, DecodeJERFrame, xerFrame)
	}
}

func TestTextLabelAndValueT(t *testing.T) {
	in := &Texted{I: 2, Value: TextedValue{Present: TextedValuePrINTEGER, INTEGER: gsInt(77)}}
	gsRoundTrip(t, in, DecodeTexted, DecodeUPERTexted, DecodeJERTexted, xerTexted)
	if VT != 128 {
		t.Fatal("the value t of V")
	}
}

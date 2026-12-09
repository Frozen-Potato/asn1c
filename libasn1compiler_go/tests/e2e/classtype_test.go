// A defined type that is a class field with a constraint of its own
// (tests/e2e/classtype.asn, Top2 ::= CL.&id (1..5), X.681 14.3, X.680 50.1):
// alone, as a SEQUENCE component (also OPTIONAL and DEFAULT), a CHOICE
// alternative, a SEQUENCE OF or SET OF element, and a bare class field as an
// element (SEQUENCE OF CL.&id). Copied into the generated module by
// tests/run-e2e.sh together with groupopen_test.go (the goCase helpers),
// seqof_test.go (siCase helpers), bits_test.go (bsXML) and default_test.go (the
// C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back and the C
// converter agrees (XER -> APER and UPER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte; the constraint is the one of INTEGER
// (1..5): the value 5 is 80 in UPER and APER, a value out of range is refused.
package e2e

import (
	"bytes"
	"testing"

	ct "asn1cgo.test/go/classtype"
)

func classTypeCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	yes := true
	_ = yes
	three := ct.Top2(3)
	one := ct.Top2(1)
	f200 := int64(200)
	g5 := ct.Top2(5)

	add(goMk("lone", "Lone", "<Lone>5</Lone>", ct.Lone(5),
		ct.DecodeLone, ct.DecodeUPERLone, (*ct.Lone).EncodeUPER))
	add(goMk("lone-1", "Lone", "<Lone>1</Lone>", ct.Lone(1),
		ct.DecodeLone, ct.DecodeUPERLone, (*ct.Lone).EncodeUPER))
	add(goMk("lonee", "LoneE", "<LoneE>5</LoneE>", ct.LoneE(5),
		ct.DecodeLoneE, ct.DecodeUPERLoneE, (*ct.LoneE).EncodeUPER))
	add(goMk("lonee-ext", "LoneE", "<LoneE>9</LoneE>", ct.LoneE(9),
		ct.DecodeLoneE, ct.DecodeUPERLoneE, (*ct.LoneE).EncodeUPER))
	add(goMk("lones", "LoneS", "<LoneS>abc</LoneS>", ct.LoneS("abc"),
		ct.DecodeLoneS, ct.DecodeUPERLoneS, (*ct.LoneS).EncodeUPER))

	add(goMk("seq", "Seq", "<Seq><m>2</m><n>5</n></Seq>", ct.Seq{M: 2, N: 5},
		ct.DecodeSeq, ct.DecodeUPERSeq, (*ct.Seq).EncodeUPER))
	add(goMk("seqe", "SeqE", "<SeqE><a>9</a><b>5</b><c>2</c></SeqE>", ct.SeqE{A: 9, B: 5, C: 2},
		ct.DecodeSeqE, ct.DecodeUPERSeqE, (*ct.SeqE).EncodeUPER))
	add(goMk("str", "Str", "<Str><s>ab</s><t>4</t></Str>", ct.Str{S: "ab", T: 4},
		ct.DecodeStr, ct.DecodeUPERStr, (*ct.Str).EncodeUPER))
	add(goMk("opt-none", "Opt", "<Opt><b>3</b></Opt>", ct.Opt{B: 3},
		ct.DecodeOpt, ct.DecodeUPEROpt, (*ct.Opt).EncodeUPER))
	add(goMk("opt-a", "Opt", "<Opt><a>1</a><b>4</b></Opt>", ct.Opt{A: &one, B: 4},
		ct.DecodeOpt, ct.DecodeUPEROpt, (*ct.Opt).EncodeUPER))
	add(goMk("opt-a3", "Opt", "<Opt><a>3</a><b>3</b></Opt>", ct.Opt{A: &three, B: ct.OptBDefault},
		ct.DecodeOpt, ct.DecodeUPEROpt, (*ct.Opt).EncodeUPER))
	add(goMk("cho-f", "Cho", "<Cho><f>200</f></Cho>", ct.Cho{Present: ct.ChoPrF, F: &f200},
		ct.DecodeCho, ct.DecodeUPERCho, (*ct.Cho).EncodeUPER))
	add(goMk("cho-g", "Cho", "<Cho><g>5</g></Cho>", ct.Cho{Present: ct.ChoPrG, G: &g5},
		ct.DecodeCho, ct.DecodeUPERCho, (*ct.Cho).EncodeUPER))
	add(goMk("softt", "SofT", "<SofT><Top2>1</Top2><Top2>5</Top2></SofT>", ct.SofT{1, 5},
		ct.DecodeSofT, ct.DecodeUPERSofT, (*ct.SofT).EncodeUPER))
	add(goMk("sofc", "SofC", "<SofC><INTEGER>0</INTEGER><INTEGER>200</INTEGER></SofC>", ct.SofC{0, 200},
		ct.DecodeSofC, ct.DecodeUPERSofC, (*ct.SofC).EncodeUPER))
	add(goMk("sofi", "SofI", "<SofI><INTEGER>1</INTEGER><INTEGER>5</INTEGER></SofI>", ct.SofI{1, 5},
		ct.DecodeSofI, ct.DecodeUPERSofI, (*ct.SofI).EncodeUPER))
	add(goMk("sett", "SetT", "<SetT><Top2>2</Top2><Top2>3</Top2></SetT>", ct.SetT{2, 3},
		ct.DecodeSetT, ct.DecodeUPERSetT, (*ct.SetT).EncodeUPER))
	add(goMk("sofs", "SofS", "<SofS><Top8>abc</Top8><Top8>de</Top8></SofS>", ct.SofS{"abc", "de"},
		ct.DecodeSofS, ct.DecodeUPERSofS, (*ct.SofS).EncodeUPER))
	add(goMk("loneen", "LoneEn", "<LoneEn><beta/></LoneEn>", ct.LoneEn(ct.LoneEnBeta),
		ct.DecodeLoneEn, ct.DecodeUPERLoneEn, (*ct.LoneEn).EncodeUPER))
	add(goMk("enumseq", "EnumSeq", "<EnumSeq><e><gamma/></e><l><alpha/><beta/></l></EnumSeq>",
		ct.EnumSeq{E: ct.TopEGamma, L: []ct.TopE{ct.TopEAlpha, ct.TopEBeta}},
		ct.DecodeEnumSeq, ct.DecodeUPEREnumSeq, (*ct.EnumSeq).EncodeUPER))
	add(goMk("bits", "BitsM", "<BitsM><a>1010</a><b>0102</b></BitsM>",
		ct.BitsM{A: ct.BitString{Bytes: []byte{0xa0}, BitsUnused: 4}, B: []byte{1, 2}},
		ct.DecodeBitsM, ct.DecodeUPERBitsM, (*ct.BitsM).EncodeUPER))
	return cs
}

func TestClassTypeRoundTrip(t *testing.T) {
	for _, c := range classTypeCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if err := c.dec(aper); err != nil {
			t.Errorf("%s: decode % x: %v", c.name, aper, err)
		}
		u, err := c.uper()
		if err != nil {
			t.Errorf("%s: EncodeUPER: %v", c.name, err)
			continue
		}
		if err := c.rt(u); err != nil {
			t.Errorf("%s: DecodeUPER % x: %v", c.name, u, err)
		}
	}
}

func TestClassTypeCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range classTypeCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if re, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, aper)
		}
		if xer, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oxer"); ok && bsXML(xer) != c.xer {
			t.Errorf("%s: C XER = %s, want %s", c.name, bsXML(xer), c.xer)
		}
		u, err := c.uper()
		if err != nil {
			continue
		}
		if ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-oper"); ok && !bytes.Equal(ref, u) {
			t.Errorf("%s: Go UPER % x != C UPER of the XER value % x", c.name, u, ref)
		}
	}
}

// The constraint of the class field type is the one of INTEGER (1..5) (X.681
// 14.3, X.691 10.5.7): the value 5 is 80 in UPER and in APER (3 bits), and
// (1..5, ...) 5 is 40 (the extension bit, 3 bits); Cho's alternative f
// (CL2.&id, the class's range 0..255) is one octet after the choice index.
func TestClassTypeWire(t *testing.T) {
	v := ct.Lone(5)
	if b, err := v.EncodeUPER(); err != nil || !bytes.Equal(b, []byte{0x80}) {
		t.Errorf("Lone 5 UPER = % x (%v), want 80", b, err)
	}
	if b, err := v.Encode(); err != nil || !bytes.Equal(b, []byte{0x80}) {
		t.Errorf("Lone 5 APER = % x (%v), want 80", b, err)
	}
	e := ct.LoneE(5)
	if b, err := e.EncodeUPER(); err != nil || !bytes.Equal(b, []byte{0x40}) {
		t.Errorf("LoneE 5 UPER = % x (%v), want 40", b, err)
	}
	f := int64(200)
	c := ct.Cho{Present: ct.ChoPrF, F: &f}
	if b, err := c.EncodeUPER(); err != nil || !bytes.Equal(b, []byte{0x64, 0x00}) {
		t.Errorf("Cho f 200 UPER = % x (%v), want 64 00", b, err)
	}
	// a value of 3 bits that is not in the range is not decoded
	if got, err := ct.DecodeUPERLone([]byte{0xa0}); err == nil {
		t.Errorf("Lone UPER a0 decoded: %v", *got)
	}
}

// A value out of range is refused in every place the type is used.
func TestClassTypeChecks(t *testing.T) {
	six, zero := ct.Top2(6), ct.Top2(0)
	big := int64(256)
	bad := map[string]func() ([]byte, error){
		"Lone 6": func() ([]byte, error) { v := ct.Lone(6); return v.Encode() },
		"Lone 0": func() ([]byte, error) { v := ct.Lone(0); return v.EncodeUPER() },
		"LoneS a": func() ([]byte, error) { v := ct.LoneS("a"); return v.Encode() },
		"Seq m 6": func() ([]byte, error) { v := ct.Seq{M: 6, N: 1}; return v.Encode() },
		"Seq n 6": func() ([]byte, error) { v := ct.Seq{M: 1, N: 6}; return v.EncodeUPER() },
		"SeqE b 6": func() ([]byte, error) { v := ct.SeqE{B: 6}; return v.Encode() },
		"Str s a": func() ([]byte, error) { v := ct.Str{S: "a", T: 3}; return v.Encode() },
		"Str t 5 (1..5)(2..4)": func() ([]byte, error) { v := ct.Str{S: "ab", T: 5}; return v.Encode() },
		"Opt a 6": func() ([]byte, error) { v := ct.Opt{A: &six, B: 3}; return v.Encode() },
		"Opt a 0": func() ([]byte, error) { v := ct.Opt{A: &zero, B: 3}; return v.EncodeUPER() },
		"Cho g 6": func() ([]byte, error) { v := ct.Cho{Present: ct.ChoPrG, G: &six}; return v.Encode() },
		"Cho f 256": func() ([]byte, error) { v := ct.Cho{Present: ct.ChoPrF, F: &big}; return v.Encode() },
		"SofT 6": func() ([]byte, error) { v := ct.SofT{1, 6}; return v.Encode() },
		"SofC 256": func() ([]byte, error) { v := ct.SofC{256}; return v.EncodeUPER() },
		"SofI 0": func() ([]byte, error) { v := ct.SofI{0}; return v.Encode() },
		"SetT 7": func() ([]byte, error) { v := ct.SetT{7}; return v.Encode() },
		"LoneEn 3": func() ([]byte, error) { v := ct.LoneEn(3); return v.Encode() },
		"SofS a": func() ([]byte, error) { v := ct.SofS{"a"}; return v.Encode() },
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
}

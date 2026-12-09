// An open type whose id is an alternative of a CHOICE that a dotted path names
// (tests/e2e/choiceid.asn, X.682 10.7-10.10): "@n.code" with n a CHOICE
// { code C.&id ({S}), o BOOLEAN }, in the holder, two levels down, from a
// referenced CHOICE, in a SET, with the open type in a nested SEQUENCE of the
// outermost type, and with an inline type of the class field. Copied into the
// generated module by tests/run-e2e.sh together with groupopen_test.go (the
// goCase helpers), seqof_test.go (siCase helpers), bits_test.go (bsXML),
// extmem_test.go (i64) and default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte. An id that does not select the
// value is refused; so is an open type with the other alternative chosen, the
// id being absent (X.682 10.18), with ErrIOCMismatch.
package e2e

import (
	"bytes"
	"errors"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	ci "asn1cgo.test/go/choiceid"
)

func ciN(id int) string { return "<n><code>" + goNum(id) + "</code></n>" }

const ciNo = "<n><o><true/></o></n>"

func choiceIdCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)

		b := ci.CiBefore{N: ci.CiBeforeN{Present: ci.CiBeforeNPrCode, Code: i64(code)}}
		goUnion(&b.Value, id)
		add(goMk(n("before-"), "CiBefore", "<CiBefore>"+ciN(id)+goVal("v", id)+"</CiBefore>",
			b, ci.DecodeCiBefore, ci.DecodeUPERCiBefore, (*ci.CiBefore).EncodeUPER))

		a := ci.CiAfter{N: ci.CiAfterN{Present: ci.CiAfterNPrCode, Code: i64(code)}}
		goUnion(&a.Value, id)
		add(goMk(n("after-"), "CiAfter", "<CiAfter>"+goVal("v", id)+ciN(id)+"</CiAfter>",
			a, ci.DecodeCiAfter, ci.DecodeUPERCiAfter, (*ci.CiAfter).EncodeUPER))

		// the open type optional: present with the id, absent with either alternative
		o := ci.CiOpt{N: ci.CiOptN{Present: ci.CiOptNPrCode, Code: i64(code)}, Value: &ci.CiOptValue{}}
		goUnion(o.Value, id)
		add(goMk(n("opt-"), "CiOpt", "<CiOpt>"+ciN(id)+goVal("v", id)+"</CiOpt>",
			o, ci.DecodeCiOpt, ci.DecodeUPERCiOpt, (*ci.CiOpt).EncodeUPER))
		add(goMk(n("opt-id-"), "CiOpt", "<CiOpt>"+ciN(id)+"</CiOpt>",
			ci.CiOpt{N: ci.CiOptN{Present: ci.CiOptNPrCode, Code: i64(code)}},
			ci.DecodeCiOpt, ci.DecodeUPERCiOpt, (*ci.CiOpt).EncodeUPER))
		ob := id == 1
		add(goMk(n("opt-o-"), "CiOpt", "<CiOpt>"+map[bool]string{true: ciNo, false: "<n><o><false/></o></n>"}[ob]+"</CiOpt>",
			ci.CiOpt{N: ci.CiOptN{Present: ci.CiOptNPrO, O: &ob}},
			ci.DecodeCiOpt, ci.DecodeUPERCiOpt, (*ci.CiOpt).EncodeUPER))

		// two levels down
		d := ci.CiDeep{A: ci.CiDeepA{Pad: true, B: ci.CiDeepAB{Present: ci.CiDeepABPrCode, Code: i64(code)}}}
		goUnion(&d.Value, id)
		add(goMk(n("deep-"), "CiDeep", "<CiDeep><a><pad><true/></pad><b><code>"+goNum(id)+"</code></b></a>"+goVal("v", id)+"</CiDeep>",
			d, ci.DecodeCiDeep, ci.DecodeUPERCiDeep, (*ci.CiDeep).EncodeUPER))

		// the CHOICE is a referenced type
		r := ci.CiRef{N: ci.CiSel{Present: ci.CiSelPrCode, Code: i64(code)}}
		goUnion(&r.Value, id)
		add(goMk(n("ref-"), "CiRef", "<CiRef>"+ciN(id)+goVal("v", id)+"</CiRef>",
			r, ci.DecodeCiRef, ci.DecodeUPERCiRef, (*ci.CiRef).EncodeUPER))

		// a SET: the open type before the id
		s := ci.CiSet{N: ci.CiSetN{Present: ci.CiSetNPrCode, Code: i64(code)}, Z: true}
		goUnion(&s.Value, id)
		add(goMk(n("set-"), "CiSet", "<CiSet>"+goVal("v", id)+ciN(id)+"<z><true/></z></CiSet>",
			s, ci.DecodeCiSet, ci.DecodeUPERCiSet, (*ci.CiSet).EncodeUPER))

		// the outermost type: the open type in a nested SEQUENCE
		ob1 := ci.CiOuterBefore{N: ci.CiOuterBeforeN{Present: ci.CiOuterBeforeNPrCode, Code: i64(code)}}
		goUnion(&ob1.Inner.Value, id)
		add(goMk(n("outerbefore-"), "CiOuterBefore", "<CiOuterBefore>"+ciN(id)+"<inner>"+goVal("val", id)+"</inner></CiOuterBefore>",
			ob1, ci.DecodeCiOuterBefore, ci.DecodeUPERCiOuterBefore, (*ci.CiOuterBefore).EncodeUPER))
		oa := ci.CiOuterAfter{N: ci.CiOuterAfterN{Present: ci.CiOuterAfterNPrCode, Code: i64(code)}}
		goUnion(&oa.Inner.Value, id)
		add(goMk(n("outerafter-"), "CiOuterAfter", "<CiOuterAfter><inner>"+goVal("val", id)+"</inner>"+ciN(id)+"</CiOuterAfter>",
			oa, ci.DecodeCiOuterAfter, ci.DecodeUPERCiOuterAfter, (*ci.CiOuterAfter).EncodeUPER))

		// a CHOICE of the class field alone
		add(goMk(n("alone-"), "CiAlone", "<CiAlone><code>"+goNum(id)+"</code></CiAlone>",
			ci.CiAlone{Present: ci.CiAlonePrCode, Code: i64(code)},
			ci.DecodeCiAlone, ci.DecodeUPERCiAlone, (*ci.CiAlone).EncodeUPER))

		// an inline type of the class field (ids 1 and 2 only)
		if id <= 2 {
			in := ci.CiInline{N: ci.CiInlineN{Present: ci.CiInlineNPrCode, Code: i64(code)}}
			goUnion(&in.Value, id)
			add(goMk(n("inline-"), "CiInline", "<CiInline>"+ciN(id)+goVal("v", id)+"</CiInline>",
				in, ci.DecodeCiInline, ci.DecodeUPERCiInline, (*ci.CiInline).EncodeUPER))
		}
	}
	return cs
}

// The alternatives that are fixed-type class fields of other declared types
// (an ENUMERATED, an inline ENUMERATED, an OCTET STRING, a SEQUENCE, a BIT
// STRING), also in a SEQUENCE OF element.
func choiceKindCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	prio := ci.CiPrioIgnore
	ie := int32(1)
	str := []byte{0x0A}
	bits := ci.BitString{Bytes: []byte{0xA0}, BitsUnused: 4}
	for _, k := range []struct {
		name, xer string
		v         ci.CiKinds
	}{
		{"id", "<id>1</id>", ci.CiKinds{Present: ci.CiKindsPrId, Id: i64(1)}},
		{"prio", "<prio><ignore/></prio>", ci.CiKinds{Present: ci.CiKindsPrPrio, Prio: &prio}},
		{"ie", "<ie><y/></ie>", ci.CiKinds{Present: ci.CiKindsPrIe, Ie: &ie}},
		{"str", "<str>0A</str>", ci.CiKinds{Present: ci.CiKindsPrStr, Str: &str}},
		{"sq", "<sq><a>5</a><b><true/></b></sq>", ci.CiKinds{Present: ci.CiKindsPrSq, Sq: &ci.CiSq{A: 5, B: true}}},
		{"bits", "<bits>1010</bits>", ci.CiKinds{Present: ci.CiKindsPrBits, Bits: &bits}},
		// the field is INTEGER (1..1) in the class: 1 is the only value (X.681 14.3)
		{"plain", "<plain>1</plain>", ci.CiKinds{Present: ci.CiKindsPrPlain, Plain: i64(1)}},
	} {
		add(goMk("kinds-"+k.name, "CiKinds", "<CiKinds>"+k.xer+"</CiKinds>",
			k.v, ci.DecodeCiKinds, ci.DecodeUPERCiKinds, (*ci.CiKinds).EncodeUPER))
	}
	add(goMk("kindsin-sq", "CiKindsIn", "<CiKindsIn><k><sq><a>5</a><b><true/></b></sq></k><l><id>1</id><x><false/></x></l></CiKindsIn>",
		ci.CiKindsIn{K: ci.CiKindsInK{Present: ci.CiKindsInKPrSq, Sq: &ci.CiSq{A: 5, B: true}},
			L: ci.CiKindsInL{{Present: ci.CiKindsInLMemberPrId, Id: i64(1)}, {Present: ci.CiKindsInLMemberPrX, X: new(bool)}}},
		ci.DecodeCiKindsIn, ci.DecodeUPERCiKindsIn, (*ci.CiKindsIn).EncodeUPER))
	add(goMk("kindsin-prio", "CiKindsIn", "<CiKindsIn><k><prio><ignore/></prio></k><l></l></CiKindsIn>",
		ci.CiKindsIn{K: ci.CiKindsInK{Present: ci.CiKindsInKPrPrio, Prio: &prio}},
		ci.DecodeCiKindsIn, ci.DecodeUPERCiKindsIn, (*ci.CiKindsIn).EncodeUPER))
	return cs
}

func allChoiceIdCases() []goCase { return append(choiceIdCases(), choiceKindCases()...) }

func TestChoiceIdRoundTrip(t *testing.T) {
	for _, c := range allChoiceIdCases() {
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

func TestChoiceIdCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range allChoiceIdCases() {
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
	}
}

// An id that does not select the value union is refused.
func TestChoiceIdChecks(t *testing.T) {
	bad := map[string]func() ([]byte, error){
		"before id 1 with INTEGER": func() ([]byte, error) {
			v := ci.CiBefore{N: ci.CiBeforeN{Present: ci.CiBeforeNPrCode, Code: i64(1)}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"after id 3 with BOOLEAN": func() ([]byte, error) {
			v := ci.CiAfter{N: ci.CiAfterN{Present: ci.CiAfterNPrCode, Code: i64(3)}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"deep id 2 with BOOLEAN": func() ([]byte, error) {
			v := ci.CiDeep{A: ci.CiDeepA{B: ci.CiDeepAB{Present: ci.CiDeepABPrCode, Code: i64(2)}}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"ref id 3 with INTEGER": func() ([]byte, error) {
			v := ci.CiRef{N: ci.CiSel{Present: ci.CiSelPrCode, Code: i64(3)}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"set id 1 with UTF8String": func() ([]byte, error) {
			v := ci.CiSet{N: ci.CiSetN{Present: ci.CiSetNPrCode, Code: i64(1)}}
			goUnion(&v.Value, 3)
			return v.Encode()
		},
		"outerbefore id 2 with BOOLEAN": func() ([]byte, error) {
			v := ci.CiOuterBefore{N: ci.CiOuterBeforeN{Present: ci.CiOuterBeforeNPrCode, Code: i64(2)}}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"outerafter id 1 with INTEGER": func() ([]byte, error) {
			v := ci.CiOuterAfter{N: ci.CiOuterAfterN{Present: ci.CiOuterAfterNPrCode, Code: i64(1)}}
			goUnion(&v.Inner.Value, 2)
			return v.Encode()
		},
		"inline id 1 with INTEGER": func() ([]byte, error) {
			v := ci.CiInline{N: ci.CiInlineN{Present: ci.CiInlineNPrCode, Code: i64(1)}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// the same in UPER
	v := ci.CiBefore{N: ci.CiBeforeN{Present: ci.CiBeforeNPrCode, Code: i64(1)}}
	goUnion(&v.Value, 2)
	if _, err := v.EncodeUPER(); err == nil {
		t.Error("before id 1 with INTEGER encoded in UPER")
	}
}

// The other alternative of the CHOICE is chosen, so the id is absent while the
// open type is present (X.682 10.18): the converter refuses the value with
// ErrIOCMismatch, in APER and in UPER.
func TestChoiceIdAbsentId(t *testing.T) {
	ob := true
	type enc interface {
		Encode() ([]byte, error)
		EncodeUPER() ([]byte, error)
	}
	a := ci.CiBefore{N: ci.CiBeforeN{Present: ci.CiBeforeNPrO, O: &ob}}
	goUnion(&a.Value, 1)
	b := ci.CiAfter{N: ci.CiAfterN{Present: ci.CiAfterNPrO, O: &ob}}
	goUnion(&b.Value, 1)
	c := ci.CiOpt{N: ci.CiOptN{Present: ci.CiOptNPrO, O: &ob}, Value: &ci.CiOptValue{}}
	goUnion(c.Value, 1)
	d := ci.CiDeep{A: ci.CiDeepA{B: ci.CiDeepAB{Present: ci.CiDeepABPrO, O: &ob}}}
	goUnion(&d.Value, 1)
	e := ci.CiRef{N: ci.CiSel{Present: ci.CiSelPrO, O: &ob}}
	goUnion(&e.Value, 1)
	f := ci.CiSet{N: ci.CiSetN{Present: ci.CiSetNPrO, O: &ob}}
	goUnion(&f.Value, 1)
	g := ci.CiOuterBefore{N: ci.CiOuterBeforeN{Present: ci.CiOuterBeforeNPrO, O: &ob}}
	goUnion(&g.Inner.Value, 1)
	h := ci.CiOuterAfter{N: ci.CiOuterAfterN{Present: ci.CiOuterAfterNPrO, O: &ob}}
	goUnion(&h.Inner.Value, 1)
	i := ci.CiInline{N: ci.CiInlineN{Present: ci.CiInlineNPrO, O: &ob}}
	goUnion(&i.Value, 1)
	for k, v := range []enc{&a, &b, &c, &d, &e, &f, &g, &h, &i} {
		if _, err := v.Encode(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: Encode: %v, want ErrIOCMismatch", k, err)
		}
		if _, err := v.EncodeUPER(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: EncodeUPER: %v, want ErrIOCMismatch", k, err)
		}
	}
}

// The id is an alternative of a CHOICE, as a component of a SEQUENCE it is
// restricted to the ids of the object set (X.682 10.3-10.6): an id that the set
// does not have is refused by Encode, a listed one is not.
func TestChoiceIdUnknown(t *testing.T) {
	ok := ci.CiWide{N: ci.CiWideN{Present: ci.CiWideNPrCode, Code: i64(1)}}
	goUnion(&ok.Value, 1)
	if _, err := ok.Encode(); err != nil {
		t.Errorf("id 1: %v", err)
	}
	v := ci.CiWide{N: ci.CiWideN{Present: ci.CiWideNPrCode, Code: i64(9)}}
	goUnion(&v.Value, 1)
	if _, err := v.Encode(); err == nil {
		t.Error("id 9, not in the object set, encoded")
	}
	if _, err := v.EncodeUPER(); err == nil {
		t.Error("id 9, not in the object set, encoded in UPER")
	}
}

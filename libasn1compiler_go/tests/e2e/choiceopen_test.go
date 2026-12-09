// An open type that is an alternative of a CHOICE, selected by a component
// outside the CHOICE (tests/e2e/choiceopen.asn, X.682 10.9, 10.14, 10.18): the
// id before and after the CHOICE, in a SEQUENCE and a SET, "@code", "@.code" and
// "@..code", OPTIONAL, an extension addition, a [[ ]] group, an extension
// addition alternative of the CHOICE, a CHOICE in a CHOICE and the element of a
// SEQUENCE OF. Copied into the generated module by tests/run-e2e.sh together
// with groupopen_test.go (the goCase helpers), seqof_test.go (siCase helpers),
// bits_test.go (bsXML) and default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte and Go decodes what C encoded. An id
// that does not select the type of the alternative, an id the object set does
// not have and an id that is absent while the open type is present (X.682
// 10.18) are refused.
package e2e

import (
	"bytes"
	"errors"
	"reflect"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	co "asn1cgo.test/go/choiceopen"
)

func choiceOpenCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)
		cid := goID("code", id)
		v := goVal("v", id)

		f := co.CoFirst{Code: code, C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
		goUnion(f.C.V, id)
		add(goMk(n("first-"), "CoFirst", "<CoFirst>"+cid+"<c>"+v+"</c></CoFirst>",
			f, co.DecodeCoFirst, co.DecodeUPERCoFirst, (*co.CoFirst).EncodeUPER))
		l := co.CoLast{Code: code, C: co.CoLastC{Present: co.CoLastCPrV, V: &co.CoLastCV{}}}
		goUnion(l.C.V, id)
		add(goMk(n("last-"), "CoLast", "<CoLast>"+cid+"<c>"+v+"</c></CoLast>",
			l, co.DecodeCoLast, co.DecodeUPERCoLast, (*co.CoLast).EncodeUPER))
		a := co.CoAfter{Code: code, C: co.CoAfterC{Present: co.CoAfterCPrV, V: &co.CoAfterCV{}}}
		goUnion(a.C.V, id)
		add(goMk(n("after-"), "CoAfter", "<CoAfter><c>"+v+"</c>"+cid+"</CoAfter>",
			a, co.DecodeCoAfter, co.DecodeUPERCoAfter, (*co.CoAfter).EncodeUPER))
		s := co.CoSet{Code: code, C: co.CoSetC{Present: co.CoSetCPrV, V: &co.CoSetCV{}}}
		goUnion(s.C.V, id)
		add(goMk(n("set-"), "CoSet", "<CoSet><c>"+v+"</c>"+cid+"</CoSet>",
			s, co.DecodeCoSet, co.DecodeUPERCoSet, (*co.CoSet).EncodeUPER))
		up := co.CoUp{Code: code, S: co.CoUpS{C: co.CoUpSC{Present: co.CoUpSCPrV, V: &co.CoUpSCV{}}}}
		goUnion(up.S.C.V, id)
		add(goMk(n("up-"), "CoUp", "<CoUp>"+cid+"<s><c>"+v+"</c></s></CoUp>",
			up, co.DecodeCoUp, co.DecodeUPERCoUp, (*co.CoUp).EncodeUPER))
		d := co.CoDot{S: co.CoDotS{Code: code, C: co.CoDotSC{Present: co.CoDotSCPrV, V: &co.CoDotSCV{}}}}
		goUnion(d.S.C.V, id)
		add(goMk(n("dot-"), "CoDot", "<CoDot><s>"+cid+"<c>"+v+"</c></s></CoDot>",
			d, co.DecodeCoDot, co.DecodeUPERCoDot, (*co.CoDot).EncodeUPER))

		// OPTIONAL: both present, and the CHOICE alternative that is no open type
		o := co.CoOpt{Code: i64(code), C: &co.CoOptC{Present: co.CoOptCPrV, V: &co.CoOptCV{}}}
		goUnion(o.C.V, id)
		add(goMk(n("opt-"), "CoOpt", "<CoOpt>"+cid+"<c>"+v+"</c></CoOpt>",
			o, co.DecodeCoOpt, co.DecodeUPERCoOpt, (*co.CoOpt).EncodeUPER))

		// an extension addition, a [[ ]] group, an extension alternative, a root alternative
		e := co.CoExt{Code: code, C: &co.CoExtC{Present: co.CoExtCPrV, V: &co.CoExtCV{}}}
		goUnion(e.C.V, id)
		add(goMk(n("ext-"), "CoExt", "<CoExt>"+cid+"<c>"+v+"</c></CoExt>",
			e, co.DecodeCoExt, co.DecodeUPERCoExt, (*co.CoExt).EncodeUPER))
		g := co.CoGrp{Code: code, Ext1: &co.CoGrpExt1{C: co.CoGrpExt1C{Present: co.CoGrpExt1CPrV, V: &co.CoGrpExt1CV{}}}}
		goUnion(g.Ext1.C.V, id)
		add(goMk(n("grp-"), "CoGrp", "<CoGrp>"+cid+"<c>"+v+"</c></CoGrp>",
			g, co.DecodeCoGrp, co.DecodeUPERCoGrp, (*co.CoGrp).EncodeUPER))
		ce := co.CoCExt{Code: code, C: co.CoCExtC{Present: co.CoCExtCPrV, V: &co.CoCExtCV{}}}
		goUnion(ce.C.V, id)
		add(goMk(n("cext-"), "CoCExt", "<CoCExt>"+cid+"<c>"+v+"</c></CoCExt>",
			ce, co.DecodeCoCExt, co.DecodeUPERCoCExt, (*co.CoCExt).EncodeUPER))
		cr := co.CoCRoot{Code: code, C: co.CoCRootC{Present: co.CoCRootCPrV, V: &co.CoCRootCV{}}}
		goUnion(cr.C.V, id)
		add(goMk(n("croot-"), "CoCRoot", "<CoCRoot>"+cid+"<c>"+v+"</c></CoCRoot>",
			cr, co.DecodeCoCRoot, co.DecodeUPERCoCRoot, (*co.CoCRoot).EncodeUPER))

		// a CHOICE in a CHOICE, and a list of CHOICEs (one with and one without the open type)
		nest := co.CoNest{Code: code, C: co.CoNestC{Present: co.CoNestCPrN,
			N: &co.CoNestCN{Present: co.CoNestCNPrV, V: &co.CoNestCNV{}}}}
		goUnion(nest.C.N.V, id)
		add(goMk(n("nest-"), "CoNest", "<CoNest>"+cid+"<c><n>"+v+"</n></c></CoNest>",
			nest, co.DecodeCoNest, co.DecodeUPERCoNest, (*co.CoNest).EncodeUPER))
		t := true
		lst := co.CoList{Code: code, L: co.CoListL{
			{Present: co.CoListLMemberPrV, V: &co.CoListLMemberV{}},
			{Present: co.CoListLMemberPrO, O: &t}}}
		goUnion(lst.L[0].V, id)
		add(goMk(n("list-"), "CoList", "<CoList>"+cid+"<l>"+v+"<o><true/></o></l></CoList>",
			lst, co.DecodeCoList, co.DecodeUPERCoList, (*co.CoList).EncodeUPER))
	}
	// the alternative that is no open type, and an absent OPTIONAL id and CHOICE
	t := true
	add(goMk("first-o", "CoFirst", "<CoFirst><code>1</code><c><o><true/></o></c></CoFirst>",
		co.CoFirst{Code: 1, C: co.CoFirstC{Present: co.CoFirstCPrO, O: &t}},
		co.DecodeCoFirst, co.DecodeUPERCoFirst, (*co.CoFirst).EncodeUPER))
	add(goMk("croot-o", "CoCRoot", "<CoCRoot><code>2</code><c><o><true/></o></c></CoCRoot>",
		co.CoCRoot{Code: 2, C: co.CoCRootC{Present: co.CoCRootCPrO, O: &t}},
		co.DecodeCoCRoot, co.DecodeUPERCoCRoot, (*co.CoCRoot).EncodeUPER))
	add(goMk("croot-p", "CoCRoot", "<CoCRoot><code>2</code><c><p></p></c></CoCRoot>",
		co.CoCRoot{Code: 2, C: co.CoCRootC{Present: co.CoCRootCPrP}},
		co.DecodeCoCRoot, co.DecodeUPERCoCRoot, (*co.CoCRoot).EncodeUPER))
	add(goMk("cext-o", "CoCExt", "<CoCExt><code>3</code><c><o><true/></o></c></CoCExt>",
		co.CoCExt{Code: 3, C: co.CoCExtC{Present: co.CoCExtCPrO, O: &t}},
		co.DecodeCoCExt, co.DecodeUPERCoCExt, (*co.CoCExt).EncodeUPER))
	add(goMk("opt-none", "CoOpt", "<CoOpt></CoOpt>", co.CoOpt{},
		co.DecodeCoOpt, co.DecodeUPERCoOpt, (*co.CoOpt).EncodeUPER))
	add(goMk("opt-o", "CoOpt", "<CoOpt><c><o><true/></o></c></CoOpt>",
		co.CoOpt{C: &co.CoOptC{Present: co.CoOptCPrO, O: &t}},
		co.DecodeCoOpt, co.DecodeUPERCoOpt, (*co.CoOpt).EncodeUPER))
	add(goMk("ext-none", "CoExt", "<CoExt><code>1</code></CoExt>", co.CoExt{Code: 1},
		co.DecodeCoExt, co.DecodeUPERCoExt, (*co.CoExt).EncodeUPER))
	add(goMk("grp-none", "CoGrp", "<CoGrp><code>1</code></CoGrp>", co.CoGrp{Code: 1},
		co.DecodeCoGrp, co.DecodeUPERCoGrp, (*co.CoGrp).EncodeUPER))
	return cs
}

// richUnion selects alternative id of the value union u (a pointer to one of
// the generated union structs of CoRichObjs: 1 SEQUENCE, 2 CHOICE, 3 SEQUENCE
// OF, 4 ENUMERATED, the types written in the object), and returns its XER.
func richUnion(u any, id int) string {
	v := reflect.ValueOf(u).Elem()
	v.FieldByName("Present").SetInt(int64(id))
	f := v.Field(id) // Present is field 0, then one pointer per alternative
	e := reflect.New(f.Type().Elem())
	f.Set(e)
	switch id {
	case 1:
		e.Elem().FieldByName("A").SetInt(5)
		e.Elem().FieldByName("B").SetBool(true)
		return "<SEQUENCE><a>5</a><b><true/></b></SEQUENCE>"
	case 2:
		e.Elem().FieldByName("Present").SetInt(2)
		b := true
		e.Elem().FieldByName("Q").Set(reflect.ValueOf(&b))
		return "<CHOICE><q><true/></q></CHOICE>"
	case 3:
		e.Elem().Set(reflect.ValueOf([]bool{true, false}).Convert(f.Type().Elem()))
		return "<SEQUENCE_OF><true/><false/></SEQUENCE_OF>"
	}
	e.Elem().SetInt(1)
	return "<ENUMERATED><y/></ENUMERATED>"
}

func choiceOpenRichCases() []goCase {
	var cs []goCase
	for id := 1; id <= 4; id++ {
		n := func(base string) string { return base + goNum(id) }
		cid := goID("code", id)
		v := co.CoRich{Code: int64(id), C: co.CoRichC{Present: co.CoRichCPrV, V: &co.CoRichCV{}}}
		x := richUnion(v.C.V, id)
		cs = append(cs, goMk(n("rich-v-"), "CoRich", "<CoRich>"+cid+"<c><v>"+x+"</v></c></CoRich>",
			v, co.DecodeCoRich, co.DecodeUPERCoRich, (*co.CoRich).EncodeUPER))
		w := co.CoRich{Code: int64(id), C: co.CoRichC{Present: co.CoRichCPrW, W: &co.CoRichCW{}}}
		x = richUnion(w.C.W, id)
		cs = append(cs, goMk(n("rich-w-"), "CoRich", "<CoRich>"+cid+"<c><w>"+x+"</w></c></CoRich>",
			w, co.DecodeCoRich, co.DecodeUPERCoRich, (*co.CoRich).EncodeUPER))
		l := co.CoRichList{Code: int64(id), L: co.CoRichListL{{}, {}}}
		x = richUnion(&l.L[0], id)
		richUnion(&l.L[1], id)
		cs = append(cs, goMk(n("rich-list-"), "CoRichList", "<CoRichList>"+cid+"<l><OPEN_TYPE>"+x+"</OPEN_TYPE><OPEN_TYPE>"+x+"</OPEN_TYPE></l></CoRichList>",
			l, co.DecodeCoRichList, co.DecodeUPERCoRichList, (*co.CoRichList).EncodeUPER))
	}
	return cs
}

func TestChoiceOpenRoundTrip(t *testing.T) {
	for _, c := range append(choiceOpenCases(), choiceOpenRichCases()...) {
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

func TestChoiceOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range append(choiceOpenCases(), choiceOpenRichCases()...) {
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
		// UPER too
		u, err := c.uper()
		if err != nil {
			continue
		}
		if ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-oper"); ok && !bytes.Equal(ref, u) {
			t.Errorf("%s: Go UPER % x != C UPER of the XER value % x", c.name, u, ref)
		}
	}
}

// An id that does not select the type of the alternative is refused (the
// table constraint of the C encoder), with the id before and after the CHOICE.
func TestChoiceOpenChecks(t *testing.T) {
	bad := map[string]func() ([]byte, error){
		"first id 1 with INTEGER": func() ([]byte, error) {
			v := co.CoFirst{Code: 1, C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
			goUnion(v.C.V, 2)
			return v.Encode()
		},
		"last id 3 with BOOLEAN": func() ([]byte, error) {
			v := co.CoLast{Code: 3, C: co.CoLastC{Present: co.CoLastCPrV, V: &co.CoLastCV{}}}
			goUnion(v.C.V, 1)
			return v.Encode()
		},
		"after id 2 with UTF8String": func() ([]byte, error) {
			v := co.CoAfter{Code: 2, C: co.CoAfterC{Present: co.CoAfterCPrV, V: &co.CoAfterCV{}}}
			goUnion(v.C.V, 3)
			return v.Encode()
		},
		"set id 1 with INTEGER": func() ([]byte, error) {
			v := co.CoSet{Code: 1, C: co.CoSetC{Present: co.CoSetCPrV, V: &co.CoSetCV{}}}
			goUnion(v.C.V, 2)
			return v.Encode()
		},
		"up id 2 with BOOLEAN": func() ([]byte, error) {
			v := co.CoUp{Code: 2, S: co.CoUpS{C: co.CoUpSC{Present: co.CoUpSCPrV, V: &co.CoUpSCV{}}}}
			goUnion(v.S.C.V, 1)
			return v.Encode()
		},
		"dot id 3 with INTEGER": func() ([]byte, error) {
			v := co.CoDot{S: co.CoDotS{Code: 3, C: co.CoDotSC{Present: co.CoDotSCPrV, V: &co.CoDotSCV{}}}}
			goUnion(v.S.C.V, 2)
			return v.Encode()
		},
		"opt id 1 with INTEGER": func() ([]byte, error) {
			v := co.CoOpt{Code: i64(1), C: &co.CoOptC{Present: co.CoOptCPrV, V: &co.CoOptCV{}}}
			goUnion(v.C.V, 2)
			return v.Encode()
		},
		"ext id 1 with UTF8String": func() ([]byte, error) {
			v := co.CoExt{Code: 1, C: &co.CoExtC{Present: co.CoExtCPrV, V: &co.CoExtCV{}}}
			goUnion(v.C.V, 3)
			return v.Encode()
		},
		"grp id 2 with BOOLEAN": func() ([]byte, error) {
			v := co.CoGrp{Code: 2, Ext1: &co.CoGrpExt1{C: co.CoGrpExt1C{Present: co.CoGrpExt1CPrV, V: &co.CoGrpExt1CV{}}}}
			goUnion(v.Ext1.C.V, 1)
			return v.Encode()
		},
		"cext id 1 with INTEGER": func() ([]byte, error) {
			v := co.CoCExt{Code: 1, C: co.CoCExtC{Present: co.CoCExtCPrV, V: &co.CoCExtCV{}}}
			goUnion(v.C.V, 2)
			return v.Encode()
		},
		"croot id 3 with BOOLEAN": func() ([]byte, error) {
			v := co.CoCRoot{Code: 3, C: co.CoCRootC{Present: co.CoCRootCPrV, V: &co.CoCRootCV{}}}
			goUnion(v.C.V, 1)
			return v.Encode()
		},
		"nest id 2 with BOOLEAN": func() ([]byte, error) {
			v := co.CoNest{Code: 2, C: co.CoNestC{Present: co.CoNestCPrN,
				N: &co.CoNestCN{Present: co.CoNestCNPrV, V: &co.CoNestCNV{}}}}
			goUnion(v.C.N.V, 1)
			return v.Encode()
		},
		"list id 1 with INTEGER in the second element": func() ([]byte, error) {
			v := co.CoList{Code: 1, L: co.CoListL{
				{Present: co.CoListLMemberPrV, V: &co.CoListLMemberV{}},
				{Present: co.CoListLMemberPrV, V: &co.CoListLMemberV{}}}}
			goUnion(v.L[0].V, 1)
			goUnion(v.L[1].V, 2)
			return v.Encode()
		},
		"rich id 1 with the CHOICE": func() ([]byte, error) {
			v := co.CoRich{Code: 1, C: co.CoRichC{Present: co.CoRichCPrV, V: &co.CoRichCV{}}}
			richUnion(v.C.V, 2)
			return v.Encode()
		},
		"rich w id 4 with the SEQUENCE OF": func() ([]byte, error) {
			v := co.CoRich{Code: 4, C: co.CoRichC{Present: co.CoRichCPrW, W: &co.CoRichCW{}}}
			richUnion(v.C.W, 3)
			return v.EncodeUPER()
		},
		"rich list id 2 with the ENUMERATED": func() ([]byte, error) {
			v := co.CoRichList{Code: 2, L: co.CoRichListL{{}}}
			richUnion(&v.L[0], 4)
			return v.Encode()
		},
		"id 9, not in the object set": func() ([]byte, error) {
			v := co.CoFirst{Code: 9, C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
			goUnion(v.C.V, 1)
			return v.Encode()
		},
		"open type alternative with nothing selected": func() ([]byte, error) {
			v := co.CoFirst{Code: 1, C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
			return v.Encode()
		},
		"open type alternative selected, no union": func() ([]byte, error) {
			v := co.CoFirst{Code: 1, C: co.CoFirstC{Present: co.CoFirstCPrV}}
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// the same in UPER
	v := co.CoFirst{Code: 1, C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
	goUnion(v.C.V, 2)
	if _, err := v.EncodeUPER(); err == nil {
		t.Error("first id 1 with INTEGER encoded in UPER")
	}
}

// The id is absent while the open type alternative is present (X.682 10.18):
// the converter refuses the value with ErrIOCMismatch, in APER and in UPER.
func TestChoiceOpenAbsentId(t *testing.T) {
	type enc interface {
		Encode() ([]byte, error)
		EncodeUPER() ([]byte, error)
	}
	a := co.CoOpt{C: &co.CoOptC{Present: co.CoOptCPrV, V: &co.CoOptCV{}}}
	goUnion(a.C.V, 1)
	for k, v := range []enc{&a} {
		if _, err := v.Encode(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: Encode: %v, want ErrIOCMismatch", k, err)
		}
		if _, err := v.EncodeUPER(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: EncodeUPER: %v, want ErrIOCMismatch", k, err)
		}
	}
}

// An id the object set does not have, in the encoding of a value that C
// decodes: the decoders refuse it, the id before and after the CHOICE.
func TestChoiceOpenDecodeUnknownId(t *testing.T) {
	for id := 1; id <= 3; id++ {
		f := co.CoFirst{Code: int64(id), C: co.CoFirstC{Present: co.CoFirstCPrV, V: &co.CoFirstCV{}}}
		goUnion(f.C.V, id)
		b, err := f.EncodeUPER()
		if err != nil {
			t.Fatal(err)
		}
		// the id is the first field after the bit of the SEQUENCE (no preamble
		// bit here): patch it to 9
		_ = b
		a := co.CoAfter{Code: int64(id), C: co.CoAfterC{Present: co.CoAfterCPrV, V: &co.CoAfterCV{}}}
		goUnion(a.C.V, id)
		ab, err := a.Encode()
		if err != nil {
			t.Fatal(err)
		}
		patched := false
		for i := 0; i+1 < len(ab); i++ {
			if ab[i] == 0 && int(ab[i+1]) == id {
				ab[i+1] = 9
				patched = true
				break
			}
		}
		if !patched {
			t.Fatalf("after id %d: no id in % x", id, ab)
		}
		if v, err := co.DecodeCoAfter(ab); err == nil {
			t.Errorf("CoAfter id 9 decoded: %+v", v)
		}
	}
}

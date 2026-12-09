// An open type whose id is reached through the CHOICE alternative that holds
// it (tests/e2e/choiceat.asn, X.682 10.10, 10.14): "@a.code", "@x.a.code",
// "@c.a.code" and "@..code". The id before and after the open type, a SET, an
// extension alternative, a CHOICE in a CHOICE and in a SEQUENCE, a list around
// the CHOICE and below it, an OPTIONAL id. Copied into the generated module by
// tests/run-e2e.sh together with groupopen_test.go (the goCase helpers),
// seqof_test.go (siCase helpers), bits_test.go (bsXML) and default_test.go (the
// C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte and Go decodes what C encoded (the
// id after the open type included). An id that does not select the value, an
// id the object set does not have and an id that is absent while the open type
// is present (X.682 10.18) are refused.
package e2e

import (
	"bytes"
	"errors"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	ca "asn1cgo.test/go/choiceat"
)

func caCode(id int) string { return goID("code", id) }

func choiceAtCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)
		val := goVal("v", id)
		el2xml := "<SEQUENCE>" + val + "</SEQUENCE><SEQUENCE>" + val + "</SEQUENCE>"

		// the open type below a SEQUENCE, and the same spelled "@..code"
		sub := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: code}}
		goUnion(&sub.A.S.Value, id)
		add(goMk(n("sub-"), "CaSub", "<CaSub><a>"+caCode(id)+"<s>"+val+"</s></a></CaSub>",
			sub, ca.DecodeCaSub, ca.DecodeUPERCaSub, (*ca.CaSub).EncodeUPER))
		dots := ca.CaSubDots{Present: ca.CaSubDotsPrA, A: &ca.CaSubDotsA{Code: code}}
		goUnion(&dots.A.S.Value, id)
		add(goMk(n("subdots-"), "CaSubDots", "<CaSubDots><a>"+caCode(id)+"<s>"+val+"</s></a></CaSubDots>",
			dots, ca.DecodeCaSubDots, ca.DecodeUPERCaSubDots, (*ca.CaSubDots).EncodeUPER))

		// the open type directly in the alternative
		d := ca.CaDirect{Present: ca.CaDirectPrA, A: &ca.CaDirectA{Code: code}}
		goUnion(&d.A.Value, id)
		add(goMk(n("direct-"), "CaDirect", "<CaDirect><a>"+caCode(id)+val+"</a></CaDirect>",
			d, ca.DecodeCaDirect, ca.DecodeUPERCaDirect, (*ca.CaDirect).EncodeUPER))

		// an extension alternative, a SET, deeper
		e := ca.CaExt{Present: ca.CaExtPrA, A: &ca.CaExtA{Code: code}}
		goUnion(&e.A.S.Value, id)
		add(goMk(n("ext-"), "CaExt", "<CaExt><a>"+caCode(id)+"<s>"+val+"</s></a></CaExt>",
			e, ca.DecodeCaExt, ca.DecodeUPERCaExt, (*ca.CaExt).EncodeUPER))
		s := ca.CaSet{Present: ca.CaSetPrA, A: &ca.CaSetA{Code: code}}
		goUnion(&s.A.S.Value, id)
		add(goMk(n("set-"), "CaSet", "<CaSet><a>"+caCode(id)+"<s>"+val+"</s></a></CaSet>",
			s, ca.DecodeCaSet, ca.DecodeUPERCaSet, (*ca.CaSet).EncodeUPER))
		dp := ca.CaDeep{Present: ca.CaDeepPrA, A: &ca.CaDeepA{Code: code}}
		goUnion(&dp.A.M.S.Value, id)
		add(goMk(n("deep-"), "CaDeep", "<CaDeep><a>"+caCode(id)+"<m><s>"+val+"</s></m></a></CaDeep>",
			dp, ca.DecodeCaDeep, ca.DecodeUPERCaDeep, (*ca.CaDeep).EncodeUPER))

		// a CHOICE in a CHOICE, in a SEQUENCE (both spellings)
		nest := ca.CaNest{Present: ca.CaNestPrX, X: &ca.CaNestX{Present: ca.CaNestXPrA,
			A: &ca.CaNestXA{Code: code}}}
		goUnion(&nest.X.A.S.Value, id)
		add(goMk(n("nest-"), "CaNest", "<CaNest><x><a>"+caCode(id)+"<s>"+val+"</s></a></x></CaNest>",
			nest, ca.DecodeCaNest, ca.DecodeUPERCaNest, (*ca.CaNest).EncodeUPER))
		sq := ca.CaSeq{N: true, C: ca.CaSeqC{Present: ca.CaSeqCPrA, A: &ca.CaSeqCA{Code: code}}}
		goUnion(&sq.C.A.S.Value, id)
		add(goMk(n("seq-"), "CaSeq", "<CaSeq><n><true/></n><c><a>"+caCode(id)+"<s>"+val+"</s></a></c></CaSeq>",
			sq, ca.DecodeCaSeq, ca.DecodeUPERCaSeq, (*ca.CaSeq).EncodeUPER))
		sqd := ca.CaSeqDots{N: true, C: ca.CaSeqDotsC{Present: ca.CaSeqDotsCPrA, A: &ca.CaSeqDotsCA{Code: code}}}
		goUnion(&sqd.C.A.S.Value, id)
		add(goMk(n("seqdots-"), "CaSeqDots", "<CaSeqDots><n><true/></n><c><a>"+caCode(id)+"<s>"+val+"</s></a></c></CaSeqDots>",
			sqd, ca.DecodeCaSeqDots, ca.DecodeUPERCaSeqDots, (*ca.CaSeqDots).EncodeUPER))

		// the id in a [[ ]] group of the alternative, in both spellings
		gr := ca.CaGrp{Present: ca.CaGrpPrA, A: &ca.CaGrpA{Ext1: &ca.CaGrpAExt1{Code: code}}}
		goUnion(&gr.A.S.Value, id)
		add(goMk(n("grp-"), "CaGrp", "<CaGrp><a><s>"+val+"</s>"+caCode(id)+"</a></CaGrp>",
			gr, ca.DecodeCaGrp, ca.DecodeUPERCaGrp, (*ca.CaGrp).EncodeUPER))
		grd := ca.CaGrpDots{Present: ca.CaGrpDotsPrA, A: &ca.CaGrpDotsA{Ext1: &ca.CaGrpDotsAExt1{Code: code}}}
		goUnion(&grd.A.S.Value, id)
		add(goMk(n("grpdots-"), "CaGrpDots", "<CaGrpDots><a><s>"+val+"</s>"+caCode(id)+"</a></CaGrpDots>",
			grd, ca.DecodeCaGrpDots, ca.DecodeUPERCaGrpDots, (*ca.CaGrpDots).EncodeUPER))

		// a list of the CHOICE (the id of each element), a list in the alternative
		el := ca.CaElem{Present: ca.CaElemPrA, A: &ca.CaElemA{Code: code}}
		goUnion(&el.A.S.Value, id)
		el2 := ca.CaElem{Present: ca.CaElemPrB}
		l := ca.CaList{el, el2, el}
		add(goMk(n("list-"), "CaList", "<CaList><a>"+caCode(id)+"<s>"+val+"</s></a><b></b><a>"+caCode(id)+"<s>"+val+"</s></a></CaList>",
			l, ca.DecodeCaList, ca.DecodeUPERCaList, (*ca.CaList).EncodeUPER))
		il := ca.CaInList{Present: ca.CaInListPrA, A: &ca.CaInListA{Code: code,
			L: ca.CaInListAL{{}, {}}}}
		goUnion(&il.A.L[0].Value, id)
		goUnion(&il.A.L[1].Value, id)
		add(goMk(n("inlist-"), "CaInList", "<CaInList><a>"+caCode(id)+"<l>"+el2xml+"</l></a></CaInList>",
			il, ca.DecodeCaInList, ca.DecodeUPERCaInList, (*ca.CaInList).EncodeUPER))

		// the id after the open type
		lt := ca.CaLate{Present: ca.CaLatePrA, A: &ca.CaLateA{Code: code}}
		goUnion(&lt.A.S.Value, id)
		add(goMk(n("late-"), "CaLate", "<CaLate><a><s>"+val+"</s>"+caCode(id)+"</a></CaLate>",
			lt, ca.DecodeCaLate, ca.DecodeUPERCaLate, (*ca.CaLate).EncodeUPER))
		ls := ca.CaLateSet{Present: ca.CaLateSetPrA, A: &ca.CaLateSetA{Code: code}}
		goUnion(&ls.A.S.Value, id)
		add(goMk(n("lateset-"), "CaLateSet", "<CaLateSet><a><s>"+val+"</s>"+caCode(id)+"</a></CaLateSet>",
			ls, ca.DecodeCaLateSet, ca.DecodeUPERCaLateSet, (*ca.CaLateSet).EncodeUPER))
		le := ca.CaLateExt{Present: ca.CaLateExtPrA, A: &ca.CaLateExtA{Code: code}}
		goUnion(&le.A.S.Value, id)
		add(goMk(n("lateext-"), "CaLateExt", "<CaLateExt><a><s>"+val+"</s>"+caCode(id)+"</a></CaLateExt>",
			le, ca.DecodeCaLateExt, ca.DecodeUPERCaLateExt, (*ca.CaLateExt).EncodeUPER))

		// an OPTIONAL id with the open type present, in both spellings
		o := ca.CaOpt{Present: ca.CaOptPrA, A: &ca.CaOptA{Code: i64(code),
			S: ca.CaOptAS{Value: &ca.CaOptASValue{}}}}
		goUnion(o.A.S.Value, id)
		add(goMk(n("opt-"), "CaOpt", "<CaOpt><a>"+caCode(id)+"<s>"+val+"</s></a></CaOpt>",
			o, ca.DecodeCaOpt, ca.DecodeUPERCaOpt, (*ca.CaOpt).EncodeUPER))
		od := ca.CaOptDots{Present: ca.CaOptDotsPrA, A: &ca.CaOptDotsA{Code: i64(code),
			S: ca.CaOptDotsAS{Value: &ca.CaOptDotsASValue{}}}}
		goUnion(od.A.S.Value, id)
		add(goMk(n("optdots-"), "CaOptDots", "<CaOptDots><a>"+caCode(id)+"<s>"+val+"</s></a></CaOptDots>",
			od, ca.DecodeCaOptDots, ca.DecodeUPERCaOptDots, (*ca.CaOptDots).EncodeUPER))
		// the id alone, and neither of them
		add(goMk(n("opt-id-"), "CaOpt", "<CaOpt><a>"+caCode(id)+"<s></s></a></CaOpt>",
			ca.CaOpt{Present: ca.CaOptPrA, A: &ca.CaOptA{Code: i64(code)}},
			ca.DecodeCaOpt, ca.DecodeUPERCaOpt, (*ca.CaOpt).EncodeUPER))
		ol := ca.CaOptLate{Present: ca.CaOptLatePrA, A: &ca.CaOptLateA{Code: i64(code)}}
		goUnion(&ol.A.S.Value, id)
		add(goMk(n("optlate-"), "CaOptLate", "<CaOptLate><a><s>"+val+"</s>"+caCode(id)+"</a></CaOptLate>",
			ol, ca.DecodeCaOptLate, ca.DecodeUPERCaOptLate, (*ca.CaOptLate).EncodeUPER))
		odl := ca.CaOptDotsLate{Present: ca.CaOptDotsLatePrA, A: &ca.CaOptDotsLateA{Code: i64(code)}}
		goUnion(&odl.A.S.Value, id)
		add(goMk(n("optdotslate-"), "CaOptDotsLate", "<CaOptDotsLate><a><s>"+val+"</s>"+caCode(id)+"</a></CaOptDotsLate>",
			odl, ca.DecodeCaOptDotsLate, ca.DecodeUPERCaOptDotsLate, (*ca.CaOptDotsLate).EncodeUPER))
		os := ca.CaOptSeq{C: ca.CaOptSeqC{Present: ca.CaOptSeqCPrA, A: &ca.CaOptSeqCA{Code: i64(code)}}}
		goUnion(&os.C.A.S.Value, id)
		add(goMk(n("optseq-"), "CaOptSeq", "<CaOptSeq><c><a>"+caCode(id)+"<s>"+val+"</s></a></c></CaOptSeq>",
			os, ca.DecodeCaOptSeq, ca.DecodeUPERCaOptSeq, (*ca.CaOptSeq).EncodeUPER))
		on := ca.CaOptNest{Present: ca.CaOptNestPrX, X: &ca.CaOptNestX{Present: ca.CaOptNestXPrA,
			A: &ca.CaOptNestXA{Code: i64(code)}}}
		goUnion(&on.X.A.S.Value, id)
		add(goMk(n("optnest-"), "CaOptNest", "<CaOptNest><x><a>"+caCode(id)+"<s>"+val+"</s></a></x></CaOptNest>",
			on, ca.DecodeCaOptNest, ca.DecodeUPERCaOptNest, (*ca.CaOptNest).EncodeUPER))
		ox := ca.CaOptList{Present: ca.CaOptListPrA, A: &ca.CaOptListA{Code: i64(code),
			L: ca.CaOptListAL{{}, {}}}}
		goUnion(&ox.A.L[0].Value, id)
		goUnion(&ox.A.L[1].Value, id)
		add(goMk(n("optlist-"), "CaOptList", "<CaOptList><a>"+caCode(id)+"<l>"+el2xml+"</l></a></CaOptList>",
			ox, ca.DecodeCaOptList, ca.DecodeUPERCaOptList, (*ca.CaOptList).EncodeUPER))
	}
	// the alternatives that carry neither an id nor an open type, and an
	// OPTIONAL id and open type that are both absent
	add(goMk("b", "CaSub", "<CaSub><b></b></CaSub>", ca.CaSub{Present: ca.CaSubPrB},
		ca.DecodeCaSub, ca.DecodeUPERCaSub, (*ca.CaSub).EncodeUPER))
	add(goMk("ext-b", "CaExt", "<CaExt><b></b></CaExt>", ca.CaExt{Present: ca.CaExtPrB},
		ca.DecodeCaExt, ca.DecodeUPERCaExt, (*ca.CaExt).EncodeUPER))
	add(goMk("nest-y", "CaNest", "<CaNest><y></y></CaNest>", ca.CaNest{Present: ca.CaNestPrY},
		ca.DecodeCaNest, ca.DecodeUPERCaNest, (*ca.CaNest).EncodeUPER))
	add(goMk("nest-xb", "CaNest", "<CaNest><x><b></b></x></CaNest>",
		ca.CaNest{Present: ca.CaNestPrX, X: &ca.CaNestX{Present: ca.CaNestXPrB}},
		ca.DecodeCaNest, ca.DecodeUPERCaNest, (*ca.CaNest).EncodeUPER))
	add(goMk("seq-b", "CaSeq", "<CaSeq><n><false/></n><c><b></b></c></CaSeq>",
		ca.CaSeq{C: ca.CaSeqC{Present: ca.CaSeqCPrB}},
		ca.DecodeCaSeq, ca.DecodeUPERCaSeq, (*ca.CaSeq).EncodeUPER))
	add(goMk("opt-none", "CaOpt", "<CaOpt><a><s></s></a></CaOpt>",
		ca.CaOpt{Present: ca.CaOptPrA, A: &ca.CaOptA{}},
		ca.DecodeCaOpt, ca.DecodeUPERCaOpt, (*ca.CaOpt).EncodeUPER))
	add(goMk("opt-b", "CaOpt", "<CaOpt><b></b></CaOpt>", ca.CaOpt{Present: ca.CaOptPrB},
		ca.DecodeCaOpt, ca.DecodeUPERCaOpt, (*ca.CaOpt).EncodeUPER))
	return cs
}

func TestChoiceAtRoundTrip(t *testing.T) {
	for _, c := range choiceAtCases() {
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

func TestChoiceAtCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range choiceAtCases() {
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

// The spelling "@a.code" and "@..code" are one constraint: the same value in
// the structurally same Go types has the same encoding.
func TestChoiceAtSpellingsAgree(t *testing.T) {
	for id := 1; id <= 3; id++ {
		a := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: int64(id)}}
		goUnion(&a.A.S.Value, id)
		b := ca.CaSubDots{Present: ca.CaSubDotsPrA, A: &ca.CaSubDotsA{Code: int64(id)}}
		goUnion(&b.A.S.Value, id)
		ea, err1 := a.Encode()
		eb, err2 := b.Encode()
		if err1 != nil || err2 != nil || !bytes.Equal(ea, eb) {
			t.Errorf("id %d: % x (%v) != % x (%v)", id, ea, err1, eb, err2)
		}
		// the id in a [[ ]] group of the alternative
		ga := ca.CaGrp{Present: ca.CaGrpPrA, A: &ca.CaGrpA{Ext1: &ca.CaGrpAExt1{Code: int64(id)}}}
		goUnion(&ga.A.S.Value, id)
		gb := ca.CaGrpDots{Present: ca.CaGrpDotsPrA, A: &ca.CaGrpDotsA{Ext1: &ca.CaGrpDotsAExt1{Code: int64(id)}}}
		goUnion(&gb.A.S.Value, id)
		ea, err1 = ga.Encode()
		eb, err2 = gb.Encode()
		if err1 != nil || err2 != nil || !bytes.Equal(ea, eb) {
			t.Errorf("group id %d: % x (%v) != % x (%v)", id, ea, err1, eb, err2)
		}
	}
}

// An id that does not select the value union is refused (the table
// constraint of the C encoder), in the id before and after the open type.
func TestChoiceAtChecks(t *testing.T) {
	bad := map[string]func() ([]byte, error){
		"sub id 1 with INTEGER": func() ([]byte, error) {
			v := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: 1}}
			goUnion(&v.A.S.Value, 2)
			return v.Encode()
		},
		"subdots id 3 with BOOLEAN": func() ([]byte, error) {
			v := ca.CaSubDots{Present: ca.CaSubDotsPrA, A: &ca.CaSubDotsA{Code: 3}}
			goUnion(&v.A.S.Value, 1)
			return v.Encode()
		},
		"direct id 2 with UTF8String": func() ([]byte, error) {
			v := ca.CaDirect{Present: ca.CaDirectPrA, A: &ca.CaDirectA{Code: 2}}
			goUnion(&v.A.Value, 3)
			return v.Encode()
		},
		"ext id 1 with INTEGER": func() ([]byte, error) {
			v := ca.CaExt{Present: ca.CaExtPrA, A: &ca.CaExtA{Code: 1}}
			goUnion(&v.A.S.Value, 2)
			return v.Encode()
		},
		"set id 1 with INTEGER": func() ([]byte, error) {
			v := ca.CaSet{Present: ca.CaSetPrA, A: &ca.CaSetA{Code: 1}}
			goUnion(&v.A.S.Value, 2)
			return v.Encode()
		},
		"deep id 2 with BOOLEAN": func() ([]byte, error) {
			v := ca.CaDeep{Present: ca.CaDeepPrA, A: &ca.CaDeepA{Code: 2}}
			goUnion(&v.A.M.S.Value, 1)
			return v.Encode()
		},
		"nest id 3 with BOOLEAN": func() ([]byte, error) {
			v := ca.CaNest{Present: ca.CaNestPrX, X: &ca.CaNestX{Present: ca.CaNestXPrA, A: &ca.CaNestXA{Code: 3}}}
			goUnion(&v.X.A.S.Value, 1)
			return v.Encode()
		},
		"seq id 1 with UTF8String": func() ([]byte, error) {
			v := ca.CaSeq{C: ca.CaSeqC{Present: ca.CaSeqCPrA, A: &ca.CaSeqCA{Code: 1}}}
			goUnion(&v.C.A.S.Value, 3)
			return v.Encode()
		},
		"late id 2 with BOOLEAN": func() ([]byte, error) {
			v := ca.CaLate{Present: ca.CaLatePrA, A: &ca.CaLateA{Code: 2}}
			goUnion(&v.A.S.Value, 1)
			return v.Encode()
		},
		"lateext id 3 with INTEGER": func() ([]byte, error) {
			v := ca.CaLateExt{Present: ca.CaLateExtPrA, A: &ca.CaLateExtA{Code: 3}}
			goUnion(&v.A.S.Value, 2)
			return v.Encode()
		},
		"list id 1 with INTEGER in the second element": func() ([]byte, error) {
			ok := ca.CaElem{Present: ca.CaElemPrA, A: &ca.CaElemA{Code: 1}}
			goUnion(&ok.A.S.Value, 1)
			bad := ca.CaElem{Present: ca.CaElemPrA, A: &ca.CaElemA{Code: 1}}
			goUnion(&bad.A.S.Value, 2)
			v := ca.CaList{ok, bad}
			return v.Encode()
		},
		"inlist id 1 with INTEGER in the second element": func() ([]byte, error) {
			v := ca.CaInList{Present: ca.CaInListPrA, A: &ca.CaInListA{Code: 1, L: ca.CaInListAL{{}, {}}}}
			goUnion(&v.A.L[0].Value, 1)
			goUnion(&v.A.L[1].Value, 2)
			return v.Encode()
		},
		"opt id 1 with INTEGER": func() ([]byte, error) {
			v := ca.CaOpt{Present: ca.CaOptPrA, A: &ca.CaOptA{Code: i64(1), S: ca.CaOptAS{Value: &ca.CaOptASValue{}}}}
			goUnion(v.A.S.Value, 2)
			return v.Encode()
		},
		"optlate id 2 with BOOLEAN": func() ([]byte, error) {
			v := ca.CaOptLate{Present: ca.CaOptLatePrA, A: &ca.CaOptLateA{Code: i64(2)}}
			goUnion(&v.A.S.Value, 1)
			return v.Encode()
		},
		"id 9, not in the object set": func() ([]byte, error) {
			v := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: 9}}
			goUnion(&v.A.S.Value, 1)
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// the same in UPER
	v := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: 1}}
	goUnion(&v.A.S.Value, 2)
	if _, err := v.EncodeUPER(); err == nil {
		t.Error("sub id 1 with INTEGER encoded in UPER")
	}
}

// The id is absent while the open type is present (X.682 10.18): the converter
// of the CHOICE refuses the value with ErrIOCMismatch, in APER and in UPER, for
// every spelling and nesting.
func TestChoiceAtAbsentId(t *testing.T) {
	type enc interface {
		Encode() ([]byte, error)
		EncodeUPER() ([]byte, error)
	}
	a := ca.CaOpt{Present: ca.CaOptPrA, A: &ca.CaOptA{S: ca.CaOptAS{Value: &ca.CaOptASValue{}}}}
	goUnion(a.A.S.Value, 1)
	b := ca.CaOptDots{Present: ca.CaOptDotsPrA, A: &ca.CaOptDotsA{S: ca.CaOptDotsAS{Value: &ca.CaOptDotsASValue{}}}}
	goUnion(b.A.S.Value, 1)
	c := ca.CaOptLate{Present: ca.CaOptLatePrA, A: &ca.CaOptLateA{}}
	goUnion(&c.A.S.Value, 1)
	d := ca.CaOptDotsLate{Present: ca.CaOptDotsLatePrA, A: &ca.CaOptDotsLateA{}}
	goUnion(&d.A.S.Value, 1)
	e := ca.CaOptSeq{C: ca.CaOptSeqC{Present: ca.CaOptSeqCPrA, A: &ca.CaOptSeqCA{}}}
	goUnion(&e.C.A.S.Value, 1)
	f := ca.CaOptNest{Present: ca.CaOptNestPrX, X: &ca.CaOptNestX{Present: ca.CaOptNestXPrA, A: &ca.CaOptNestXA{}}}
	goUnion(&f.X.A.S.Value, 1)
	g := ca.CaOptList{Present: ca.CaOptListPrA, A: &ca.CaOptListA{L: ca.CaOptListAL{{}}}}
	goUnion(&g.A.L[0].Value, 1)
	for k, v := range []enc{&a, &b, &c, &d, &e, &f, &g} {
		if _, err := v.Encode(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: Encode: %v, want ErrIOCMismatch", k, err)
		}
		if _, err := v.EncodeUPER(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: EncodeUPER: %v, want ErrIOCMismatch", k, err)
		}
	}
}

// An id the object set does not have, in the encoding of a value that C decodes
// while the id follows the open type or precedes it: the decoders refuse it.
func TestChoiceAtDecodeUnknownId(t *testing.T) {
	patch := func(b []byte, id int) bool {
		for i := 0; i+1 < len(b); i++ {
			if b[i] == 0 && int(b[i+1]) == id {
				b[i+1] = 9
				return true
			}
		}
		return false
	}
	for id := 1; id <= 3; id++ {
		l := ca.CaLate{Present: ca.CaLatePrA, A: &ca.CaLateA{Code: int64(id)}}
		goUnion(&l.A.S.Value, id)
		b, err := l.Encode()
		if err != nil {
			t.Fatal(err)
		}
		if !patch(b, id) {
			t.Fatalf("late id %d: no id in % x", id, b)
		}
		if v, err := ca.DecodeCaLate(b); err == nil {
			t.Errorf("CaLate id 9 decoded: %+v", v)
		}
		s := ca.CaSub{Present: ca.CaSubPrA, A: &ca.CaSubA{Code: int64(id)}}
		goUnion(&s.A.S.Value, id)
		b, err = s.Encode()
		if err != nil {
			t.Fatal(err)
		}
		if !patch(b, id) {
			t.Fatalf("sub id %d: no id in % x", id, b)
		}
		if v, err := ca.DecodeCaSub(b); err == nil {
			t.Errorf("CaSub id 9 decoded: %+v", v)
		}
	}
}

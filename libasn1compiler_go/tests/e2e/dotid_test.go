// An open type whose id is named by a dotted path (tests/e2e/dotid.asn,
// X.682 10.7-10.10). Copied into the generated module by tests/run-e2e.sh
// together with groupopen_test.go (the goCase helpers), seqof_test.go (siCase
// helpers), bits_test.go (bsXML) and default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte. An id that does not select the
// value is refused.
package e2e

import (
	"bytes"
	"testing"

	dp "asn1cgo.test/go/dotid"
)

func dtN(tag string, id int, pad bool) string {
	s := "<" + tag + ">"
	if pad {
		s += "<pad><true/></pad>"
	}
	return s + "<code>" + goNum(id) + "</code></" + tag + ">"
}

func dotIdCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)

		// the id in a SEQUENCE member before the open type, and after it
		b := dp.DBefore{N: dp.DBeforeN{Pad: true, Code: code}}
		goUnion(&b.Value, id)
		add(goMk(n("before-"), "DBefore", "<DBefore>"+dtN("n", id, true)+goVal("v", id)+"</DBefore>",
			b, dp.DecodeDBefore, dp.DecodeUPERDBefore, (*dp.DBefore).EncodeUPER))
		a := dp.DAfter{N: dp.DAfterN{Code: code, Pad: true}}
		goUnion(&a.Value, id)
		add(goMk(n("after-"), "DAfter", "<DAfter>"+goVal("v", id)+"<n><code>"+goNum(id)+"</code><pad><true/></pad></n></DAfter>",
			a, dp.DecodeDAfter, dp.DecodeUPERDAfter, (*dp.DAfter).EncodeUPER))

		// optional members: both present, the id only, neither
		o := dp.DOpt{A: true, N: &dp.DOptN{Code: code}, Value: &dp.DOptValue{}}
		goUnion(o.Value, id)
		add(goMk(n("opt-"), "DOpt", "<DOpt>"+goA()+dtN("n", id, false)+goVal("v", id)+"</DOpt>",
			o, dp.DecodeDOpt, dp.DecodeUPERDOpt, (*dp.DOpt).EncodeUPER))
		add(goMk(n("opt-id-"), "DOpt", "<DOpt>"+goA()+dtN("n", id, false)+"</DOpt>",
			dp.DOpt{A: true, N: &dp.DOptN{Code: code}}, dp.DecodeDOpt, dp.DecodeUPERDOpt, (*dp.DOpt).EncodeUPER))
		add(goMk(n("opt-none-"), "DOpt", "<DOpt>"+goA()+"</DOpt>",
			dp.DOpt{A: true}, dp.DecodeDOpt, dp.DecodeUPERDOpt, (*dp.DOpt).EncodeUPER))

		// a SET with a SET member
		s := dp.DSetBefore{N: dp.DSetBeforeN{Pad: true, Code: code}, Z: true}
		goUnion(&s.Value, id)
		add(goMk(n("setbefore-"), "DSetBefore", "<DSetBefore>"+goVal("v", id)+dtN("n", id, true)+"<z><true/></z></DSetBefore>",
			s, dp.DecodeDSetBefore, dp.DecodeUPERDSetBefore, (*dp.DSetBefore).EncodeUPER))

		// the id in the alternative of a CHOICE
		c := dp.DChoice{Sel: dp.DChoiceSel{Present: dp.DChoiceSelPrX, X: &dp.DChoiceSelX{Code: code}},
			Value: &dp.DChoiceValue{}, Z: true}
		goUnion(c.Value, id)
		add(goMk(n("choice-"), "DChoice", "<DChoice><sel><x><code>"+goNum(id)+"</code></x></sel>"+goVal("v", id)+"<z><true/></z></DChoice>",
			c, dp.DecodeDChoice, dp.DecodeUPERDChoice, (*dp.DChoice).EncodeUPER))
		add(goMk(n("choice-y-"), "DChoice", "<DChoice><sel><y></y></sel><z><true/></z></DChoice>",
			dp.DChoice{Sel: dp.DChoiceSel{Present: dp.DChoiceSelPrY}, Z: true},
			dp.DecodeDChoice, dp.DecodeUPERDChoice, (*dp.DChoice).EncodeUPER))

		// two levels down
		d := dp.DDeep{A: dp.DDeepA{B: dp.DDeepAB{Code: code}}}
		goUnion(&d.Value, id)
		add(goMk(n("deep-"), "DDeep", "<DDeep><a><b><code>"+goNum(id)+"</code></b></a>"+goVal("v", id)+"</DDeep>",
			d, dp.DecodeDDeep, dp.DecodeUPERDDeep, (*dp.DDeep).EncodeUPER))

		// members of a referenced SEQUENCE and CHOICE
		r := dp.DRef{N: dp.DtRefN{Pad: true, Code: code}}
		goUnion(&r.Value, id)
		add(goMk(n("ref-"), "DRef", "<DRef>"+dtN("n", id, true)+goVal("v", id)+"</DRef>",
			r, dp.DecodeDRef, dp.DecodeUPERDRef, (*dp.DRef).EncodeUPER))
		rc := dp.DRefChoice{Value: &dp.DRefChoiceValue{},
			N: dp.DtRefCh{Present: dp.DtRefChPrX, X: &dp.DtRefN{Pad: true, Code: code}}}
		goUnion(rc.Value, id)
		add(goMk(n("refch-"), "DRefChoice", "<DRefChoice>"+goVal("v", id)+"<n><x><pad><true/></pad><code>"+goNum(id)+"</code></x></n></DRefChoice>",
			rc, dp.DecodeDRefChoice, dp.DecodeUPERDRefChoice, (*dp.DRefChoice).EncodeUPER))

		// the "." form
		in := dp.DInner{Top: true, H: dp.DInnerH{N: dp.DInnerHN{Code: code}}}
		goUnion(&in.H.Value, id)
		add(goMk(n("inner-"), "DInner", "<DInner><top><true/></top><h><n><code>"+goNum(id)+"</code></n>"+goVal("v", id)+"</h></DInner>",
			in, dp.DecodeDInner, dp.DecodeUPERDInner, (*dp.DInner).EncodeUPER))

		// the groups of an extension addition
		gs := dp.DGSame{A: true, Ext1: &dp.DGSameExt1{N: dp.DGSameExt1N{Code: code}}}
		goUnion(&gs.Ext1.Value, id)
		add(goMk(n("gsame-"), "DGSame", "<DGSame>"+goA()+"<n><code>"+goNum(id)+"</code></n>"+goVal("v", id)+"</DGSame>",
			gs, dp.DecodeDGSame, dp.DecodeUPERDGSame, (*dp.DGSame).EncodeUPER))
		add(goMk(n("gsame-none-"), "DGSame", "<DGSame>"+goA()+"</DGSame>",
			dp.DGSame{A: true}, dp.DecodeDGSame, dp.DecodeUPERDGSame, (*dp.DGSame).EncodeUPER))
		gr := dp.DGRoot{N: dp.DGRootN{Code: code}, Ext1: &dp.DGRootExt1{X: true}}
		goUnion(&gr.Ext1.Value, id)
		add(goMk(n("groot-"), "DGRoot", "<DGRoot><n><code>"+goNum(id)+"</code></n>"+goVal("v", id)+"<x><true/></x></DGRoot>",
			gr, dp.DecodeDGRoot, dp.DecodeUPERDGRoot, (*dp.DGRoot).EncodeUPER))
		gb := dp.DGBack{Ext1: &dp.DGBackExt1{N: dp.DGBackExt1N{Code: code}, X: true}}
		goUnion(&gb.Value, id)
		add(goMk(n("gback-"), "DGBack", "<DGBack>"+goVal("v", id)+"<n><code>"+goNum(id)+"</code></n><x><true/></x></DGBack>",
			gb, dp.DecodeDGBack, dp.DecodeUPERDGBack, (*dp.DGBack).EncodeUPER))
		gt := dp.DGTwo{A: true, Ext1: &dp.DGTwoExt1{N: dp.DGTwoExt1N{Code: code}}, Ext2: &dp.DGTwoExt2{}}
		goUnion(&gt.Ext2.Value, id)
		add(goMk(n("gtwo-"), "DGTwo", "<DGTwo>"+goA()+"<n><code>"+goNum(id)+"</code></n>"+goVal("v", id)+"</DGTwo>",
			gt, dp.DecodeDGTwo, dp.DecodeUPERDGTwo, (*dp.DGTwo).EncodeUPER))
		sg := dp.DSetGSame{A: true, Ext1: &dp.DSetGSameExt1{N: dp.DSetGSameExt1N{Code: code}}}
		goUnion(&sg.Ext1.Value, id)
		add(goMk(n("setgsame-"), "DSetGSame", "<DSetGSame>"+goA()+"<n><code>"+goNum(id)+"</code></n>"+goVal("v", id)+"</DSetGSame>",
			sg, dp.DecodeDSetGSame, dp.DecodeUPERDSetGSame, (*dp.DSetGSame).EncodeUPER))

		// the id in a [[ ]] group of the SEQUENCE member the path goes through
		gp := dp.DGrpPath{A: dp.DGrpPathA{X: true, Ext1: &dp.DGrpPathAExt1{Code: code}}}
		goUnion(&gp.Value, id)
		add(goMk(n("grppath-"), "DGrpPath", "<DGrpPath><a><x><true/></x><code>"+goNum(id)+"</code></a>"+goVal("v", id)+"</DGrpPath>",
			gp, dp.DecodeDGrpPath, dp.DecodeUPERDGrpPath, (*dp.DGrpPath).EncodeUPER))
		gi := dp.DGrpPathIn{A: dp.DGrpPathInA{X: true, Ext1: &dp.DGrpPathInAExt1{Code: code}}}
		goUnion(&gi.B.Value, id)
		add(goMk(n("grppathin-"), "DGrpPathIn", "<DGrpPathIn><a><x><true/></x><code>"+goNum(id)+"</code></a><b>"+goVal("w", id)+"</b></DGrpPathIn>",
			gi, dp.DecodeDGrpPathIn, dp.DecodeUPERDGrpPathIn, (*dp.DGrpPathIn).EncodeUPER))
		gl := dp.DGrpPathLate{A: dp.DGrpPathLateA{X: true, Ext1: &dp.DGrpPathLateAExt1{Code: code}}}
		goUnion(&gl.Value, id)
		add(goMk(n("grppathlate-"), "DGrpPathLate", "<DGrpPathLate>"+goVal("v", id)+"<a><x><true/></x><code>"+goNum(id)+"</code></a></DGrpPathLate>",
			gl, dp.DecodeDGrpPathLate, dp.DecodeUPERDGrpPathLate, (*dp.DGrpPathLate).EncodeUPER))
		gd := dp.DGrpPathDeep{N: dp.DGrpPathDeepN{M: dp.DGrpPathDeepNM{X: true, Ext1: &dp.DGrpPathDeepNMExt1{Code: code}}}}
		goUnion(&gd.Value, id)
		add(goMk(n("grppathdeep-"), "DGrpPathDeep", "<DGrpPathDeep><n><m><x><true/></x><code>"+goNum(id)+"</code></m></n>"+goVal("v", id)+"</DGrpPathDeep>",
			gd, dp.DecodeDGrpPathDeep, dp.DecodeUPERDGrpPathDeep, (*dp.DGrpPathDeep).EncodeUPER))
		gs2 := dp.DGrpPathSet{A: dp.DGrpPathSetA{X: true, Ext1: &dp.DGrpPathSetAExt1{Code: code}}}
		goUnion(&gs2.Value, id)
		add(goMk(n("grppathset-"), "DGrpPathSet", "<DGrpPathSet><a><x><true/></x><code>"+goNum(id)+"</code></a>"+goVal("v", id)+"</DGrpPathSet>",
			gs2, dp.DecodeDGrpPathSet, dp.DecodeUPERDGrpPathSet, (*dp.DGrpPathSet).EncodeUPER))
		gm := dp.DGrpPathMem{A: dp.DGrpPathMemA{X: true, Ext1: &dp.DGrpPathMemAExt1{B: dp.DGrpPathMemAExt1B{Code: code}}}}
		goUnion(&gm.Value, id)
		add(goMk(n("grppathmem-"), "DGrpPathMem", "<DGrpPathMem><a><x><true/></x><b><code>"+goNum(id)+"</code></b></a>"+goVal("v", id)+"</DGrpPathMem>",
			gm, dp.DecodeDGrpPathMem, dp.DecodeUPERDGrpPathMem, (*dp.DGrpPathMem).EncodeUPER))
		c2 := code
		go2 := dp.DGrpPathOptId{A: dp.DGrpPathOptIdA{X: true, Ext1: &dp.DGrpPathOptIdAExt1{Code: &c2, Y: true}}, Value: &dp.DGrpPathOptIdValue{}}
		goUnion(go2.Value, id)
		add(goMk(n("grppathoptid-"), "DGrpPathOptId", "<DGrpPathOptId><a><x><true/></x><code>"+goNum(id)+"</code><y><true/></y></a>"+goVal("v", id)+"</DGrpPathOptId>",
			go2, dp.DecodeDGrpPathOptId, dp.DecodeUPERDGrpPathOptId, (*dp.DGrpPathOptId).EncodeUPER))
		// the group and the open type absent
		add(goMk(n("grppathopt-none-"), "DGrpPathOpt", "<DGrpPathOpt><a><x><true/></x></a></DGrpPathOpt>",
			dp.DGrpPathOpt{A: dp.DGrpPathOptA{X: true}}, dp.DecodeDGrpPathOpt, dp.DecodeUPERDGrpPathOpt, (*dp.DGrpPathOpt).EncodeUPER))
	}
	return cs
}

func TestDotIdRoundTrip(t *testing.T) {
	for _, c := range dotIdCases() {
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

func TestDotIdCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range dotIdCases() {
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

// The id must select the value union: an id that does not (or that is not in
// the object set) is refused by the table constraint of the C encoder.
func TestDotIdChecks(t *testing.T) {
	bad := map[string]func() ([]byte, error){
		"before id 1 with INTEGER": func() ([]byte, error) {
			v := dp.DBefore{N: dp.DBeforeN{Code: 1}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"before id 9": func() ([]byte, error) {
			v := dp.DBefore{N: dp.DBeforeN{Code: 9}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"after id 3 with BOOLEAN": func() ([]byte, error) {
			v := dp.DAfter{N: dp.DAfterN{Code: 3}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"set id 2 with BOOLEAN": func() ([]byte, error) {
			v := dp.DSetBefore{N: dp.DSetBeforeN{Code: 2}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"choice id 2 with UTF8String": func() ([]byte, error) {
			v := dp.DChoice{Sel: dp.DChoiceSel{Present: dp.DChoiceSelPrX, X: &dp.DChoiceSelX{Code: 2}},
				Value: &dp.DChoiceValue{}}
			goUnion(v.Value, 3)
			return v.Encode()
		},
		"deep id 1 with INTEGER": func() ([]byte, error) {
			v := dp.DDeep{A: dp.DDeepA{B: dp.DDeepAB{Code: 1}}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"ref id 2 with BOOLEAN": func() ([]byte, error) {
			v := dp.DRef{N: dp.DtRefN{Code: 2}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"inner id 3 with BOOLEAN": func() ([]byte, error) {
			v := dp.DInner{H: dp.DInnerH{N: dp.DInnerHN{Code: 3}}}
			goUnion(&v.H.Value, 1)
			return v.Encode()
		},
		"gsame id 1 with INTEGER": func() ([]byte, error) {
			v := dp.DGSame{Ext1: &dp.DGSameExt1{N: dp.DGSameExt1N{Code: 1}}}
			goUnion(&v.Ext1.Value, 2)
			return v.Encode()
		},
		"groot id 2 with BOOLEAN": func() ([]byte, error) {
			v := dp.DGRoot{N: dp.DGRootN{Code: 2}, Ext1: &dp.DGRootExt1{}}
			goUnion(&v.Ext1.Value, 1)
			return v.Encode()
		},
		"gback id 9": func() ([]byte, error) {
			v := dp.DGBack{Ext1: &dp.DGBackExt1{N: dp.DGBackExt1N{Code: 9}}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"grppath id 1 with INTEGER": func() ([]byte, error) {
			v := dp.DGrpPath{A: dp.DGrpPathA{Ext1: &dp.DGrpPathAExt1{Code: 1}}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"grppathin id 9": func() ([]byte, error) {
			v := dp.DGrpPathIn{A: dp.DGrpPathInA{Ext1: &dp.DGrpPathInAExt1{Code: 9}}}
			goUnion(&v.B.Value, 1)
			return v.Encode()
		},
		"grppathin group absent, open type present": func() ([]byte, error) {
			v := dp.DGrpPathIn{}
			goUnion(&v.B.Value, 1)
			return v.Encode()
		},
		"grppathlate id 3 with BOOLEAN": func() ([]byte, error) {
			v := dp.DGrpPathLate{A: dp.DGrpPathLateA{Ext1: &dp.DGrpPathLateAExt1{Code: 3}}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"grppathdeep group absent": func() ([]byte, error) {
			v := dp.DGrpPathDeep{}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"grppathset id 2 with BOOLEAN": func() ([]byte, error) {
			v := dp.DGrpPathSet{A: dp.DGrpPathSetA{Ext1: &dp.DGrpPathSetAExt1{Code: 2}}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"grppathopt group absent, open type present": func() ([]byte, error) {
			v := dp.DGrpPathOpt{Value: &dp.DGrpPathOptValue{}}
			goUnion(v.Value, 1)
			return v.Encode()
		},
		"grppathmem id 1 with INTEGER": func() ([]byte, error) {
			v := dp.DGrpPathMem{A: dp.DGrpPathMemA{Ext1: &dp.DGrpPathMemAExt1{B: dp.DGrpPathMemAExt1B{Code: 1}}}}
			goUnion(&v.Value, 2)
			return v.Encode()
		},
		"grppathoptid id absent, open type present": func() ([]byte, error) {
			v := dp.DGrpPathOptId{A: dp.DGrpPathOptIdA{Ext1: &dp.DGrpPathOptIdAExt1{}}, Value: &dp.DGrpPathOptIdValue{}}
			goUnion(v.Value, 1)
			return v.Encode()
		},
		"gtwo id 3 with BOOLEAN": func() ([]byte, error) {
			v := dp.DGTwo{Ext1: &dp.DGTwoExt1{N: dp.DGTwoExt1N{Code: 3}}, Ext2: &dp.DGTwoExt2{}}
			goUnion(&v.Ext2.Value, 1)
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// the same in UPER
	v := dp.DBefore{N: dp.DBeforeN{Code: 1}}
	goUnion(&v.Value, 2)
	if _, err := v.EncodeUPER(); err == nil {
		t.Error("before id 1 with INTEGER encoded in UPER")
	}
}

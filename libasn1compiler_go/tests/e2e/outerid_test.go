// An open type inside a nested inline SEQUENCE, SET or CHOICE alternative
// whose component relation constraint names a component of the outermost type
// (tests/e2e/outerid.asn, X.682 10.10 a), b)): the id before or after the open
// type, a SET, "@.." and "@...", an extension addition or [[ ]] group, an
// OPTIONAL id, a dotted path, a SEQUENCE OF. Copied into the generated module
// by tests/run-e2e.sh together with groupopen_test.go (the goCase helpers),
// seqof_test.go (siCase helpers), bits_test.go (bsXML) and default_test.go
// (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte and Go decodes what C encoded
// (the id after the open type included). An id that does not select the value,
// an id that is absent and an id the object set does not have are refused.
package e2e

import (
	"bytes"
	"errors"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	oi "asn1cgo.test/go/outerid"
)

var oPrio = []oi.OiPrio{0, oi.OiPrioReject, oi.OiPrioIgnore, oi.OiPrioNotify}

func oCode(id int) string { return goID("code", id) }

func outerIdCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)
		inner := func() string { return "<inner>" + goVal("val", id) + "</inner>" }

		// the id before the open type, after it, with the criticality
		b := oi.OBefore{Code: code}
		goUnion(&b.Inner.Value, id)
		add(goMk(n("obefore-"), "OBefore", "<OBefore>"+oCode(id)+inner()+"</OBefore>",
			b, oi.DecodeOBefore, oi.DecodeUPEROBefore, (*oi.OBefore).EncodeUPER))
		a := oi.OAfter{Code: code}
		goUnion(&a.Inner.Value, id)
		add(goMk(n("oafter-"), "OAfter", "<OAfter>"+inner()+oCode(id)+"</OAfter>",
			a, oi.DecodeOAfter, oi.DecodeUPEROAfter, (*oi.OAfter).EncodeUPER))
		cr := oi.OCrit{Inner: oi.OCritInner{Prio: oPrio[id]}, Z: true, Code: code}
		goUnion(&cr.Inner.Value, id)
		add(goMk(n("ocrit-"), "OCrit", "<OCrit><inner>"+goPr("prio", id)+goVal("val", id)+"</inner><z><true/></z>"+oCode(id)+"</OCrit>",
			cr, oi.DecodeOCrit, oi.DecodeUPEROCrit, (*oi.OCrit).EncodeUPER))

		// SET: any order
		sb := oi.OSetBefore{Code: code}
		goUnion(&sb.Inner.Value, id)
		add(goMk(n("osetbefore-"), "OSetBefore", "<OSetBefore>"+oCode(id)+inner()+"</OSetBefore>",
			sb, oi.DecodeOSetBefore, oi.DecodeUPEROSetBefore, (*oi.OSetBefore).EncodeUPER))
		sa := oi.OSetAfter{Code: code}
		goUnion(&sa.Inner.Value, id)
		add(goMk(n("osetafter-"), "OSetAfter", "<OSetAfter>"+inner()+oCode(id)+"</OSetAfter>",
			sa, oi.DecodeOSetAfter, oi.DecodeUPEROSetAfter, (*oi.OSetAfter).EncodeUPER))
		si := oi.OSetInner{A: true, Code: code}
		goUnion(&si.Inner.Value, id)
		add(goMk(n("osetinner-"), "OSetInner", "<OSetInner>"+goA()+inner()+oCode(id)+"</OSetInner>",
			si, oi.DecodeOSetInner, oi.DecodeUPEROSetInner, (*oi.OSetInner).EncodeUPER))

		// "@.." and "@..." reach the outermost type
		up := oi.OUp{Code: code}
		goUnion(&up.A.Value, id)
		add(goMk(n("oup-"), "OUp", "<OUp><a>"+goVal("val", id)+"</a>"+oCode(id)+"</OUp>",
			up, oi.DecodeOUp, oi.DecodeUPEROUp, (*oi.OUp).EncodeUPER))
		up2 := oi.OUp2{Code: code}
		goUnion(&up2.A.B.Value, id)
		add(goMk(n("oup2-"), "OUp2", "<OUp2><a><b>"+goVal("val", id)+"</b></a>"+oCode(id)+"</OUp2>",
			up2, oi.DecodeOUp2, oi.DecodeUPEROUp2, (*oi.OUp2).EncodeUPER))

		// two levels
		dp := oi.ODeep{Inner: oi.ODeepInner{B: true}, Code: code}
		goUnion(&dp.Inner.Deep.Value, id)
		add(goMk(n("odeep-"), "ODeep", "<ODeep><inner><b><true/></b><deep>"+goVal("val", id)+"</deep></inner>"+oCode(id)+"</ODeep>",
			dp, oi.DecodeODeep, oi.DecodeUPERODeep, (*oi.ODeep).EncodeUPER))

		// an alternative of a CHOICE, the id before and after
		ch := oi.OChoice{Code: code, C: oi.OChoiceC{Present: oi.OChoiceCPrY, Y: &oi.OChoiceCY{}}}
		goUnion(&ch.C.Y.Value, id)
		add(goMk(n("ochoice-"), "OChoice", "<OChoice>"+oCode(id)+"<c><y>"+goVal("val", id)+"</y></c></OChoice>",
			ch, oi.DecodeOChoice, oi.DecodeUPEROChoice, (*oi.OChoice).EncodeUPER))
		cl := oi.OChoiceLate{Code: code, C: oi.OChoiceLateC{Present: oi.OChoiceLateCPrY, Y: &oi.OChoiceLateCY{}}}
		goUnion(&cl.C.Y.Value, id)
		add(goMk(n("ochoicelate-"), "OChoiceLate", "<OChoiceLate><c><y>"+goVal("val", id)+"</y></c>"+oCode(id)+"</OChoiceLate>",
			cl, oi.DecodeOChoiceLate, oi.DecodeUPEROChoiceLate, (*oi.OChoiceLate).EncodeUPER))
		xt := true
		cx := oi.OChoiceLate{Code: code, C: oi.OChoiceLateC{Present: oi.OChoiceLateCPrX, X: &xt}}
		add(goMk(n("ochoicelate-x-"), "OChoiceLate", "<OChoiceLate><c><x><true/></x></c>"+oCode(id)+"</OChoiceLate>",
			cx, oi.DecodeOChoiceLate, oi.DecodeUPEROChoiceLate, (*oi.OChoiceLate).EncodeUPER))

		// an OPTIONAL id, the alternative with the open type, the other one
		co := oi.OChoiceOpt{Code: i64(code), C: oi.OChoiceOptC{Present: oi.OChoiceOptCPrY, Y: &oi.OChoiceOptCY{}}}
		goUnion(&co.C.Y.Value, id)
		add(goMk(n("ochoiceopt-"), "OChoiceOpt", "<OChoiceOpt>"+oCode(id)+"<c><y>"+goVal("val", id)+"</y></c></OChoiceOpt>",
			co, oi.DecodeOChoiceOpt, oi.DecodeUPEROChoiceOpt, (*oi.OChoiceOpt).EncodeUPER))
		add(goMk(n("ochoiceopt-x-"), "OChoiceOpt", "<OChoiceOpt><c><x><true/></x></c></OChoiceOpt>",
			oi.OChoiceOpt{C: oi.OChoiceOptC{Present: oi.OChoiceOptCPrX, X: &xt}}, oi.DecodeOChoiceOpt, oi.DecodeUPEROChoiceOpt, (*oi.OChoiceOpt).EncodeUPER))

		// two holders and an open type of the outermost type share the id
		tw := oi.OTwo{Code: code}
		goUnion(&tw.A.Value, id)
		goUnion(&tw.B.Value, id)
		add(goMk(n("otwo-"), "OTwo", "<OTwo><a>"+goVal("v1", id)+"</a>"+oCode(id)+"<b>"+goVal("v2", id)+"</b></OTwo>",
			tw, oi.DecodeOTwo, oi.DecodeUPEROTwo, (*oi.OTwo).EncodeUPER))
		tp := oi.OTop{Code: code}
		goUnion(&tp.Value, id)
		goUnion(&tp.A.Value, id)
		add(goMk(n("otop-"), "OTop", "<OTop>"+goVal("v0", id)+"<a>"+goVal("v1", id)+"</a>"+oCode(id)+"</OTop>",
			tp, oi.DecodeOTop, oi.DecodeUPEROTop, (*oi.OTop).EncodeUPER))

		// the holder or the open type is OPTIONAL, present and absent
		oh := oi.OOptInner{Inner: &oi.OOptInnerInner{}, Code: code}
		goUnion(&oh.Inner.Value, id)
		add(goMk(n("ooptinner-"), "OOptInner", "<OOptInner>"+inner()+oCode(id)+"</OOptInner>",
			oh, oi.DecodeOOptInner, oi.DecodeUPEROOptInner, (*oi.OOptInner).EncodeUPER))
		add(goMk(n("ooptinner-absent-"), "OOptInner", "<OOptInner>"+oCode(id)+"</OOptInner>",
			oi.OOptInner{Code: code}, oi.DecodeOOptInner, oi.DecodeUPEROOptInner, (*oi.OOptInner).EncodeUPER))
		ov := oi.OOptVal{Inner: oi.OOptValInner{Value: &oi.OOptValInnerValue{}}, Code: code}
		goUnion(ov.Inner.Value, id)
		add(goMk(n("ooptval-"), "OOptVal", "<OOptVal>"+inner()+oCode(id)+"</OOptVal>",
			ov, oi.DecodeOOptVal, oi.DecodeUPEROOptVal, (*oi.OOptVal).EncodeUPER))
		add(goMk(n("ooptval-absent-"), "OOptVal", "<OOptVal><inner></inner>"+oCode(id)+"</OOptVal>",
			oi.OOptVal{Code: code}, oi.DecodeOOptVal, oi.DecodeUPEROOptVal, (*oi.OOptVal).EncodeUPER))

		// the id is OPTIONAL: present before and after the open type, or absent
		// with no open type
		oo := oi.OOptId{Code: i64(code), Inner: oi.OOptIdInner{Value: &oi.OOptIdInnerValue{}}}
		goUnion(oo.Inner.Value, id)
		add(goMk(n("ooptid-"), "OOptId", "<OOptId>"+oCode(id)+inner()+"</OOptId>",
			oo, oi.DecodeOOptId, oi.DecodeUPEROOptId, (*oi.OOptId).EncodeUPER))
		add(goMk(n("ooptid-none-"), "OOptId", "<OOptId><inner></inner></OOptId>",
			oi.OOptId{}, oi.DecodeOOptId, oi.DecodeUPEROOptId, (*oi.OOptId).EncodeUPER))
		ol := oi.OOptIdLate{Code: i64(code)}
		goUnion(&ol.Inner.Value, id)
		add(goMk(n("ooptidlate-"), "OOptIdLate", "<OOptIdLate>"+inner()+oCode(id)+"</OOptIdLate>",
			ol, oi.DecodeOOptIdLate, oi.DecodeUPEROOptIdLate, (*oi.OOptIdLate).EncodeUPER))

		// the id is an extension addition, alone or in a [[ ]] group
		ex := oi.OExtId{Code: i64(code)}
		goUnion(&ex.Inner.Value, id)
		add(goMk(n("oextid-"), "OExtId", "<OExtId>"+inner()+oCode(id)+"</OExtId>",
			ex, oi.DecodeOExtId, oi.DecodeUPEROExtId, (*oi.OExtId).EncodeUPER))
		eg := oi.OExtGroup{Ext1: &oi.OExtGroupExt1{Code: code, X: true}}
		goUnion(&eg.Inner.Value, id)
		add(goMk(n("oextgroup-"), "OExtGroup", "<OExtGroup>"+inner()+oCode(id)+"<x><true/></x></OExtGroup>",
			eg, oi.DecodeOExtGroup, oi.DecodeUPEROExtGroup, (*oi.OExtGroup).EncodeUPER))
		es := oi.OExtGroupSet{Ext1: &oi.OExtGroupSetExt1{Code: code, X: true}}
		goUnion(&es.Inner.Value, id)
		add(goMk(n("oextgroupset-"), "OExtGroupSet", "<OExtGroupSet>"+inner()+oCode(id)+"<x><true/></x></OExtGroupSet>",
			es, oi.DecodeOExtGroupSet, oi.DecodeUPEROExtGroupSet, (*oi.OExtGroupSet).EncodeUPER))
		// the holder is an extension addition or in a [[ ]] group, the id comes first
		eh := oi.OExtHolder{Code: code, Inner: &oi.OExtHolderInner{}}
		goUnion(&eh.Inner.Value, id)
		add(goMk(n("oextholder-"), "OExtHolder", "<OExtHolder>"+oCode(id)+inner()+"</OExtHolder>",
			eh, oi.DecodeOExtHolder, oi.DecodeUPEROExtHolder, (*oi.OExtHolder).EncodeUPER))
		gh := oi.OGroupHolder{Code: code, Ext1: &oi.OGroupHolderExt1{X: true}}
		goUnion(&gh.Ext1.Inner.Value, id)
		add(goMk(n("ogroupholder-"), "OGroupHolder", "<OGroupHolder>"+oCode(id)+inner()+"<x><true/></x></OGroupHolder>",
			gh, oi.DecodeOGroupHolder, oi.DecodeUPEROGroupHolder, (*oi.OGroupHolder).EncodeUPER))

		// the elements of a SEQUENCE OF share the id
		var li oi.OList
		lx := "<OList>" + oCode(id) + "<items>"
		var lu oi.OListUp
		ux := "<OListUp><items>"
		for k := 0; k < 2; k++ {
			m := oi.OListItemsMember{}
			goUnion(&m.Value, id)
			li.Items = append(li.Items, m)
			lx += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
			um := oi.OListUpItemsMember{}
			goUnion(&um.Value, id)
			lu.Items = append(lu.Items, um)
			ux += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
		}
		li.Code, lu.Code = code, code
		add(goMk(n("olist-"), "OList", lx+"</items></OList>",
			li, oi.DecodeOList, oi.DecodeUPEROList, (*oi.OList).EncodeUPER))
		add(goMk(n("olistup-"), "OListUp", ux+"</items>"+oCode(id)+"</OListUp>",
			lu, oi.DecodeOListUp, oi.DecodeUPEROListUp, (*oi.OListUp).EncodeUPER))
		add(goMk(n("olist-empty-"), "OList", "<OList>"+oCode(id)+"<items></items></OList>",
			oi.OList{Code: code}, oi.DecodeOList, oi.DecodeUPEROList, (*oi.OList).EncodeUPER))

		// a dotted path to the id in the outermost type
		db := oi.ODotBefore{N: oi.ODotBeforeN{Code: code}}
		goUnion(&db.Inner.Value, id)
		add(goMk(n("odotbefore-"), "ODotBefore", "<ODotBefore><n>"+oCode(id)+"</n>"+inner()+"</ODotBefore>",
			db, oi.DecodeODotBefore, oi.DecodeUPERODotBefore, (*oi.ODotBefore).EncodeUPER))
		da := oi.ODotAfter{N: oi.ODotAfterN{Code: code}}
		goUnion(&da.Inner.Value, id)
		add(goMk(n("odotafter-"), "ODotAfter", "<ODotAfter>"+inner()+"<n>"+oCode(id)+"</n></ODotAfter>",
			da, oi.DecodeODotAfter, oi.DecodeUPERODotAfter, (*oi.ODotAfter).EncodeUPER))
		dc := oi.ODotChoice{N: oi.ODotChoiceN{Present: oi.ODotChoiceNPrX, X: &oi.ODotChoiceNX{Code: code}}}
		goUnion(&dc.Inner.Value, id)
		add(goMk(n("odotchoice-"), "ODotChoice", "<ODotChoice><n><x>"+oCode(id)+"</x></n>"+inner()+"</ODotChoice>",
			dc, oi.DecodeODotChoice, oi.DecodeUPERODotChoice, (*oi.ODotChoice).EncodeUPER))

		// the holder has a component named like the id: "@code" is the
		// outermost one, the other is an ordinary member
		sh := oi.OShadow{Code: code, H: oi.OShadowH{Code: int64(4 - id)}}
		goUnion(&sh.H.Value, id)
		add(goMk(n("oshadow-"), "OShadow", "<OShadow>"+oCode(id)+"<h>"+goID("code", 4-id)+goVal("val", id)+"</h></OShadow>",
			sh, oi.DecodeOShadow, oi.DecodeUPEROShadow, (*oi.OShadow).EncodeUPER))
	}
	return append(cs, outerIdMidCases()...)
}

// The id is a component of an enclosing type that is not the outermost one
// (X.682 10.10 b)), and an id that may be absent over the elements of a
// SEQUENCE OF.
func outerIdMidCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)

		mb := oi.OMid{A: oi.OMidA{Code: code}, Z: true}
		goUnion(&mb.A.B.Value, id)
		add(goMk(n("omid-"), "OMid", "<OMid><a><b>"+goVal("val", id)+"</b>"+oCode(id)+"</a><z><true/></z></OMid>",
			mb, oi.DecodeOMid, oi.DecodeUPEROMid, (*oi.OMid).EncodeUPER))
		mf := oi.OMidBefore{Z: true, A: oi.OMidBeforeA{Code: code}}
		goUnion(&mf.A.B.Value, id)
		add(goMk(n("omidbefore-"), "OMidBefore", "<OMidBefore><z><true/></z><a>"+oCode(id)+"<b>"+goVal("val", id)+"</b></a></OMidBefore>",
			mf, oi.DecodeOMidBefore, oi.DecodeUPEROMidBefore, (*oi.OMidBefore).EncodeUPER))
		m2 := oi.OMidUp2{A: oi.OMidUp2A{Code: code}}
		goUnion(&m2.A.B.C.Value, id)
		add(goMk(n("omidup2-"), "OMidUp2", "<OMidUp2><a><b><c>"+goVal("val", id)+"</c></b>"+oCode(id)+"</a></OMidUp2>",
			m2, oi.DecodeOMidUp2, oi.DecodeUPEROMidUp2, (*oi.OMidUp2).EncodeUPER))
		ms := oi.OMidSet{A: oi.OMidSetA{Code: code}, Z: true}
		goUnion(&ms.A.B.Value, id)
		add(goMk(n("omidset-"), "OMidSet", "<OMidSet><a><b>"+goVal("val", id)+"</b>"+oCode(id)+"</a><z><true/></z></OMidSet>",
			ms, oi.DecodeOMidSet, oi.DecodeUPEROMidSet, (*oi.OMidSet).EncodeUPER))

		// the id and the enclosing type OPTIONAL
		mo := oi.OMidOpt{A: &oi.OMidOptA{Code: i64(code)}}
		goUnion(&mo.A.B.Value, id)
		add(goMk(n("omidopt-"), "OMidOpt", "<OMidOpt><a><b>"+goVal("val", id)+"</b>"+oCode(id)+"</a></OMidOpt>",
			mo, oi.DecodeOMidOpt, oi.DecodeUPEROMidOpt, (*oi.OMidOpt).EncodeUPER))
		add(goMk(n("omidopt-none-"), "OMidOpt", "<OMidOpt></OMidOpt>",
			oi.OMidOpt{}, oi.DecodeOMidOpt, oi.DecodeUPEROMidOpt, (*oi.OMidOpt).EncodeUPER))
		mc := oi.OMidChoice{C: oi.OMidChoiceC{Present: oi.OMidChoiceCPrA, A: &oi.OMidChoiceCA{Code: i64(code)}}}
		goUnion(&mc.C.A.B.Value, id)
		add(goMk(n("omidchoice-"), "OMidChoice", "<OMidChoice><c><a><b>"+goVal("val", id)+"</b>"+oCode(id)+"</a></c></OMidChoice>",
			mc, oi.DecodeOMidChoice, oi.DecodeUPEROMidChoice, (*oi.OMidChoice).EncodeUPER))
		// the id of each element of a SEQUENCE OF is in that element
		var ml oi.OMidList
		mx := "<OMidList><items>"
		for k := 0; k < 2; k++ {
			e := oi.OMidListItemsMember{Code: i64(code)}
			goUnion(&e.B.Value, id)
			ml.Items = append(ml.Items, e)
			mx += "<SEQUENCE><b>" + goVal("val", id) + "</b>" + oCode(id) + "</SEQUENCE>"
		}
		add(goMk(n("omidlist-"), "OMidList", mx+"</items></OMidList>",
			ml, oi.DecodeOMidList, oi.DecodeUPEROMidList, (*oi.OMidList).EncodeUPER))

		bb := true

		// an OPTIONAL id over the open types of a SEQUENCE OF
		lo := oi.OListOptId{Code: i64(code)}
		lt := oi.OListOptIdLate{Code: i64(code)}
		lv := oi.OListOptVal{Code: i64(code)}
		lx := "<OListOptId>" + oCode(id) + "<items>"
		ly := "<OListOptIdLate><items>"
		lz := "<OListOptVal>" + oCode(id) + "<items>"
		for k := 0; k < 2; k++ {
			e := oi.OListOptIdItemsMember{}
			goUnion(&e.Value, id)
			lo.Items = append(lo.Items, e)
			l2 := oi.OListOptIdLateItemsMember{}
			goUnion(&l2.Value, id)
			lt.Items = append(lt.Items, l2)
			l3 := oi.OListOptValItemsMember{Value: &oi.OListOptValItemsMemberValue{}}
			goUnion(l3.Value, id)
			lv.Items = append(lv.Items, l3)
			lx += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
			ly += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
			lz += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
		}
		add(goMk(n("olistoptid-"), "OListOptId", lx+"</items></OListOptId>",
			lo, oi.DecodeOListOptId, oi.DecodeUPEROListOptId, (*oi.OListOptId).EncodeUPER))
		add(goMk(n("olistoptidlate-"), "OListOptIdLate", ly+"</items>"+oCode(id)+"</OListOptIdLate>",
			lt, oi.DecodeOListOptIdLate, oi.DecodeUPEROListOptIdLate, (*oi.OListOptIdLate).EncodeUPER))
		add(goMk(n("olistoptval-"), "OListOptVal", lz+"</items></OListOptVal>",
			lv, oi.DecodeOListOptVal, oi.DecodeUPEROListOptVal, (*oi.OListOptVal).EncodeUPER))
		// no id and no open type present: an empty list, elements without the value
		add(goMk(n("olistoptid-empty-"), "OListOptId", "<OListOptId><items></items></OListOptId>",
			oi.OListOptId{}, oi.DecodeOListOptId, oi.DecodeUPEROListOptId, (*oi.OListOptId).EncodeUPER))
		add(goMk(n("olistoptval-none-"), "OListOptVal", "<OListOptVal><items><SEQUENCE></SEQUENCE></items></OListOptVal>",
			oi.OListOptVal{Items: oi.OListOptValItems{{}}}, oi.DecodeOListOptVal, oi.DecodeUPEROListOptVal, (*oi.OListOptVal).EncodeUPER))
		// two list levels, and the open type in an alternative of the element
		var ln oi.OListNested
		nx := "<OListNested>" + oCode(id) + "<items>"
		for k := 0; k < 2; k++ {
			var row oi.OListNestedItemsMember
			nx += "<SEQUENCE_OF>"
			for j := 0; j < 2; j++ {
				e := oi.OListNestedItemsMemberMember{}
				goUnion(&e.Value, id)
				row = append(row, e)
				nx += "<SEQUENCE>" + goVal("val", id) + "</SEQUENCE>"
			}
			nx += "</SEQUENCE_OF>"
			ln.Items = append(ln.Items, row)
		}
		ln.Code = i64(code)
		add(goMk(n("olistnested-"), "OListNested", nx+"</items></OListNested>",
			ln, oi.DecodeOListNested, oi.DecodeUPEROListNested, (*oi.OListNested).EncodeUPER))
		lc := oi.OListChoice{Code: i64(code), Items: oi.OListChoiceItems{
			{Present: oi.OListChoiceItemsMemberPrX, X: &bb},
			{Present: oi.OListChoiceItemsMemberPrY, Y: &oi.OListChoiceItemsMemberY{}}}}
		goUnion(&lc.Items[1].Y.Value, id)
		add(goMk(n("olistchoice-"), "OListChoice", "<OListChoice>"+oCode(id)+"<items><x><true/></x><y>"+goVal("val", id)+"</y></items></OListChoice>",
			lc, oi.DecodeOListChoice, oi.DecodeUPEROListChoice, (*oi.OListChoice).EncodeUPER))
	}
	return cs
}

func TestOuterIdRoundTrip(t *testing.T) {
	for _, c := range outerIdCases() {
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

func TestOuterIdCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range outerIdCases() {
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

// The id must select the value union (the table constraint of the C encoder);
// an id that is absent while the open type is present is refused (X.682
// 10.18); an absent open type is legal for every id.
func TestOuterIdChecks(t *testing.T) {
	u := func(id int) (v oi.OAfterInnerValue) { goUnion(&v, id); return }
	bad := map[string]func() ([]byte, error){
		"oafter id 1 with INTEGER": func() ([]byte, error) {
			return (&oi.OAfter{Inner: oi.OAfterInner{Value: u(2)}, Code: 1}).Encode()
		},
		"oafter id 9": func() ([]byte, error) {
			return (&oi.OAfter{Inner: oi.OAfterInner{Value: u(2)}, Code: 9}).Encode()
		},
		"oafter no value": func() ([]byte, error) {
			return (&oi.OAfter{Code: 1}).Encode()
		},
		"obefore id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OBefore{Code: 2}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"ocrit wrong criticality": func() ([]byte, error) {
			v := oi.OCrit{Inner: oi.OCritInner{Prio: oi.OiPrioIgnore}, Code: 1}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"osetafter id 3 with BOOLEAN": func() ([]byte, error) {
			v := oi.OSetAfter{Code: 3}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"osetbefore id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OSetBefore{Code: 2}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"oup id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OUp{Code: 2}
			goUnion(&v.A.Value, 1)
			return v.Encode()
		},
		"oup2 id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OUp2{Code: 2}
			goUnion(&v.A.B.Value, 1)
			return v.Encode()
		},
		"odeep id 1 with INTEGER": func() ([]byte, error) {
			v := oi.ODeep{Code: 1}
			goUnion(&v.Inner.Deep.Value, 2)
			return v.Encode()
		},
		"ochoice id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OChoice{Code: 2, C: oi.OChoiceC{Present: oi.OChoiceCPrY, Y: &oi.OChoiceCY{}}}
			goUnion(&v.C.Y.Value, 1)
			return v.Encode()
		},
		"olist second element wrong": func() ([]byte, error) {
			v := oi.OList{Code: 1}
			for _, id := range []int{1, 2} {
				m := oi.OListItemsMember{}
				goUnion(&m.Value, id)
				v.Items = append(v.Items, m)
			}
			return v.Encode()
		},
		"oshadow outer id 1 with INTEGER": func() ([]byte, error) {
			v := oi.OShadow{Code: 1, H: oi.OShadowH{Code: 2}}
			goUnion(&v.H.Value, 2)
			return v.Encode()
		},
		"odotbefore id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.ODotBefore{N: oi.ODotBeforeN{Code: 2}}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"odotafter id 9": func() ([]byte, error) {
			v := oi.ODotAfter{N: oi.ODotAfterN{Code: 9}}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		// the open type is present, its id is not (X.682 10.18)
		"ooptid id absent": func() ([]byte, error) {
			v := oi.OOptId{Inner: oi.OOptIdInner{Value: &oi.OOptIdInnerValue{}}}
			goUnion(v.Inner.Value, 1)
			return v.Encode()
		},
		"ooptidlate id absent": func() ([]byte, error) {
			v := oi.OOptIdLate{}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"ooptidlate id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OOptIdLate{Code: i64(2)}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"oextid id absent": func() ([]byte, error) {
			v := oi.OExtId{}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"oextgroup group absent": func() ([]byte, error) {
			v := oi.OExtGroup{}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"oextgroupset group absent": func() ([]byte, error) {
			v := oi.OExtGroupSet{}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"oextgroup id 3 with BOOLEAN": func() ([]byte, error) {
			v := oi.OExtGroup{Ext1: &oi.OExtGroupExt1{Code: 3}}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
		"ochoiceopt id absent": func() ([]byte, error) {
			v := oi.OChoiceOpt{C: oi.OChoiceOptC{Present: oi.OChoiceOptCPrY, Y: &oi.OChoiceOptCY{}}}
			goUnion(&v.C.Y.Value, 1)
			return v.Encode()
		},
		"otwo second holder wrong": func() ([]byte, error) {
			v := oi.OTwo{Code: 1}
			goUnion(&v.A.Value, 1)
			goUnion(&v.B.Value, 2)
			return v.Encode()
		},
		"otop nested holder wrong": func() ([]byte, error) {
			v := oi.OTop{Code: 1}
			goUnion(&v.Value, 1)
			goUnion(&v.A.Value, 2)
			return v.Encode()
		},
		"odotchoice alternative without the id": func() ([]byte, error) {
			b := true
			v := oi.ODotChoice{N: oi.ODotChoiceN{Present: oi.ODotChoiceNPrOther, Other: &b}}
			goUnion(&v.Inner.Value, 1)
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// no open type: every id of the set, an absent OPTIONAL id, absent groups
	ok := map[string]func() ([]byte, error){
		"ooptval id 3 without a value":   func() ([]byte, error) { return (&oi.OOptVal{Code: 3}).Encode() },
		"ooptinner without the holder":   func() ([]byte, error) { return (&oi.OOptInner{Code: 9 - 8}).Encode() },
		"ooptid nothing":                 func() ([]byte, error) { return (&oi.OOptId{}).Encode() },
		"oextholder without the holder":  func() ([]byte, error) { return (&oi.OExtHolder{Code: 2}).Encode() },
		"ogroupholder without the group": func() ([]byte, error) { return (&oi.OGroupHolder{Code: 2}).Encode() },
		"olist empty with any id":        func() ([]byte, error) { return (&oi.OList{Code: 3}).Encode() },
	}
	for name, f := range ok {
		if _, err := f(); err != nil {
			t.Errorf("%s: %v", name, err)
		}
	}
}

// An id the object set does not have, in the encoding of a value that C
// decodes while the id follows the open type: the decoders refuse it (the open
// type cannot be decoded), they do not accept it with an empty open type.
func TestOuterIdDecodeUnknownId(t *testing.T) {
	for id := 1; id <= 3; id++ {
		a := oi.OAfter{Code: int64(id)}
		goUnion(&a.Inner.Value, id)
		b, err := a.Encode()
		if err != nil {
			t.Fatal(err)
		}
		// APER: the id is the last constrained 16-bit field (aligned)
		b[len(b)-2], b[len(b)-1] = 0, 9
		if v, err := oi.DecodeOAfter(b); err == nil {
			t.Errorf("OAfter id 9 decoded: %+v", v)
		}
		s := oi.OSetAfter{Code: int64(id)}
		goUnion(&s.Inner.Value, id)
		b, err = s.Encode()
		if err != nil {
			t.Fatal(err)
		}
		b[len(b)-2], b[len(b)-1] = 0, 9
		if v, err := oi.DecodeOSetAfter(b); err == nil {
			t.Errorf("OSetAfter id 9 decoded: %+v", v)
		}
	}
}

// An id that is absent while the open type is present (X.682 10.18): the
// encoding with the presence bit of the OPTIONAL id cleared does not decode.
func TestOuterIdDecodeAbsentId(t *testing.T) {
	for id := 1; id <= 3; id++ {
		v := oi.OOptIdLate{Code: i64(int64(id))}
		goUnion(&v.Inner.Value, id)
		b, err := v.Encode()
		if err != nil {
			t.Fatal(err)
		}
		if b[0]&0x80 == 0 {
			t.Fatalf("id %d: no presence bit in % x", id, b)
		}
		b[0] &^= 0x80
		if got, err := oi.DecodeOOptIdLate(b); err == nil {
			t.Errorf("id %d: decoded % x without the id: %+v", id, b, got)
		}
		w := oi.OOptId{Code: i64(int64(id)), Inner: oi.OOptIdInner{Value: &oi.OOptIdInnerValue{}}}
		goUnion(w.Inner.Value, id)
		b, err = w.Encode()
		if err != nil {
			t.Fatal(err)
		}
		b[0] &^= 0x80
		if got, err := oi.DecodeOOptId(b); err == nil {
			t.Errorf("OOptId id %d: decoded % x without the id: %+v", id, b, got)
		}
	}
}

// An id that is absent while the open type is present is refused by the
// converter of the outermost type with ErrIOCMismatch (X.682 10.18), before
// the C encoder runs.
func TestOuterIdAbsentIdCode(t *testing.T) {
	var vs []interface{ Encode() ([]byte, error) }
	a := oi.OOptIdLate{}
	goUnion(&a.Inner.Value, 1)
	b := oi.OOptId{Inner: oi.OOptIdInner{Value: &oi.OOptIdInnerValue{}}}
	goUnion(b.Inner.Value, 1)
	c := oi.OExtId{}
	goUnion(&c.Inner.Value, 1)
	d := oi.OExtGroup{}
	goUnion(&d.Inner.Value, 1)
	e := oi.OChoiceOpt{C: oi.OChoiceOptC{Present: oi.OChoiceOptCPrY, Y: &oi.OChoiceOptCY{}}}
	goUnion(&e.C.Y.Value, 1)
	ob := true
	f := oi.ODotChoice{N: oi.ODotChoiceN{Present: oi.ODotChoiceNPrOther, Other: &ob}}
	goUnion(&f.Inner.Value, 1)
	vs = append(vs, &a, &b, &c, &d, &e, &f)
	for i, v := range vs {
		if _, err := v.Encode(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("case %d: %v, want ErrIOCMismatch", i, err)
		}
	}
}

// The id of an enclosing type that is not the outermost one and over the
// elements of a list: an id that does not
// select the value is refused (the table constraint of the C encoder); an id
// that is absent while an open type is present is refused with ErrIOCMismatch
// (X.682 10.18), for every element.
func TestOuterIdMidChecks(t *testing.T) {
	wrong := map[string]func() ([]byte, error){
		"omid id 2 with BOOLEAN": func() ([]byte, error) {
			v := oi.OMid{A: oi.OMidA{Code: 2}}
			goUnion(&v.A.B.Value, 1)
			return v.Encode()
		},
		"omidbefore id 9": func() ([]byte, error) {
			v := oi.OMidBefore{A: oi.OMidBeforeA{Code: 9}}
			goUnion(&v.A.B.Value, 1)
			return v.Encode()
		},
		"omidup2 id 1 with INTEGER": func() ([]byte, error) {
			v := oi.OMidUp2{A: oi.OMidUp2A{Code: 1}}
			goUnion(&v.A.B.C.Value, 2)
			return v.Encode()
		},
		"omidset id 3 with BOOLEAN": func() ([]byte, error) {
			v := oi.OMidSet{A: oi.OMidSetA{Code: 3}}
			goUnion(&v.A.B.Value, 1)
			return v.Encode()
		},
		"omidlist second element wrong": func() ([]byte, error) {
			v := oi.OMidList{}
			for _, id := range []int{1, 2} {
				e := oi.OMidListItemsMember{Code: i64(1)}
				goUnion(&e.B.Value, id)
				v.Items = append(v.Items, e)
			}
			return v.Encode()
		},
		"olistoptid second element wrong": func() ([]byte, error) {
			v := oi.OListOptId{Code: i64(1)}
			for _, id := range []int{1, 3} {
				e := oi.OListOptIdItemsMember{}
				goUnion(&e.Value, id)
				v.Items = append(v.Items, e)
			}
			return v.Encode()
		},
	}
	for name, f := range wrong {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	absent := map[string]func() ([]byte, error){
		"omidopt id absent": func() ([]byte, error) {
			v := oi.OMidOpt{A: &oi.OMidOptA{}}
			goUnion(&v.A.B.Value, 1)
			return v.Encode()
		},
		"omidchoice id absent": func() ([]byte, error) {
			v := oi.OMidChoice{C: oi.OMidChoiceC{Present: oi.OMidChoiceCPrA, A: &oi.OMidChoiceCA{}}}
			goUnion(&v.C.A.B.Value, 1)
			return v.Encode()
		},
		"omidlist second element without id": func() ([]byte, error) {
			v := oi.OMidList{}
			for k := 0; k < 2; k++ {
				e := oi.OMidListItemsMember{}
				if k == 0 {
					e.Code = i64(1)
				}
				goUnion(&e.B.Value, 1)
				v.Items = append(v.Items, e)
			}
			return v.Encode()
		},
		"olistoptid id absent": func() ([]byte, error) {
			v := oi.OListOptId{}
			e := oi.OListOptIdItemsMember{}
			goUnion(&e.Value, 1)
			v.Items = append(v.Items, e)
			return v.Encode()
		},
		"olistoptidlate id absent": func() ([]byte, error) {
			v := oi.OListOptIdLate{}
			e := oi.OListOptIdLateItemsMember{}
			goUnion(&e.Value, 1)
			v.Items = append(v.Items, e)
			return v.Encode()
		},
		"olistoptval one value, id absent": func() ([]byte, error) {
			v := oi.OListOptVal{Items: oi.OListOptValItems{{}, {Value: &oi.OListOptValItemsMemberValue{}}}}
			goUnion(v.Items[1].Value, 1)
			return v.Encode()
		},
		"olistnested id absent": func() ([]byte, error) {
			e := oi.OListNestedItemsMemberMember{}
			goUnion(&e.Value, 1)
			v := oi.OListNested{Items: oi.OListNestedItems{{}, {e}}}
			return v.Encode()
		},
		"olistchoice id absent": func() ([]byte, error) {
			v := oi.OListChoice{Items: oi.OListChoiceItems{{Present: oi.OListChoiceItemsMemberPrY, Y: &oi.OListChoiceItemsMemberY{}}}}
			goUnion(&v.Items[0].Y.Value, 1)
			return v.Encode()
		},
	}
	for name, f := range absent {
		if _, err := f(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("%s: %v, want ErrIOCMismatch", name, err)
		}
	}
	// no open type present: an absent id is fine
	ok := map[string]func() ([]byte, error){
		"omidopt without the holder": func() ([]byte, error) { return (&oi.OMidOpt{}).Encode() },
		"olistoptid empty list":      func() ([]byte, error) { return (&oi.OListOptId{}).Encode() },
		"olistoptval elements without a value": func() ([]byte, error) {
			return (&oi.OListOptVal{Items: oi.OListOptValItems{{}, {}}}).Encode()
		},
		"olistchoice other alternative": func() ([]byte, error) {
			b := true
			return (&oi.OListChoice{Items: oi.OListChoiceItems{{Present: oi.OListChoiceItemsMemberPrX, X: &b}}}).Encode()
		},
	}
	for name, f := range ok {
		if _, err := f(); err != nil {
			t.Errorf("%s: %v", name, err)
		}
	}
}

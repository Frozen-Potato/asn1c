// An open type inside an extension addition group [[ ]] and inside an inline
// SEQUENCE or SET (tests/e2e/groupopen.asn). Copied into the generated module
// by tests/run-e2e.sh together with seqof_test.go (siCase helpers),
// bits_test.go (bsXML) and default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back (an
// absent group is nil), the C converter agrees (XER -> APER, APER
// re-encode, APER -> XER), so the Go encoding is the C encoding byte for
// byte. An id that does not select the value is refused.
package e2e

import (
	"bytes"
	"reflect"
	"testing"

	gp "asn1cgo.test/go/groupopen"
)

type goCase struct {
	siCase
	val  any
	uper func() ([]byte, error)
	rt   func(u []byte) error
}

func goMk[T any](name, pdu, xer string, v T, dec func([]byte) (*T, error),
	decU func([]byte) (*T, error), encU func(*T) ([]byte, error)) goCase {
	return goCase{
		siCase: siMk(name, pdu, xer, &v, dec),
		val:    &v,
		uper:   func() ([]byte, error) { return encU(&v) },
		rt: func(u []byte) error {
			got, err := decU(u)
			if err == nil && !reflect.DeepEqual(got, &v) {
				return errUper(got, &v)
			}
			return err
		},
	}
}

var (
	goCrit = []string{"", "reject", "ignore", "notify"}
	goAlt  = []string{"", "<BOOLEAN><true/></BOOLEAN>", "<INTEGER>7</INTEGER>", "<UTF8String>hi</UTF8String>"}
	goPrio = []gp.GPrio{0, gp.GPrioReject, gp.GPrioIgnore, gp.GPrioNotify}
	goTrue = true
)

// goUnion selects alternative id (1 BOOLEAN, 2 INTEGER, 3 UTF8String) of the
// value union u (a pointer to one of the generated <X>Value structs).
func goUnion(u any, id int) {
	v := reflect.ValueOf(u).Elem()
	v.FieldByName("Present").SetInt(int64(id))
	switch id {
	case 1:
		b := true
		v.FieldByName("BOOLEAN").Set(reflect.ValueOf(&b))
	case 2:
		n := int64(7)
		v.FieldByName("INTEGER0255").Set(reflect.ValueOf(&n))
	case 3:
		s := "hi"
		v.FieldByName("UTF8StringSIZE08").Set(reflect.ValueOf(&s))
	}
}

func goNum(id int) string { return string(rune('0' + id)) }
func goID(tag string, id int) string {
	return "<" + tag + ">" + goNum(id) + "</" + tag + ">"
}
func goPr(tag string, id int) string {
	return "<" + tag + "><" + goCrit[id] + "/></" + tag + ">"
}
func goVal(tag string, id int) string { return "<" + tag + ">" + goAlt[id] + "</" + tag + ">" }
func goA() string                   { return "<a><true/></a>" }

func groupOpenCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }

		// id, criticality and open type in one group; the group absent;
		// a member after the group
		gs := gp.GSame{A: true, Ext1: &gp.GSameExt1{Gid: int64(id), Gprio: goPrio[id]}}
		goUnion(&gs.Ext1.Value, id)
		add(goMk(n("gsame-"), "GSame", "<GSame>"+goA()+goID("gid", id)+goPr("gprio", id)+goVal("gval", id)+"</GSame>",
			gs, gp.DecodeGSame, gp.DecodeUPERGSame, (*gp.GSame).EncodeUPER))
		gsz := gs
		gsz.Z = &goTrue
		add(goMk(n("gsame-z-"), "GSame", "<GSame>"+goA()+goID("gid", id)+goPr("gprio", id)+goVal("gval", id)+"<z><true/></z></GSame>",
			gsz, gp.DecodeGSame, gp.DecodeUPERGSame, (*gp.GSame).EncodeUPER))
		add(goMk(n("gsame-none-"), "GSame", "<GSame>"+goA()+"</GSame>",
			gp.GSame{A: true}, gp.DecodeGSame, gp.DecodeUPERGSame, (*gp.GSame).EncodeUPER))
		gd := gp.GDot{A: true, Ext1: &gp.GDotExt1{Did: int64(id)}}
		goUnion(&gd.Ext1.Value, id)
		add(goMk(n("gdot-"), "GDot", "<GDot>"+goA()+goID("did", id)+goVal("dval", id)+"</GDot>",
			gd, gp.DecodeGDot, gp.DecodeUPERGDot, (*gp.GDot).EncodeUPER))

		// the id in the root, the open type in the group
		gr := gp.GRoot{Rid: int64(id), Ext1: &gp.GRootExt1{Rx: true}}
		goUnion(&gr.Ext1.Value, id)
		add(goMk(n("groot-"), "GRoot", "<GRoot>"+goID("rid", id)+goVal("rval", id)+"<rx><true/></rx></GRoot>",
			gr, gp.DecodeGRoot, gp.DecodeUPERGRoot, (*gp.GRoot).EncodeUPER))
		add(goMk(n("groot-none-"), "GRoot", "<GRoot>"+goID("rid", id)+"</GRoot>",
			gp.GRoot{Rid: int64(id)}, gp.DecodeGRoot, gp.DecodeUPERGRoot, (*gp.GRoot).EncodeUPER))

		// the open type in the root, the id in the group
		gb := gp.GBack{Ext1: &gp.GBackExt1{Bid: int64(id), Bx: true}}
		goUnion(&gb.Value, id)
		add(goMk(n("gback-"), "GBack", "<GBack>"+goVal("bval", id)+goID("bid", id)+"<bx><true/></bx></GBack>",
			gb, gp.DecodeGBack, gp.DecodeUPERGBack, (*gp.GBack).EncodeUPER))

		// the id and the open type in two groups
		gt := gp.GTwo{A: true, Ext1: &gp.GTwoExt1{Tid: int64(id)}, Ext2: &gp.GTwoExt2{}}
		goUnion(&gt.Ext2.Value, id)
		add(goMk(n("gtwo-"), "GTwo", "<GTwo>"+goA()+goID("tid", id)+goVal("tval", id)+"</GTwo>",
			gt, gp.DecodeGTwo, gp.DecodeUPERGTwo, (*gp.GTwo).EncodeUPER))
		gv := gp.GRev{A: true, Ext1: &gp.GRevExt1{}, Ext2: &gp.GRevExt2{Vid: int64(id)}}
		goUnion(&gv.Ext1.Value, id)
		add(goMk(n("grev-"), "GRev", "<GRev>"+goA()+goVal("vval", id)+goID("vid", id)+"</GRev>",
			gv, gp.DecodeGRev, gp.DecodeUPERGRev, (*gp.GRev).EncodeUPER))

		// the id is an OPTIONAL addition after the group of the open type
		gl := gp.GLater{A: true, Ext1: &gp.GLaterExt1{Lx: true}, Lid: i64(int64(id))}
		goUnion(&gl.Ext1.Value, id)
		add(goMk(n("glater-"), "GLater", "<GLater>"+goA()+goVal("lval", id)+"<lx><true/></lx>"+goID("lid", id)+"</GLater>",
			gl, gp.DecodeGLater, gp.DecodeUPERGLater, (*gp.GLater).EncodeUPER))
		add(goMk(n("glater-none-"), "GLater", "<GLater>"+goA()+"</GLater>",
			gp.GLater{A: true}, gp.DecodeGLater, gp.DecodeUPERGLater, (*gp.GLater).EncodeUPER))
		sl := gp.SLater{A: true, Ext1: &gp.SLaterExt1{Lx: true}, Lid: i64(int64(id))}
		goUnion(&sl.Ext1.Value, id)
		add(goMk(n("slater-"), "SLater", "<SLater>"+goA()+goVal("lval", id)+"<lx><true/></lx>"+goID("lid", id)+"</SLater>",
			sl, gp.DecodeSLater, gp.DecodeUPERSLater, (*gp.SLater).EncodeUPER))

		// the same in a SET
		ss := gp.SSame{A: true, Ext1: &gp.SSameExt1{Gid: int64(id), Gprio: goPrio[id]}}
		goUnion(&ss.Ext1.Value, id)
		add(goMk(n("ssame-"), "SSame", "<SSame>"+goA()+goID("gid", id)+goPr("gprio", id)+goVal("gval", id)+"</SSame>",
			ss, gp.DecodeSSame, gp.DecodeUPERSSame, (*gp.SSame).EncodeUPER))
		sr := gp.SRoot{Rid: int64(id), Ext1: &gp.SRootExt1{Rx: true}}
		goUnion(&sr.Ext1.Value, id)
		add(goMk(n("sroot-"), "SRoot", "<SRoot>"+goID("rid", id)+goVal("rval", id)+"<rx><true/></rx></SRoot>",
			sr, gp.DecodeSRoot, gp.DecodeUPERSRoot, (*gp.SRoot).EncodeUPER))
		sb := gp.SBack{Ext1: &gp.SBackExt1{Bid: int64(id), Bx: true}}
		goUnion(&sb.Value, id)
		add(goMk(n("sback-"), "SBack", "<SBack>"+goVal("bval", id)+goID("bid", id)+"<bx><true/></bx></SBack>",
			sb, gp.DecodeSBack, gp.DecodeUPERSBack, (*gp.SBack).EncodeUPER))
		st := gp.STwo{A: true, Ext1: &gp.STwoExt1{Tid: int64(id)}, Ext2: &gp.STwoExt2{}}
		goUnion(&st.Ext2.Value, id)
		add(goMk(n("stwo-"), "STwo", "<STwo>"+goA()+goID("tid", id)+goVal("tval", id)+"</STwo>",
			st, gp.DecodeSTwo, gp.DecodeUPERSTwo, (*gp.STwo).EncodeUPER))
		sv := gp.SRev{A: true, Ext1: &gp.SRevExt1{}, Ext2: &gp.SRevExt2{Vid: int64(id)}}
		goUnion(&sv.Ext1.Value, id)
		add(goMk(n("srev-"), "SRev", "<SRev>"+goA()+goVal("vval", id)+goID("vid", id)+"</SRev>",
			sv, gp.DecodeSRev, gp.DecodeUPERSRev, (*gp.SRev).EncodeUPER))

		// an inline SEQUENCE and an inline SET, with the criticality
		is := gp.ISeq{A: true, Inner: gp.ISeqInner{Iid: int64(id), Iprio: goPrio[id]}}
		goUnion(&is.Inner.Value, id)
		add(goMk(n("iseq-"), "ISeq", "<ISeq>"+goA()+"<inner>"+goID("iid", id)+goPr("iprio", id)+goVal("ival", id)+"</inner></ISeq>",
			is, gp.DecodeISeq, gp.DecodeUPERISeq, (*gp.ISeq).EncodeUPER))
		isz := is
		isz.Z = &goTrue
		add(goMk(n("iseq-z-"), "ISeq", "<ISeq>"+goA()+"<inner>"+goID("iid", id)+goPr("iprio", id)+goVal("ival", id)+"</inner><z><true/></z></ISeq>",
			isz, gp.DecodeISeq, gp.DecodeUPERISeq, (*gp.ISeq).EncodeUPER))
		it := gp.ISet{A: true, Inner: gp.ISetInner{Iid: int64(id)}}
		goUnion(&it.Inner.Value, id)
		add(goMk(n("iset-"), "ISet", "<ISet>"+goA()+"<inner>"+goID("iid", id)+goVal("ival", id)+"</inner></ISet>",
			it, gp.DecodeISet, gp.DecodeUPERISet, (*gp.ISet).EncodeUPER))

		// an inline SEQUENCE that is OPTIONAL, present and absent
		io := gp.IOpt{A: true, Inner: &gp.IOptInner{Iid: int64(id)}}
		goUnion(&io.Inner.Value, id)
		add(goMk(n("iopt-"), "IOpt", "<IOpt>"+goA()+"<inner>"+goID("iid", id)+goVal("ival", id)+"</inner></IOpt>",
			io, gp.DecodeIOpt, gp.DecodeUPERIOpt, (*gp.IOpt).EncodeUPER))
		add(goMk(n("iopt-absent-"), "IOpt", "<IOpt>"+goA()+"</IOpt>",
			gp.IOpt{A: true}, gp.DecodeIOpt, gp.DecodeUPERIOpt, (*gp.IOpt).EncodeUPER))

		// an OPTIONAL open type inside an inline SEQUENCE, present and absent
		iv := gp.IVal{Inner: gp.IValInner{Iid: int64(id), Value: &gp.IValInnerValue{}}}
		goUnion(iv.Inner.Value, id)
		add(goMk(n("ival-"), "IVal", "<IVal><inner>"+goID("iid", id)+goVal("ival", id)+"</inner></IVal>",
			iv, gp.DecodeIVal, gp.DecodeUPERIVal, (*gp.IVal).EncodeUPER))
		add(goMk(n("ival-absent-"), "IVal", "<IVal><inner>"+goID("iid", id)+"</inner></IVal>",
			gp.IVal{Inner: gp.IValInner{Iid: int64(id)}}, gp.DecodeIVal, gp.DecodeUPERIVal, (*gp.IVal).EncodeUPER))

		// two levels of inline SEQUENCE
		id2 := gp.IDeep{Inner: gp.IDeepInner{B: true, Deep: gp.IDeepInnerDeep{Did: int64(id)}}}
		goUnion(&id2.Inner.Deep.Value, id)
		add(goMk(n("ideep-"), "IDeep", "<IDeep><inner><b><true/></b><deep>"+goID("did", id)+goVal("dval", id)+"</deep></inner></IDeep>",
			id2, gp.DecodeIDeep, gp.DecodeUPERIDeep, (*gp.IDeep).EncodeUPER))

		// an alternative of a CHOICE and an element of a SEQUENCE OF
		ch := gp.IChoice{Present: gp.IChoicePrY, Y: &gp.IChoiceY{Cid: int64(id)}}
		goUnion(&ch.Y.Value, id)
		add(goMk(n("ichoice-"), "IChoice", "<IChoice><y>"+goID("cid", id)+goVal("cval", id)+"</y></IChoice>",
			ch, gp.DecodeIChoice, gp.DecodeUPERIChoice, (*gp.IChoice).EncodeUPER))
	}
	// an element of a SEQUENCE OF: every id once
	var il gp.IList
	x := "<IList>"
	for id := 1; id <= 3; id++ {
		m := gp.IListMember{Lid: int64(id)}
		goUnion(&m.Value, id)
		il = append(il, m)
		x += "<SEQUENCE>" + goID("lid", id) + goVal("lval", id) + "</SEQUENCE>"
	}
	add(goMk("ilist", "IList", x+"</IList>", il, gp.DecodeIList, gp.DecodeUPERIList, (*gp.IList).EncodeUPER))
	return cs
}

func TestGroupOpenRoundTrip(t *testing.T) {
	for _, c := range groupOpenCases() {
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

func TestGroupOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range groupOpenCases() {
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

// The constructors of the structs that hold an open type: one per row of the
// object set, setting the id, the criticality and the value union.
func TestGroupOpenConstructors(t *testing.T) {
	for id := 1; id <= 3; id++ {
		want := gp.GSameExt1{Gid: int64(id), Gprio: goPrio[id]}
		goUnion(&want.Value, id)
		got := []gp.GSameExt1{{}, gp.NewGSameExt1Id1(true), gp.NewGSameExt1Id2(7), gp.NewGSameExt1Id3("hi")}[id]
		if !reflect.DeepEqual(got, want) {
			t.Errorf("NewGSameExt1Id%d = %+v, want %+v", id, got, want)
		}
		iw := gp.ISeqInner{Iid: int64(id), Iprio: goPrio[id]}
		goUnion(&iw.Value, id)
		ig := []gp.ISeqInner{{}, gp.NewISeqInnerId1(true), gp.NewISeqInnerId2(7), gp.NewISeqInnerId3("hi")}[id]
		if !reflect.DeepEqual(ig, iw) {
			t.Errorf("NewISeqInnerId%d = %+v, want %+v", id, ig, iw)
		}
	}
}

// The id must select the value union: an id that does not (or that is not in
// the object set, or no value) is refused when the id is in the struct of the
// open type (the id check of the converter) and when it is in another struct
// (the table constraint of the C encoder).
func TestGroupOpenIdChecks(t *testing.T) {
	u := func(id int) (v gp.GSameExt1Value) { goUnion(&v, id); return }
	bad := map[string]func() ([]byte, error){
		"gsame id 1 with INTEGER": func() ([]byte, error) {
			return (&gp.GSame{A: true, Ext1: &gp.GSameExt1{Gid: 1, Gprio: gp.GPrioReject, Value: u(2)}}).Encode()
		},
		"gsame id 9": func() ([]byte, error) {
			return (&gp.GSame{A: true, Ext1: &gp.GSameExt1{Gid: 9, Value: u(2)}}).Encode()
		},
		"gsame no value": func() ([]byte, error) {
			return (&gp.GSame{A: true, Ext1: &gp.GSameExt1{Gid: 1}}).Encode()
		},
		"iseq id 2 with BOOLEAN": func() ([]byte, error) {
			v := gp.NewISeqInnerId1(true)
			v.Iid = 2
			return (&gp.ISeq{A: true, Inner: v}).Encode()
		},
		"ival id 9 without a value": func() ([]byte, error) {
			return (&gp.IVal{Inner: gp.IValInner{Iid: 9}}).Encode()
		},
		"groot id 1 with INTEGER": func() ([]byte, error) {
			v := gp.GRoot{Rid: 1, Ext1: &gp.GRootExt1{}}
			goUnion(&v.Ext1.Value, 2)
			return v.Encode()
		},
		"groot id 9": func() ([]byte, error) {
			v := gp.GRoot{Rid: 9, Ext1: &gp.GRootExt1{}}
			goUnion(&v.Ext1.Value, 2)
			return v.Encode()
		},
		"gback id 2 with BOOLEAN": func() ([]byte, error) {
			v := gp.GBack{Ext1: &gp.GBackExt1{Bid: 2}}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		// the open type is present, its id (in a group or OPTIONAL) is not:
		// the encoding could not be decoded
		"gback without its id": func() ([]byte, error) {
			v := gp.GBack{}
			goUnion(&v.Value, 1)
			return v.Encode()
		},
		"gtwo without the id group": func() ([]byte, error) {
			v := gp.GTwo{Ext2: &gp.GTwoExt2{}}
			goUnion(&v.Ext2.Value, 1)
			return v.Encode()
		},
		"grev without the id group": func() ([]byte, error) {
			v := gp.GRev{Ext1: &gp.GRevExt1{}}
			goUnion(&v.Ext1.Value, 1)
			return v.Encode()
		},
		"glater without its id": func() ([]byte, error) {
			v := gp.GLater{Ext1: &gp.GLaterExt1{}}
			goUnion(&v.Ext1.Value, 1)
			return v.Encode()
		},
		"glater id 2 with BOOLEAN": func() ([]byte, error) {
			v := gp.GLater{Ext1: &gp.GLaterExt1{}, Lid: i64(2)}
			goUnion(&v.Ext1.Value, 1)
			return v.Encode()
		},
		"gtwo id 3 with BOOLEAN": func() ([]byte, error) {
			v := gp.GTwo{Ext1: &gp.GTwoExt1{Tid: 3}, Ext2: &gp.GTwoExt2{}}
			goUnion(&v.Ext2.Value, 1)
			return v.Encode()
		},
	}
	for name, f := range bad {
		if _, err := f(); err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// an absent OPTIONAL open type is legal for any id of the set
	if _, err := (&gp.IVal{Inner: gp.IValInner{Iid: 3}}).Encode(); err != nil {
		t.Errorf("IVal id 3 without a value: %v", err)
	}
}

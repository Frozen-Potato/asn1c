// Members besides the id, the criticality and the open type in a SEQUENCE
// or SET with an open type (tests/e2e/extmem.asn). Copied into the
// generated module by tests/run-e2e.sh together with seqof_test.go (siCase
// helpers), bits_test.go (bsXML) and default_test.go (the C converter).
//
// Every such member must survive the Go <-> C conversion exactly like the
// member of a plain SEQUENCE: per case, Go's APER decode and UPER round trip
// give the value back (extra members set to non-default values, an OPTIONAL
// one present and absent), and the C converter agrees (XER -> APER, APER
// re-encode, APER -> XER).
package e2e

import (
	"bytes"
	"reflect"
	"testing"

	xm "asn1cgo.test/go/extmem"
)

type extMemCase struct {
	siCase
	uper func() ([]byte, error)
	rt   func(u []byte) error
}

func extMemMk[T any](name, pdu, xer string, v T, dec func([]byte) (*T, error),
	decU func([]byte) (*T, error), encU func(*T) ([]byte, error)) extMemCase {
	return extMemCase{
		siCase: siMk(name, pdu, xer, &v, dec),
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

func i64(v int64) *int64 { return &v }

func extMemCases() []extMemCase {
	var cs []extMemCase
	crit := []string{"", "reject", "ignore", "notify"}
	alt := []string{"", "<BOOLEAN><true/></BOOLEAN>", "<INTEGER>7</INTEGER>", "<UTF8String>hi</UTF8String>"}
	idn := []string{"", "1", "2", "3"}
	head := func(id int, withAlt bool, tag string) string {
		s := "<xid>" + idn[id] + "</xid><xprio><" + crit[id] + "/></xprio>"
		if withAlt {
			s += "<" + tag + ">" + alt[id] + "</" + tag + ">"
		}
		return s
	}
	inner := xm.XInner{A: 200, B: true}
	innerX := "<inner><a>200</a><b><true/></b></inner>"
	// after the open type: a BOOLEAN, an INTEGER, an OCTET STRING, a SEQUENCE
	for id := 1; id <= 3; id++ {
		v := []xm.XAfter{{}, xm.NewXAfterId1(true), xm.NewXAfterId2(7), xm.NewXAfterId3("hi")}[id]
		v.Flag, v.Num, v.Blob, v.Inner = true, 1000-int64(id), []byte{0x0a, byte(id)}, inner
		cs = append(cs, extMemMk("after"+idn[id], "XAfter",
			"<XAfter>"+head(id, true, "xval")+"<flag><true/></flag><num>"+
				map[int]string{1: "999", 2: "998", 3: "997"}[id]+"</num><blob>0A0"+idn[id]+"</blob>"+innerX+"</XAfter>",
			v, xm.DecodeXAfter, xm.DecodeUPERXAfter, (*xm.XAfter).EncodeUPER))
	}
	// before the id
	{
		v := xm.NewXBeforeId2(7)
		v.Flag = true
		cs = append(cs, extMemMk("before2", "XBefore",
			"<XBefore><flag><true/></flag>"+head(2, true, "xval")+"</XBefore>",
			v, xm.DecodeXBefore, xm.DecodeUPERXBefore, (*xm.XBefore).EncodeUPER))
	}
	// between the members
	for id := 1; id <= 3; id++ {
		v := []xm.XBetween{{}, xm.NewXBetweenId1(true), xm.NewXBetweenId2(7), xm.NewXBetweenId3("hi")}[id]
		v.Head, v.Mid, v.Inner, v.Tail = true, 321, inner, true
		cs = append(cs, extMemMk("between"+idn[id], "XBetween",
			"<XBetween><head><true/></head><xid>"+idn[id]+"</xid><mid>321</mid><xprio><"+crit[id]+"/></xprio>"+
				innerX+"<xval>"+alt[id]+"</xval><tail><true/></tail></XBetween>",
			v, xm.DecodeXBetween, xm.DecodeUPERXBetween, (*xm.XBetween).EncodeUPER))
	}
	// OPTIONAL and DEFAULT members: present, absent, the DEFAULT replaced
	{
		mk := func() xm.XOpt { return xm.NewXOptId2(7) } // Dflt = its DEFAULT
		a := mk()
		a.Opt, a.Optin, a.Dflt, a.Flag = i64(77), &inner, 6, true
		cs = append(cs, extMemMk("opt-present", "XOpt",
			"<XOpt>"+head(2, true, "xval")+"<opt>77</opt>"+"<optin><a>200</a><b><true/></b></optin><dflt>6</dflt><flag><true/></flag></XOpt>",
			a, xm.DecodeXOpt, xm.DecodeUPERXOpt, (*xm.XOpt).EncodeUPER))
		b := mk()
		b.Flag = true
		cs = append(cs, extMemMk("opt-absent", "XOpt",
			"<XOpt>"+head(2, true, "xval")+"<dflt>5</dflt><flag><true/></flag></XOpt>",
			b, xm.DecodeXOpt, xm.DecodeUPERXOpt, (*xm.XOpt).EncodeUPER))
		c := mk()
		c.Opt, c.Dflt = i64(0), 255
		cs = append(cs, extMemMk("opt-zero", "XOpt",
			"<XOpt>"+head(2, true, "xval")+"<opt>0</opt><dflt>255</dflt><flag><false/></flag></XOpt>",
			c, xm.DecodeXOpt, xm.DecodeUPERXOpt, (*xm.XOpt).EncodeUPER))
	}
	// a SET
	for id := 1; id <= 3; id++ {
		v := []xm.XSet{{}, xm.NewXSetId1(true), xm.NewXSetId2(7), xm.NewXSetId3("hi")}[id]
		v.Flag, v.Num = true, 513
		withOpt := id != 2
		o := ""
		if withOpt {
			v.Opt = &[]byte{0xde, 0xad}
			o = "<opt>DEAD</opt>"
		}
		// a SET is encoded in the canonical tag order, XER in member order
		cs = append(cs, extMemMk("set"+idn[id], "XSet",
			"<XSet><flag><true/></flag>"+head(id, true, "xval")+"<num>513</num>"+o+"</XSet>",
			v, xm.DecodeXSet, xm.DecodeUPERXSet, (*xm.XSet).EncodeUPER))
	}
	// an OPTIONAL open type with the other members
	for id := 1; id <= 3; id++ {
		v := []xm.XOptVal{{}, xm.NewXOptValId1(true), xm.NewXOptValId2(7), xm.NewXOptValId3("hi")}[id]
		v.Flag, v.Inner = true, inner
		cs = append(cs, extMemMk("optval-present"+idn[id], "XOptVal",
			"<XOptVal><flag><true/></flag>"+head(id, true, "xval")+innerX+"</XOptVal>",
			v, xm.DecodeXOptVal, xm.DecodeUPERXOptVal, (*xm.XOptVal).EncodeUPER))
		w := xm.XOptVal{Flag: true, Xid: int64(id), Xprio: []xm.XPrio{0, xm.XPrioReject, xm.XPrioIgnore, xm.XPrioNotify}[id],
			Inner: inner, Opt: i64(int64(id) * 10)}
		cs = append(cs, extMemMk("optval-absent"+idn[id], "XOptVal",
			"<XOptVal><flag><true/></flag>"+head(id, false, "xval")+innerX+"<opt>"+map[int]string{1: "10", 2: "20", 3: "30"}[id]+"</opt></XOptVal>",
			w, xm.DecodeXOptVal, xm.DecodeUPERXOptVal, (*xm.XOptVal).EncodeUPER))
	}
	{
		v := xm.XOptValSet{Xid: 2, Xprio: xm.XPrioIgnore, Flag: true, Opt: i64(9),
			Value: &xm.XOptValSetValue{Present: xm.XOptValSetValuePrINTEGER0255, INTEGER0255: i64(7)}}
		cs = append(cs, extMemMk("optvalset-present", "XOptValSet",
			"<XOptValSet><xval><INTEGER>7</INTEGER></xval><flag><true/></flag>"+head(2, false, "xval")+"<opt>9</opt></XOptValSet>",
			v, xm.DecodeXOptValSet, xm.DecodeUPERXOptValSet, (*xm.XOptValSet).EncodeUPER))
		w := xm.XOptValSet{Xid: 3, Xprio: xm.XPrioNotify, Flag: true}
		cs = append(cs, extMemMk("optvalset-absent", "XOptValSet",
			"<XOptValSet><flag><true/></flag>"+head(3, false, "xval")+"</XOptValSet>",
			w, xm.DecodeXOptValSet, xm.DecodeUPERXOptValSet, (*xm.XOptValSet).EncodeUPER))
	}
	return cs
}

func TestExtMemRoundTrip(t *testing.T) {
	for _, c := range extMemCases() {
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

func TestExtMemCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range extMemCases() {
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

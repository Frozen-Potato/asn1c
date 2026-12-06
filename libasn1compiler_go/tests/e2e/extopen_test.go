// Extension marker and extension additions in a SEQUENCE or SET with an
// open type (tests/e2e/extopen.asn). Copied into the generated module by
// tests/run-e2e.sh together with seqof_test.go (siCase helpers), bits_test.go
// (bsXML) and default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back (an
// absent addition is nil), the C converter agrees (XER -> APER, APER
// re-encode, APER -> XER), and a decoder of the older version of the type
// (extension marker, no additions) accepts what the newer one encoded and
// finds the root members.
package e2e

import (
	"bytes"
	"reflect"
	"testing"

	eo "asn1cgo.test/go/extopen"
)

type extOpenCase struct {
	siCase
	uper func() ([]byte, error)
	rt   func(u []byte) error
}

func extOpenMk[T any](name, pdu, xer string, v T, dec func([]byte) (*T, error),
	decU func([]byte) (*T, error), encU func(*T) ([]byte, error)) extOpenCase {
	return extOpenCase{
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

var (
	eoCrit = []string{"", "reject", "ignore", "notify"}
	eoAlt  = []string{"", "<BOOLEAN><true/></BOOLEAN>", "<INTEGER>7</INTEGER>", "<UTF8String>hi</UTF8String>"}
	eoPrio = []eo.EPrio{0, eo.EPrioReject, eo.EPrioIgnore, eo.EPrioNotify}
	eoTrue = true
)

func eoHead(id int) string {
	return "<eid>" + string(rune('0'+id)) + "</eid><eprio><" + eoCrit[id] + "/></eprio>"
}

func eoVal(id int) string { return "<eval>" + eoAlt[id] + "</eval>" }

func extOpenCases() []extOpenCase {
	var cs []extOpenCase
	n := func(base string, id int) string { return base + string(rune('0'+id)) }
	for id := 1; id <= 3; id++ {
		// root-only extensible type
		old := []eo.EOld{{}, eo.NewEOldId1(true), eo.NewEOldId2(7), eo.NewEOldId3("hi")}[id]
		cs = append(cs, extOpenMk(n("old", id), "EOld",
			"<EOld>"+eoHead(id)+eoVal(id)+"</EOld>", old,
			eo.DecodeEOld, eo.DecodeUPEREOld, (*eo.EOld).EncodeUPER))

		// plain additions after the open type: absent, one, both
		nw := []eo.ENew{{}, eo.NewENewId1(true), eo.NewENewId2(7), eo.NewENewId3("hi")}[id]
		cs = append(cs, extOpenMk(n("new-absent", id), "ENew",
			"<ENew>"+eoHead(id)+eoVal(id)+"</ENew>", nw,
			eo.DecodeENew, eo.DecodeUPERENew, (*eo.ENew).EncodeUPER))
		n1 := nw
		n1.Enum = i64(200)
		cs = append(cs, extOpenMk(n("new-one", id), "ENew",
			"<ENew>"+eoHead(id)+eoVal(id)+"<enum>200</enum></ENew>", n1,
			eo.DecodeENew, eo.DecodeUPERENew, (*eo.ENew).EncodeUPER))
		n2 := n1
		n2.Eflag = &eoTrue
		cs = append(cs, extOpenMk(n("new-both", id), "ENew",
			"<ENew>"+eoHead(id)+eoVal(id)+"<enum>200</enum><eflag><true/></eflag></ENew>", n2,
			eo.DecodeENew, eo.DecodeUPERENew, (*eo.ENew).EncodeUPER))

		// the open type as an extension addition: present, absent, with the
		// OPTIONAL addition after it
		ad := []eo.EAdd{{}, eo.NewEAddId1(true), eo.NewEAddId2(7), eo.NewEAddId3("hi")}[id]
		cs = append(cs, extOpenMk(n("add-present", id), "EAdd",
			"<EAdd>"+eoHead(id)+eoVal(id)+"</EAdd>", ad,
			eo.DecodeEAdd, eo.DecodeUPEREAdd, (*eo.EAdd).EncodeUPER))
		cs = append(cs, extOpenMk(n("add-absent", id), "EAdd",
			"<EAdd>"+eoHead(id)+"</EAdd>", eo.EAdd{Eid: int64(id), Eprio: eoPrio[id]},
			eo.DecodeEAdd, eo.DecodeUPEREAdd, (*eo.EAdd).EncodeUPER))
		at := ad
		at.Etail = &eoTrue
		cs = append(cs, extOpenMk(n("add-tail", id), "EAdd",
			"<EAdd>"+eoHead(id)+eoVal(id)+"<etail><true/></etail></EAdd>", at,
			eo.DecodeEAdd, eo.DecodeUPEREAdd, (*eo.EAdd).EncodeUPER))
		cs = append(cs, extOpenMk(n("add-tail-only", id), "EAdd",
			"<EAdd>"+eoHead(id)+"<etail><true/></etail></EAdd>",
			eo.EAdd{Eid: int64(id), Eprio: eoPrio[id], Etail: &eoTrue},
			eo.DecodeEAdd, eo.DecodeUPEREAdd, (*eo.EAdd).EncodeUPER))

		// the SET variant
		sv := []eo.ESet{{}, eo.NewESetId1(true), eo.NewESetId2(7), eo.NewESetId3("hi")}[id]
		sv.Eflag = true
		sx := "<eflag><true/></eflag>"
		cs = append(cs, extOpenMk(n("set-present", id), "ESet",
			"<ESet>"+eoHead(id)+sx+eoVal(id)+"</ESet>", sv,
			eo.DecodeESet, eo.DecodeUPERESet, (*eo.ESet).EncodeUPER))
		sa := eo.ESet{Eid: int64(id), Eprio: eoPrio[id], Eflag: true, Eopt: i64(5)}
		cs = append(cs, extOpenMk(n("set-absent", id), "ESet",
			"<ESet>"+eoHead(id)+sx+"<eopt>5</eopt></ESet>", sa,
			eo.DecodeESet, eo.DecodeUPERESet, (*eo.ESet).EncodeUPER))

		// a group of plain members after the open type
		gv := []eo.EGrp{{}, eo.NewEGrpId1(true), eo.NewEGrpId2(7), eo.NewEGrpId3("hi")}[id]
		cs = append(cs, extOpenMk(n("grp-none", id), "EGrp",
			"<EGrp>"+eoHead(id)+eoVal(id)+"</EGrp>", gv,
			eo.DecodeEGrp, eo.DecodeUPEREGrp, (*eo.EGrp).EncodeUPER))
		g1 := gv
		g1.Ext1 = &eo.EGrpExt1{Gx: 6}
		cs = append(cs, extOpenMk(n("grp-one", id), "EGrp",
			"<EGrp>"+eoHead(id)+eoVal(id)+"<gx>6</gx></EGrp>", g1,
			eo.DecodeEGrp, eo.DecodeUPEREGrp, (*eo.EGrp).EncodeUPER))
		g2 := gv
		g2.Ext1 = &eo.EGrpExt1{Gx: 6, Gy: &eoTrue}
		g2.Gz = &eoTrue
		cs = append(cs, extOpenMk(n("grp-all", id), "EGrp",
			"<EGrp>"+eoHead(id)+eoVal(id)+"<gx>6</gx><gy><true/></gy><gz><true/></gz></EGrp>", g2,
			eo.DecodeEGrp, eo.DecodeUPEREGrp, (*eo.EGrp).EncodeUPER))
	}
	return cs
}

func TestExtOpenRoundTrip(t *testing.T) {
	for _, c := range extOpenCases() {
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

func TestExtOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range extOpenCases() {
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

// A decoder of the older version (extension marker, no additions) accepts the
// newer encoding: the additions are skipped, the root members come back.
func TestExtOpenOlderDecoder(t *testing.T) {
	for id := 1; id <= 3; id++ {
		old := []eo.EOld{{}, eo.NewEOldId1(true), eo.NewEOldId2(7), eo.NewEOldId3("hi")}[id]
		nw := []eo.ENew{{}, eo.NewENewId1(true), eo.NewENewId2(7), eo.NewENewId3("hi")}[id]
		// APER: one unknown addition (a decoder skips only the first
		// overflow extension of an APER encoding, a separate defect)
		nw.Enum = i64(200)
		a, err := nw.Encode()
		if err != nil {
			t.Fatalf("id %d: Encode: %v", id, err)
		}
		got, err := eo.DecodeEOld(a)
		if err != nil {
			t.Errorf("id %d: DecodeEOld(APER of ENew): %v", id, err)
		} else if !reflect.DeepEqual(got, &old) {
			t.Errorf("id %d: DecodeEOld = %+v, want %+v", id, got, old)
		}
		// UPER: both unknown additions
		nw.Eflag = &eoTrue
		u, err := nw.EncodeUPER()
		if err != nil {
			t.Fatalf("id %d: EncodeUPER: %v", id, err)
		}
		got, err = eo.DecodeUPEREOld(u)
		if err != nil {
			t.Errorf("id %d: DecodeUPEREOld(UPER of ENew): %v", id, err)
		} else if !reflect.DeepEqual(got, &old) {
			t.Errorf("id %d: DecodeUPEREOld = %+v, want %+v", id, got, old)
		}
	}
}

// The id and the open type must agree also when the open type is an
// extension addition; an absent one is legal.
func TestExtOpenIdChecks(t *testing.T) {
	v := eo.NewEAddId2(1)
	v.Eid = 1 // id 1 carries BOOLEAN, not INTEGER
	if _, err := v.Encode(); err == nil {
		t.Error("EAdd id 1 with an INTEGER value encoded")
	}
	if _, err := (&eo.EAdd{Eid: 9}).Encode(); err == nil {
		t.Error("EAdd id 9 without a value encoded")
	}
	if _, err := (&eo.EAdd{Eid: 3, Eprio: eo.EPrioNotify}).Encode(); err != nil {
		t.Errorf("EAdd id 3 without a value: %v", err)
	}
}

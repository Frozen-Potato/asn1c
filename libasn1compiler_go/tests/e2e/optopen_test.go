// OPTIONAL open type member of a SEQUENCE and a SET (tests/e2e/optopen.asn).
// Copied into the generated module by tests/run-e2e.sh together with
// seqof_test.go (siCase helpers), bits_test.go (bsXML) and default_test.go
// (the C converter).
//
// Per case: the exact APER bytes (X.691: one preamble bit for the OPTIONAL
// member, then the members in order; the open type is a length-prefixed
// octet string), Go's decode gives the value back (nil = absent), UPER
// round-trips, and the C converter agrees (XER -> APER, APER re-encode,
// APER -> XER). The id is present whether or not the open type is.
package e2e

import (
	"bytes"
	"encoding/hex"
	"reflect"
	"testing"

	oo "asn1cgo.test/go/optopen"
)

type optOpenCase struct {
	siCase
	aper string // hex
	uper func() ([]byte, error)
	rt   func(u []byte) error
}

func optOpenMk[T any](name, pdu, aper, xer string, v T, dec func([]byte) (*T, error),
	decU func([]byte) (*T, error), encU func(*T) ([]byte, error)) optOpenCase {
	return optOpenCase{
		siCase: siMk(name, pdu, xer, &v, dec), aper: aper,
		uper: func() ([]byte, error) { return encU(&v) },
		rt: func(u []byte) error {
			got, err := decU(u)
			if err == nil && !reflect.DeepEqual(got, &v) {
				return errUper(got, &v)
			}
			return err
		},
	}
}

func optOpenCases() []optOpenCase {
	var cs []optOpenCase
	crit := []string{"", "reject", "ignore", "notify"}
	alt := []string{"", "<BOOLEAN><true/></BOOLEAN>", "<INTEGER>7</INTEGER>", "<UTF8String>hi</UTF8String>"}
	pres := []string{"", "800001000180", "800002400107", "8000038003026869"}
	absn := []string{"", "00000100", "00000240", "00000380"}
	ctor := []oo.OSeq{{}, oo.NewOSeqId1(true), oo.NewOSeqId2(7), oo.NewOSeqId3("hi")}
	sctor := []oo.OSet{{}, oo.NewOSetId1(true), oo.NewOSetId2(7), oo.NewOSetId3("hi")}
	prio := []oo.OPrio{0, oo.OPrioReject, oo.OPrioIgnore, oo.OPrioNotify}
	hdr := func(t string, id int, withAlt bool) string {
		s := "<" + t + "><oid>" + string(rune('0'+id)) + "</oid><oprio><" + crit[id] + "/></oprio>"
		if withAlt {
			s += "<oval>" + alt[id] + "</oval>"
		}
		return s
	}
	for id := 1; id <= 3; id++ {
		// present
		cs = append(cs, optOpenMk("present"+string(rune('0'+id))+"/seq", "OSeq", pres[id],
			hdr("OSeq", id, true)+"</OSeq>", ctor[id], oo.DecodeOSeq, oo.DecodeUPEROSeq, (*oo.OSeq).EncodeUPER))
		cs = append(cs, optOpenMk("present"+string(rune('0'+id))+"/set", "OSet", pres[id],
			hdr("OSet", id, true)+"</OSet>", sctor[id], oo.DecodeOSet, oo.DecodeUPEROSet, (*oo.OSet).EncodeUPER))
		// absent: the id and the criticality only
		cs = append(cs, optOpenMk("absent"+string(rune('0'+id))+"/seq", "OSeq", absn[id],
			hdr("OSeq", id, false)+"</OSeq>", oo.OSeq{Oid: int64(id), Oprio: prio[id]},
			oo.DecodeOSeq, oo.DecodeUPEROSeq, (*oo.OSeq).EncodeUPER))
		cs = append(cs, optOpenMk("absent"+string(rune('0'+id))+"/set", "OSet", absn[id],
			hdr("OSet", id, false)+"</OSet>", oo.OSet{Oid: int64(id), Oprio: prio[id]},
			oo.DecodeOSet, oo.DecodeUPEROSet, (*oo.OSet).EncodeUPER))
	}
	// the open type before its id
	back := func(id int, withAlt bool) string {
		s := "<OBack>"
		if withAlt {
			s += "<bval>" + alt[id] + "</bval>"
		}
		return s + "<bid>" + string(rune('0'+id)) + "</bid></OBack>"
	}
	cs = append(cs,
		optOpenMk("back-present1", "OBack", "8001800001", back(1, true), oo.NewOBackId1(true),
			oo.DecodeOBack, oo.DecodeUPEROBack, (*oo.OBack).EncodeUPER),
		optOpenMk("back-present2", "OBack", "8001070002", back(2, true), oo.NewOBackId2(7),
			oo.DecodeOBack, oo.DecodeUPEROBack, (*oo.OBack).EncodeUPER),
		optOpenMk("back-present3", "OBack", "80030268690003", back(3, true), oo.NewOBackId3("hi"),
			oo.DecodeOBack, oo.DecodeUPEROBack, (*oo.OBack).EncodeUPER),
		optOpenMk("back-absent2", "OBack", "000002", back(2, false), oo.OBack{Bid: 2},
			oo.DecodeOBack, oo.DecodeUPEROBack, (*oo.OBack).EncodeUPER),
	)
	return cs
}

func TestOptOpenRoundTrip(t *testing.T) {
	for _, c := range optOpenCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if got := hex.EncodeToString(aper); got != c.aper {
			t.Errorf("%s: APER %s, want %s", c.name, got, c.aper)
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

func TestOptOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range optOpenCases() {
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

// A present open type must agree with its id; an absent one is legal for
// any id of the object set, and an id outside it is refused either way.
func TestOptOpenIdChecks(t *testing.T) {
	v := oo.NewOSeqId2(1)
	v.Oid = 1 // id 1 carries BOOLEAN, not INTEGER
	if _, err := v.Encode(); err == nil {
		t.Error("OSeq id 1 with an INTEGER value encoded")
	}
	if _, err := (&oo.OSeq{Oid: 9}).Encode(); err == nil {
		t.Error("OSeq id 9 without a value encoded")
	}
	if _, err := (&oo.OSeq{Oid: 3, Oprio: oo.OPrioNotify}).Encode(); err != nil {
		t.Errorf("OSeq id 3 without a value: %v", err)
	}
	if _, err := (&oo.OSeq{Oid: 1, Value: &oo.OSeqValue{}}).Encode(); err == nil {
		t.Error("OSeq with an empty value union encoded")
	}
	// the id 9 with the open type present or absent
	if _, err := oo.DecodeOSeq([]byte{0x80, 0x00, 0x09, 0x40, 0x01, 0x07}); err == nil {
		t.Error("DecodeOSeq of the id 9 with a value succeeded")
	}
}

// A SET with an open-type member (tests/e2e/setopen.asn): the Go type, the
// constructors and the C conversion mirror the C structure the generator
// writes for the SET. Copied into the generated module by tests/run-e2e.sh
// together with seqof_test.go (siCase helpers), bits_test.go (bsXML) and
// default_test.go (the C converter).
//
// Per case: the exact APER bytes (X.691, worked out by hand: the SET is
// encoded as a SEQUENCE whose components are in the canonical order of their
// tags, here [0] id, [1] criticality, [2] value), Go's decode gives the value
// back, and the C converter agrees (XER -> APER, APER re-encode, APER -> XER).
package e2e

import (
	"bytes"
	"encoding/hex"
	"testing"

	so "asn1cgo.test/go/setopen"
)

type setOpenCase struct {
	siCase
	aper string // hex
}

func setOpenCases() []setOpenCase {
	var cs []setOpenCase
	add := func(name, aper, xer string, v so.SetIE) {
		cs = append(cs, setOpenCase{siMk(name, "SetIE", xer, &v, so.DecodeSetIE), aper})
	}
	ie := func(id, crit, alt string) string {
		return "<SetIE><id>" + id + "</id><criticality><" + crit + "/></criticality><value>" +
			alt + "</value></SetIE>"
	}
	// id (0..65535) is 2 octets; criticality 2 bits, then the padding that
	// aligns the open type; the open type is a length (1) and the value
	add("boolean", "0001000180", ie("1", "reject", "<BOOLEAN><true/></BOOLEAN>"), so.NewSetIEId1(true))
	add("integer", "0002400107", ie("2", "ignore", "<INTEGER>7</INTEGER>"), so.NewSetIEId2(7))
	// the UTF8String has its own length: 03 { 02 "hi" }
	add("utf8", "00038003026869", ie("3", "notify", "<UTF8String>hi</UTF8String>"), so.NewSetIEId3("hi"))
	return cs
}

func TestSetOpenRoundTrip(t *testing.T) {
	for _, c := range setOpenCases() {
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
	}
}

func TestSetOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range setOpenCases() {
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

// The id and the selected alternative must agree.
func TestSetOpenIdMismatch(t *testing.T) {
	v := so.NewSetIEId2(1)
	v.Id = 1 // id 1 carries BOOLEAN, not INTEGER
	if _, err := v.Encode(); err == nil {
		t.Error("SetIE id 1 with an INTEGER value encoded")
	}
	// an id the object set does not know
	if _, err := so.DecodeSetIE([]byte{0x00, 0x09, 0x40, 0x01, 0x07}); err == nil {
		t.Error("DecodeSetIE of the id 9 succeeded")
	}
}

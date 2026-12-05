// Open-type SEQUENCE and SET whose members and class fields are named
// otherwise than id, criticality, value (tests/e2e/renopen.asn). Copied into
// the generated module by tests/run-e2e.sh together with seqof_test.go (siCase
// helpers), bits_test.go (bsXML) and default_test.go (the C converter).
//
// Per case: the exact APER bytes (X.691; the layout is that of setopen.asn),
// Go's decode gives the value back, UPER round-trips, and the C converter
// agrees (XER -> APER, APER re-encode, APER -> XER).
package e2e

import (
	"bytes"
	"encoding/hex"
	"reflect"
	"testing"

	ro "asn1cgo.test/go/renopen"
)

type renOpenCase struct {
	siCase
	aper string // hex
	uper func() ([]byte, error)
	rt   func(u []byte) error
}

func renOpenCases() []renOpenCase {
	var cs []renOpenCase
	add := func(name, aper, xer string, v ro.RenSeq) {
		cs = append(cs, renOpenCase{siCase: siMk(name+"/seq", "RenSeq", xer, &v, ro.DecodeRenSeq), aper: aper,
			uper: v.EncodeUPER,
			rt: func(u []byte) error {
				got, err := ro.DecodeUPERRenSeq(u)
				if err == nil && !reflect.DeepEqual(got, &v) {
					return errUper(got, &v)
				}
				return err
			}})
	}
	addSet := func(name, aper, xer string, v ro.RenSet) {
		cs = append(cs, renOpenCase{siCase: siMk(name+"/set", "RenSet", xer, &v, ro.DecodeRenSet), aper: aper,
			uper: v.EncodeUPER,
			rt: func(u []byte) error {
				got, err := ro.DecodeUPERRenSet(u)
				if err == nil && !reflect.DeepEqual(got, &v) {
					return errUper(got, &v)
				}
				return err
			}})
	}
	addBack := func(name, aper, xer string, v ro.RenBack) {
		cs = append(cs, renOpenCase{siCase: siMk(name+"/back", "RenBack", xer, &v, ro.DecodeRenBack), aper: aper,
			uper: v.EncodeUPER,
			rt: func(u []byte) error {
				got, err := ro.DecodeUPERRenBack(u)
				if err == nil && !reflect.DeepEqual(got, &v) {
					return errUper(got, &v)
				}
				return err
			}})
	}
	addNo := func(name, aper, xer string, v ro.RenNoCrit) {
		cs = append(cs, renOpenCase{siCase: siMk(name+"/nocrit", "RenNoCrit", xer, &v, ro.DecodeRenNoCrit), aper: aper,
			uper: v.EncodeUPER,
			rt: func(u []byte) error {
				got, err := ro.DecodeUPERRenNoCrit(u)
				if err == nil && !reflect.DeepEqual(got, &v) {
					return errUper(got, &v)
				}
				return err
			}})
	}
	seq := func(t, id, crit, alt string) string {
		return "<" + t + "><rid>" + id + "</rid><rprio><" + crit + "/></rprio><rvalue>" + alt + "</rvalue></" + t + ">"
	}
	for _, t := range []string{"RenSeq", "RenSet"} {
		a := func(name, aper, id, crit, alt string, s ro.RenSeq, st ro.RenSet) {
			if t == "RenSeq" {
				add(name, aper, seq(t, id, crit, alt), s)
			} else {
				addSet(name, aper, seq(t, id, crit, alt), st)
			}
		}
		a("boolean", "0001000180", "1", "reject", "<BOOLEAN><true/></BOOLEAN>", ro.NewRenSeqId1(true), ro.NewRenSetId1(true))
		a("integer", "0002400107", "2", "ignore", "<INTEGER>7</INTEGER>", ro.NewRenSeqId2(7), ro.NewRenSetId2(7))
		a("utf8", "00038003026869", "3", "notify", "<UTF8String>hi</UTF8String>", ro.NewRenSeqId3("hi"), ro.NewRenSetId3("hi"))
	}
	// the open type first, then the id
	back := func(id, alt string) string {
		return "<RenBack><payload-part>" + alt + "</payload-part><code-ref>" + id + "</code-ref></RenBack>"
	}
	addBack("boolean", "01800001", back("1", "<BOOLEAN><true/></BOOLEAN>"), ro.NewRenBackId1(true))
	addBack("integer", "01070002", back("2", "<INTEGER>7</INTEGER>"), ro.NewRenBackId2(7))
	addBack("utf8", "030268690003", back("3", "<UTF8String>hi</UTF8String>"), ro.NewRenBackId3("hi"))
	// no criticality member
	no := func(id, alt string) string {
		return "<RenNoCrit><k>" + id + "</k><b>" + alt + "</b></RenNoCrit>"
	}
	addNo("boolean", "010180", no("1", "<BOOLEAN><true/></BOOLEAN>"), ro.NewRenNoCritId1(true))
	addNo("integer", "020107", no("2", "<INTEGER>7</INTEGER>"), ro.NewRenNoCritId2(7))
	return cs
}

func errUper(got, want any) error {
	return &uperMismatch{got, want}
}

type uperMismatch struct{ got, want any }

func (e *uperMismatch) Error() string { return "UPER decode differs from the encoded value" }

func TestRenOpenRoundTrip(t *testing.T) {
	for _, c := range renOpenCases() {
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

func TestRenOpenCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range renOpenCases() {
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

// The id and the selected alternative must agree; an unknown id is refused.
func TestRenOpenIdMismatch(t *testing.T) {
	v := ro.NewRenSeqId2(1)
	v.Rid = 1 // id 1 carries BOOLEAN, not INTEGER
	if _, err := v.Encode(); err == nil {
		t.Error("RenSeq id 1 with an INTEGER value encoded")
	}
	b := ro.NewRenBackId2(1)
	b.CodeRef = 1
	if _, err := b.Encode(); err == nil {
		t.Error("RenBack id 1 with an INTEGER value encoded")
	}
	if _, err := ro.DecodeRenSeq([]byte{0x00, 0x09, 0x40, 0x01, 0x07}); err == nil {
		t.Error("DecodeRenSeq of the id 9 succeeded")
	}
	if _, err := ro.DecodeRenNoCrit([]byte{0x09, 0x01, 0x07}); err == nil {
		t.Error("DecodeRenNoCrit of the id 9 succeeded")
	}
}

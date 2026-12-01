// Information object classes with wide identifier fields (tests/e2e/iocwide.asn):
// row ids above the 32-bit range and negative ones. Copied into the generated
// module by tests/run-e2e.sh together with seqof_test.go (siCase helpers),
// bits_test.go (bsXML) and default_test.go (the C converter).
//
// Per case: Go encodes, decodes the bytes back to the same value (so the row
// the id selects is the one the constructor named), and the C converter agrees
// byte for byte (XER -> APER) and decodes the Go bytes to the same XER.
package e2e

import (
	"bytes"
	"strconv"
	"testing"

	iw "asn1cgo.test/go/iocwide"
)

func iwCases() []siCase {
	var cs []siCase
	xer := func(pdu, idf, valf string, id int64, alt string) string {
		lc := string(alt[0] + 32)
		return "<" + pdu + "><" + idf + ">" + strconv.FormatInt(id, 10) + "</" + idf + "><" + valf +
			"><V" + lc + "><" + lc + ">7</" + lc + "></V" + lc + "></" + valf + "></" + pdu + ">"
	}
	m1 := func(id int64, alt string, v iw.WM1) {
		cs = append(cs, siMk("WM1-"+strconv.FormatInt(id, 10), "WM1", xer("WM1", "id", "value", id, alt), &v, iw.DecodeWM1))
	}
	m2 := func(id int64, alt string, v iw.WM2) {
		cs = append(cs, siMk("WM2-"+strconv.FormatInt(id, 10), "WM2", xer("WM2", "id", "value", id, alt), &v, iw.DecodeWM2))
	}
	m1(127, "A", iw.NewWM1Id127(iw.Va{A: 7}))
	m1(128, "B", iw.NewWM1Id128(iw.Vb{B: 7}))
	m1(32767, "C", iw.NewWM1Id32767(iw.Vc{C: 7}))
	m1(32768, "D", iw.NewWM1Id32768(iw.Vd{D: 7}))
	m1(65536, "E", iw.NewWM1Id65536(iw.Ve{E: 7}))
	m1(4294967296, "F", iw.NewWM1Id4294967296(iw.Vf{F: 7}))
	m1(5000000000, "G", iw.NewWM1Id5000000000(iw.Vg{G: 7}))
	m2(-5000000000, "A", iw.NewWM2IdNeg5000000000(iw.Va{A: 7}))
	m2(-32769, "B", iw.NewWM2IdNeg32769(iw.Vb{B: 7}))
	m2(-129, "C", iw.NewWM2IdNeg129(iw.Vc{C: 7}))
	m2(-128, "D", iw.NewWM2IdNeg128(iw.Vd{D: 7}))
	m2(-1, "E", iw.NewWM2IdNeg1(iw.Ve{E: 7}))
	m2(0, "F", iw.NewWM2Id0(iw.Vf{F: 7}))
	m2(4294967296, "G", iw.NewWM2Id4294967296(iw.Vg{G: 7}))
	return cs
}

func TestIocWideRoundTrip(t *testing.T) {
	for _, c := range iwCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if err := c.dec(aper); err != nil {
			t.Errorf("%s: decode % x: %v", c.name, aper, err)
		}
	}
}

func TestIocWideCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range iwCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if xer, ok := siConv(t, bin, c, aper, "-iaper", "-oxer"); ok && bsXML(xer) != c.xer {
			t.Errorf("%s: C XER = %s, want %s", c.name, bsXML(xer), c.xer)
		}
	}
}

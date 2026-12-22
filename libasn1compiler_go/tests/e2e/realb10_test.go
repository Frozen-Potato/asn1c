package e2e

import (
	"bytes"
	"encoding/hex"
	"reflect"
	"testing"

	m "asn1cgo.test/go/modulerealbase10wire"
)

// REAL types of base 10 only (tests/e2e/realb10.asn, KNOWN-ISSUES row 572):
// APER (Encode) and UPER (EncodeUPER) write their values in the NR3 form of X.690 11.3.2 (X.690
// 8.5.4, X.691 15.1); the base 2 octets an olaper release wrote still decode.
// The wanted octets are those of the C check 1593.

func h(t *testing.T, s string) []byte {
	t.Helper()
	b, err := hex.DecodeString(s)
	if err != nil {
		t.Fatal(err)
	}
	return b
}

type realB10 interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func checkRealB10[T realB10](t *testing.T, name string, v T,
	dec, decUPER func([]byte) (T, error), aper, uper, oldAPER, oldUPER []byte) {
	t.Helper()
	got, err := v.Encode()
	if err != nil || !bytes.Equal(got, aper) {
		t.Fatalf("%s APER: %x %v, want %x", name, got, err, aper)
	}
	p, err := v.EncodeUPER()
	if err != nil || !bytes.Equal(p, uper) {
		t.Fatalf("%s UPER: %x %v, want %x", name, p, err, uper)
	}
	for _, c := range []struct {
		dec  func([]byte) (T, error)
		data []byte
	}{{dec, aper}, {dec, oldAPER}, {decUPER, uper}, {decUPER, oldUPER}} {
		back, err := c.dec(c.data)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Fatalf("%s decode %x: %+v %v, want %+v", name, c.data, back, err, v)
		}
	}
}

func TestRealBase10(t *testing.T) {
	a, b, hv := 1.5, m.R10(2.5), 8.5
	r10 := m.R10(a)
	checkRealB10(t, "R10", &r10, m.DecodeR10, m.DecodeUPERR10,
		h(t, "070331352e452d31"), h(t, "070331352e452d31"), h(t, "0380ff03"), h(t, "0380ff03"))
	s := &m.S{A: a, B: &b, C: 3.5, D: 4.5, F: 6.5, G: 7.5, H: &hv}
	checkRealB10(t, "S", s, m.DecodeS, m.DecodeUPERS,
		h(t, "e0070331352e452d31070332352e452d31070333352e452d31070334352e452d310380ff0d070337352e452d310108070338352e452d31"), h(t, "e0e06626a5c8a5a620e06646a5c8a5a620e06666a5c8a5a620e06686a5c8a5a620701fe1a0e066e6a5c8a5a6202100e06706a5c8a5a620"), h(t, "e00380ff030380ff050380ff070380ff090380ff0d0380ff0f01040380ff11"), h(t, "e0701fe060701fe0a0701fe0e0701fe120701fe1a0701fe1e02080701fe220"))
	d := &m.S{A: a, C: 1.5, D: 4.5, F: 6.5, G: 7.5}
	checkRealB10(t, "S DEFAULT", d, m.DecodeS, m.DecodeUPERS,
		h(t, "00070331352e452d31070334352e452d310380ff0d070337352e452d31"), h(t, "00e06626a5c8a5a620e06686a5c8a5a620701fe1a0e066e6a5c8a5a620"), h(t, "000380ff030380ff090380ff0d0380ff0f"), h(t, "00701fe060701fe120701fe1a0701fe1e0"))
	tv := &m.T{E: 1.5, F: 2.5, G: 3.5, H: 4.5}
	checkRealB10(t, "T", tv, m.DecodeT, m.DecodeUPERT,
		h(t, "070331352e452d31070332352e452d31070333352e452d31070334352e452d31"), h(t, "070331352e452d31070332352e452d31070333352e452d31070334352e452d31"), h(t, "0380ff030380ff050380ff070380ff09"), h(t, "0380ff030380ff050380ff070380ff09"))
	// SET OF: in the canonical order of the encodings
	ls := &m.Ls{2.5, 0.5, 100}
	got, err := ls.Encode()
	if err != nil || !bytes.Equal(got, h(t, "030503312e45320603352e452d31070332352e452d31")) {
		t.Fatalf("Ls APER: %x %v", got, err)
	}
	x := a
	ch := &m.Ch{Present: m.ChPrX, X: &x}
	checkRealB10(t, "Ch", ch, m.DecodeCh, m.DecodeUPERCh,
		h(t, "00070331352e452d31"), h(t, "01c0cc4d4b914b4c40"), h(t, "000380ff03"), h(t, "00e03fc0c0"))
}

// A type whose values are all named by realnumbers has base 10 values only
// (X.680 21.8, KNOWN-ISSUES row 576); the wanted octets are those of the C
// check 1630.
func TestRealSingleValue(t *testing.T) {
	v := m.V15(1.5)
	checkRealB10(t, "V15", &v, m.DecodeV15, m.DecodeUPERV15,
		h(t, "070331352e452d31"), h(t, "070331352e452d31"), h(t, "0380ff03"), h(t, "0380ff03"))
	b := 2.5
	sv := &m.Sv{A: 1.5, B: &b}
	checkRealB10(t, "Sv", sv, m.DecodeSv, m.DecodeUPERSv,
		h(t, "80070331352e452d31070332352e452d31"), h(t, "8381989a972296988381991a9722969880"), h(t, "800380ff030380ff05"), h(t, "81c07f8181c07f8280"))
}

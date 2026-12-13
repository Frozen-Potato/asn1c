package e2e

import (
	"bytes"
	"errors"
	"math"
	"math/big"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	wr "asn1cgo.test/go/widereal"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// REAL held as REAL_t (-fwide-types, tests/e2e/widereal.asn, KNOWN-ISSUES
// row 305): a REAL member, list element, CHOICE alternative, OPTIONAL or
// DEFAULT REAL, and a REAL id of a table is the content octets of X.690 8.5
// in Go ([]byte). This file is run on its own by tests/run-e2e.sh
// run_wide_real with the C converter built from the same C tree as the oracle
// for BER, DER, OER, PER, APER, XER and JER.

func wrConverter() string { return os.Getenv("ASN1CGO_C_CONVERTER") }

func wrConv(t *testing.T, bin, pdu string, data []byte, args ...string) ([]byte, error) {
	t.Helper()
	f := filepath.Join(t.TempDir(), "in")
	if err := os.WriteFile(f, data, 0o600); err != nil {
		t.Fatal(err)
	}
	a := append(append([]string{}, args...), "-p", pdu, f)
	out, err := exec.Command(bin, a...).CombinedOutput()
	if err != nil {
		return out, err
	}
	return out, nil
}

// the values (octets) tried; text says XER and JER can write the value: their
// text holds no base (X.680 21.8), so a base 2 number reads back as base 10
type wrVal struct {
	name string
	b    []byte
	text bool
}

func wrDec(s string) []byte {
	b, err := rt.RealFromDecimal(s)
	if err != nil {
		panic(err)
	}
	return b
}

func wrValues() []wrVal {
	b2big := rt.RealFromBase2(new(big.Int).Add(new(big.Int).Lsh(big.NewInt(1), 100), big.NewInt(1)), 3000)
	return []wrVal{
		{"+0", []byte{}, true},
		{"-0", rt.RealFromFloat64(math.Copysign(0, -1)), true},
		{"+INF", rt.RealFromFloat64(math.Inf(1)), true},
		{"-INF", rt.RealFromFloat64(math.Inf(-1)), true},
		{"NaN", rt.RealFromFloat64(math.NaN()), true},
		{"b2 1.5", rt.RealFromFloat64(1.5), false},
		{"b2 -0.1", rt.RealFromFloat64(-0.1), false},
		{"b2 pi", rt.RealFromFloat64(math.Pi), false},
		{"b2 max", rt.RealFromFloat64(math.MaxFloat64), false},
		{"b2 tiny", rt.RealFromFloat64(5e-324), false},
		{"b10 1.5", wrDec("1.5"), true},
		{"b10 -0.001", wrDec("-0.001"), true},
		{"b10 0.1", wrDec("0.1"), true},
		{"b10 100", wrDec("100"), true},
		{"b10 beyond", wrDec("123456789012345678901234567890E400"), true},
		{"b10 tiny", wrDec("1E-400"), true},
		{"b2 beyond", b2big, false},
	}
}

// wrKey is the abstract value of content octets: a base 10 value by its
// digits, a base 2 value by mantissa and exponent, the rest by octets (X.680
// 21.3 NOTE: the two bases are two values).
func wrKey(b []byte) string {
	switch {
	case len(b) == 0:
		return "+0"
	case b[0]&0x80 != 0:
		m, e, ok := rt.RealBase2(b)
		if !ok {
			return "bad"
		}
		if m.Sign() == 0 {
			return "+0"
		}
		neg := m.Sign() < 0
		m.Abs(m)
		for m.Bit(0) == 0 {
			m.Rsh(m, 1)
			e.Add(e, big.NewInt(1))
		}
		if neg {
			m.Neg(m)
		}
		return "b2:" + m.String() + "x2^" + e.String()
	case b[0]&0xC0 == 0:
		d, err := rt.RealFromDecimal(strings.ReplaceAll(strings.TrimSpace(string(b[1:])), "E", "e"))
		if err != nil {
			return "bad"
		}
		return "b10:" + string(d[1:])
	}
	return "s:" + string(b)
}

func wrSame(t *testing.T, what string, got, want []byte) {
	t.Helper()
	if wrKey(got) != wrKey(want) {
		t.Errorf("%s: value %s (% x), want %s (% x)", what, wrKey(got), got, wrKey(want), want)
	}
}

// the value the type holds, by codec: Go APER, UPER, JER, then the C
// converter reading the Go APER and writing every other codec back to APER.
type wrCase struct {
	pdu  string
	enc  func() ([]byte, error)
	encU func() ([]byte, error)
	encJ func() ([]byte, error)
	text bool // XER and JER can write every value of it
	// decoders compare the value read with the one written
	check func(t *testing.T, name string, aper, uper, jer []byte)
}

func wrViaC(t *testing.T, name string, c wrCase, aper []byte) {
	bin := wrConverter()
	if bin == "" {
		return
	}
	if re, err := wrConv(t, bin, c.pdu, aper, "-iaper", "-oaper"); err != nil || !bytes.Equal(re, aper) {
		t.Errorf("%s: C re-encodes APER % x as % x (%v)", name, aper, re, err)
	}
	codecs := []struct{ out, in string }{{"der", "ber"}, {"oer", "oer"}, {"per", "per"}}
	if c.text {
		codecs = append(codecs, struct{ out, in string }{"xer", "xer"}, struct{ out, in string }{"jer", "jer"})
	}
	for _, k := range codecs {
		mid, err := wrConv(t, bin, c.pdu, aper, "-iaper", "-o"+k.out)
		if err != nil {
			t.Errorf("%s: C -o%s: %v\n%s", name, k.out, err, mid)
			continue
		}
		back, err := wrConv(t, bin, c.pdu, mid, "-i"+k.in, "-oaper")
		if err != nil {
			t.Errorf("%s: C -i%s of its own %s: %v\n%s", name, k.in, k.out, err, mid)
			continue
		}
		if !bytes.Equal(back, aper) {
			t.Errorf("%s: %s round trip gives APER % x, want % x\n%s", name, k.out, back, aper, mid)
		}
	}
}

func wrRun(t *testing.T, name string, c wrCase) {
	t.Helper()
	aper, err := c.enc()
	if err != nil {
		t.Fatalf("%s: encode: %v", name, err)
	}
	uper, err := c.encU()
	if err != nil {
		t.Fatalf("%s: UPER encode: %v", name, err)
	}
	var jer []byte
	if c.encJ != nil && c.text {
		if jer, err = c.encJ(); err != nil {
			t.Fatalf("%s: JER encode: %v", name, err)
		}
	}
	c.check(t, name, aper, uper, jer)
	wrViaC(t, name, c, aper)
}

func TestWideRealList(t *testing.T) {
	for _, v := range wrValues() {
		in := wr.WrList{v.b, wr.WrR(nil), wrDec("2")}
		in[1] = wrDec("1.5")
		wrRun(t, "list "+v.name, wrCase{
			pdu: "WrList", text: v.text,
			enc: in.Encode, encU: in.EncodeUPER, encJ: in.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				chk := func(codec string, o *wr.WrList, err error) {
					if err != nil || len(*o) != 3 {
						t.Fatalf("%s: %s decode: %v %v", name, codec, o, err)
					}
					for i := range in {
						wrSame(t, name+" "+codec+" element", (*o)[i], in[i])
					}
				}
				o, err := wr.DecodeWrList(aper)
				chk("APER", o, err)
				o, err = wr.DecodeUPERWrList(uper)
				chk("UPER", o, err)
				if jer != nil {
					o, err = wr.DecodeJERWrList(jer)
					chk("JER", o, err)
				}
			},
		})
	}
}

func TestWideRealSeq(t *testing.T) {
	for _, v := range wrValues() {
		opt := wrDec("-4")
		in := &wr.WrSeq{R: v.b, O: &opt, D: wr.WrSeqDDefault, E: wr.WrSeqEDefault, B: v.b, N: 7}
		wrRun(t, "seq "+v.name, wrCase{
			pdu: "WrSeq", text: false,
			enc: in.Encode, encU: in.EncodeUPER, encJ: in.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				chk := func(codec string, o *wr.WrSeq, err error) {
					if err != nil {
						t.Fatalf("%s: %s decode: %v", name, codec, err)
					}
					wrSame(t, name+" "+codec+" r", o.R, in.R)
					wrSame(t, name+" "+codec+" b", o.B, in.B)
					if o.O == nil {
						t.Fatalf("%s: %s lost the OPTIONAL REAL", name, codec)
					}
					wrSame(t, name+" "+codec+" o", *o.O, opt)
					wrSame(t, name+" "+codec+" d", o.D, wr.WrSeqDDefault)
					wrSame(t, name+" "+codec+" e", o.E, wr.WrSeqEDefault)
					if o.N != 7 {
						t.Errorf("%s: %s n = %d", name, codec, o.N)
					}
				}
				o, err := wr.DecodeWrSeq(aper)
				chk("APER", o, err)
				o, err = wr.DecodeUPERWrSeq(uper)
				chk("UPER", o, err)
				if jer != nil {
					o, err = wr.DecodeJERWrSeq(jer)
					chk("JER", o, err)
				}
			},
		})
	}
}

// OPTIONAL absent, DEFAULT values and values that are not the default.
func TestWideRealDefaults(t *testing.T) {
	d := wr.NewWrSeq()
	d.R = []byte{}
	d.B = []byte{}
	aper, err := d.Encode()
	if err != nil {
		t.Fatal(err)
	}
	o, err := wr.DecodeWrSeq(aper)
	if err != nil || o.O != nil {
		t.Fatalf("absent OPTIONAL: %+v, %v", o, err)
	}
	wrSame(t, "default d", o.D, wr.WrSeqDDefault)
	wrSame(t, "default e", o.E, wr.WrSeqEDefault)
	if wrKey(wr.WrSeqDDefault) != "b10:15.E-1" || wrKey(wr.WrSeqEDefault) != "b2:3x2^-1" {
		t.Errorf("default constants %s, %s", wrKey(wr.WrSeqDDefault), wrKey(wr.WrSeqEDefault))
	}
	// the base 2 value 1.5 is not the base 10 DEFAULT 1.5 (X.680 21.3 NOTE)
	x := wr.NewWrSeq()
	x.R, x.B = []byte{}, []byte{}
	x.D = rt.RealFromFloat64(1.5)
	x.E = wrDec("1.5")
	aper2, err := x.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if bytes.Equal(aper, aper2) {
		t.Errorf("the base 2 value 1.5 and the base 10 value 1.5 encode alike: % x", aper)
	}
	o2, err := wr.DecodeWrSeq(aper2)
	if err != nil {
		t.Fatal(err)
	}
	wrSame(t, "d base 2", o2.D, rt.RealFromFloat64(1.5))
	wrSame(t, "e base 10", o2.E, wrDec("1.5"))
	if bin := wrConverter(); bin != "" {
		derA, _ := wrConv(t, bin, "WrSeq", aper, "-iaper", "-oder")
		derB, _ := wrConv(t, bin, "WrSeq", aper2, "-iaper", "-oder")
		if len(derA) >= len(derB) {
			t.Errorf("DER of the defaults (% x) is not shorter than of the other values (% x)", derA, derB)
		}
	}
	// the DEFAULT beyond a double
	b := wr.NewWrBig()
	b.X = []byte{}
	aperB, err := b.Encode()
	if err != nil {
		t.Fatal(err)
	}
	ob, err := wr.DecodeWrBig(aperB)
	if err != nil {
		t.Fatal(err)
	}
	wrSame(t, "WrBig d", ob.D, wr.WrBigDDefault)
	if wrKey(wr.WrBigDDefault) != "b10:12345678901234567890123456789.E401" {
		t.Errorf("WrBig default key %s", wrKey(wr.WrBigDDefault))
	}
	if bin := wrConverter(); bin != "" {
		if re, err := wrConv(t, bin, "WrBig", aperB, "-iaper", "-oaper"); err != nil || !bytes.Equal(re, aperB) {
			t.Errorf("WrBig C APER % x != % x (%v)", re, aperB, err)
		}
		der, _ := wrConv(t, bin, "WrBig", aperB, "-iaper", "-oder")
		if len(der) > 8 {
			t.Errorf("WrBig DER holds the DEFAULT: % x", der)
		}
	}
}

func TestWideRealChoiceSetExt(t *testing.T) {
	for _, v := range wrValues() {
		v := v
		ch := &wr.WrCh{Present: wr.WrChPrR, R: &v.b}
		wrRun(t, "choice "+v.name, wrCase{
			pdu: "WrCh", text: v.text,
			enc: ch.Encode, encU: ch.EncodeUPER, encJ: ch.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrCh(aper)
				if err != nil || o.Present != wr.WrChPrR {
					t.Fatalf("%s: %+v %v", name, o, err)
				}
				wrSame(t, name, *o.R, v.b)
				if jer != nil {
					o, err = wr.DecodeJERWrCh(jer)
					if err != nil || o.Present != wr.WrChPrR {
						t.Fatalf("%s: JER %+v %v", name, o, err)
					}
					wrSame(t, name+" JER", *o.R, v.b)
				}
			},
		})
		// a CHOICE alternative that is a SEQUENCE with REAL members
		sq := wr.NewWrSeq()
		sq.R, sq.B = v.b, v.b
		cs := &wr.WrCh{Present: wr.WrChPrS, S: sq}
		wrRun(t, "choice seq "+v.name, wrCase{
			pdu: "WrCh", text: false, // the DEFAULT e is a base 2 value, which text cannot hold
			enc: cs.Encode, encU: cs.EncodeUPER, encJ: cs.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrCh(aper)
				if err != nil || o.Present != wr.WrChPrS {
					t.Fatalf("%s: %+v %v", name, o, err)
				}
				wrSame(t, name, o.S.R, v.b)
			},
		})
		// SET, SET OF, nested lists, extension additions
		st := &wr.WrSet{R: v.b, N: 3}
		wrRun(t, "set "+v.name, wrCase{
			pdu: "WrSet", text: v.text,
			enc: st.Encode, encU: st.EncodeUPER, encJ: st.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrSet(aper)
				if err != nil || o.N != 3 {
					t.Fatalf("%s: %+v %v", name, o, err)
				}
				wrSame(t, name, o.R, v.b)
			},
		})
		so := wr.WrSetOf{v.b, wrDec("2")}
		wrRun(t, "setof "+v.name, wrCase{
			pdu: "WrSetOf", text: v.text,
			enc: so.Encode, encU: so.EncodeUPER, encJ: so.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrSetOf(aper)
				if err != nil || len(*o) != 2 {
					t.Fatalf("%s: %v %v", name, o, err)
				}
				// a SET OF is sorted by its encodings: either order
				if wrKey((*o)[0]) != wrKey(v.b) {
					wrSame(t, name+" swapped", (*o)[1], v.b)
				} else {
					wrSame(t, name, (*o)[0], v.b)
				}
			},
		})
		y := wrDec("-7.25")
		inl := &wr.WrInl{L: wr.WrInlL{v.b, v.b}, M: wr.WrInlM{X: v.b, Y: &y}}
		wrRun(t, "inline "+v.name, wrCase{
			pdu: "WrInl", text: v.text,
			enc: inl.Encode, encU: inl.EncodeUPER, encJ: inl.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrInl(aper)
				if err != nil || len(o.L) != 2 || o.M.Y == nil {
					t.Fatalf("%s: %+v %v", name, o, err)
				}
				wrSame(t, name+" l", o.L[1], v.b)
				wrSame(t, name+" x", o.M.X, v.b)
				wrSame(t, name+" y", *o.M.Y, y)
			},
		})
		s := wrDec("0.5")
		ext := &wr.WrExt{A: 2, R: &v.b, Ext1: &wr.WrExtExt1{S: &s}}
		wrRun(t, "ext "+v.name, wrCase{
			pdu: "WrExt", text: v.text,
			enc: ext.Encode, encU: ext.EncodeUPER, encJ: ext.EncodeJER,
			check: func(t *testing.T, name string, aper, uper, jer []byte) {
				o, err := wr.DecodeWrExt(aper)
				if err != nil || o.R == nil || o.Ext1 == nil || o.Ext1.S == nil {
					t.Fatalf("%s: %+v %v", name, o, err)
				}
				wrSame(t, name+" r", *o.R, v.b)
				wrSame(t, name+" s", *o.Ext1.S, s)
			},
		})
	}
}

// A REAL a constraint narrows to a float or a double stays float32 / float64.
func TestWideRealNarrow(t *testing.T) {
	var _ float32 = wr.WrNarrow{}.F
	var _ float64 = wr.WrNarrow{}.G
	var _ []byte = wr.WrNarrow{}.R
	in := &wr.WrNarrow{F: 1.5, G: 0.1, R: wrDec("0.1")}
	wrRun(t, "narrow", wrCase{
		pdu: "WrNarrow", text: true,
		enc: in.Encode, encU: in.EncodeUPER, encJ: in.EncodeJER,
		check: func(t *testing.T, name string, aper, uper, jer []byte) {
			o, err := wr.DecodeWrNarrow(aper)
			if err != nil || o.F != 1.5 || o.G != 0.1 {
				t.Fatalf("%s: %+v %v", name, o, err)
			}
			wrSame(t, name, o.R, in.R)
		},
	})
	// REAL constrained to base 10 / base 2: a value of the other base is refused
	if _, err := (&wr.WrB10{R: wrDec("1.5")}).Encode(); err != nil {
		t.Errorf("WrB10 base 10: %v", err)
	}
	if _, err := (&wr.WrB2{R: rt.RealFromFloat64(1.5)}).Encode(); err != nil {
		t.Errorf("WrB2 base 2: %v", err)
	}
	if _, err := (&wr.WrB10{R: rt.RealFromFloat64(1.5)}).Encode(); !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("WrB10 base 2 value: %v, want a constraint error", err)
	}
	if _, err := (&wr.WrB2{R: wrDec("1.5")}).Encode(); !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("WrB2 base 10 value: %v, want a constraint error", err)
	}
}

func TestWideRealHelpers(t *testing.T) {
	for _, f := range []float64{0, 1, -1, 1.5, 0.1, math.Pi, 1e300, 5e-324, math.MaxFloat64, -123456.789e-100} {
		b := rt.RealFromFloat64(f)
		g, err := rt.RealToFloat64(b)
		if err != nil || g != f {
			t.Errorf("float64 %g: % x -> %g, %v", f, b, g, err)
		}
	}
	if b := rt.RealFromFloat64(1.5); !bytes.Equal(b, []byte{0x80, 0xff, 0x03}) {
		t.Errorf("1.5 is % x", b)
	}
	if b := wrDec("1.5"); !bytes.Equal(b, append([]byte{0x03}, "15.E-1"...)) {
		t.Errorf("decimal 1.5 is % x", b)
	}
	for _, s := range []string{"1.5", "-0.001", "100", "1e5", "0.000"} {
		g, err := rt.RealToFloat64(wrDec(s))
		if err != nil {
			t.Errorf("%s: %v", s, err)
		}
		_ = g
	}
	if g, _ := rt.RealToFloat64(wrDec("1.5")); g != 1.5 {
		t.Errorf("decimal 1.5 reads as %g", g)
	}
	if g, _ := rt.RealToFloat64(wrDec("-0")); !math.Signbit(g) || g != 0 {
		t.Errorf("-0 reads as %g", g)
	}
	if _, err := rt.RealFromDecimal("x"); err == nil {
		t.Errorf("RealFromDecimal accepts x")
	}
	if !reflect.DeepEqual(rt.RealFromBase2(big.NewInt(12), 1), rt.RealFromBase2(big.NewInt(3), 3)) {
		t.Errorf("RealFromBase2 does not take an odd mantissa")
	}
}

// Tables whose id has a REAL member or is a REAL: the base 10 value and the
// base 2 value of one number are two ids (X.680 21.3 NOTE) and each selects
// its own row from Go, as in C; plus zero and minus zero are two ids.
func TestWideRealTableIds(t *testing.T) {
	tr, fl := true, false
	n3 := int64(3)
	b10, b2 := wrDec("1.5"), rt.RealFromFloat64(1.5)
	pinf := rt.RealFromFloat64(math.Inf(1))
	mz := rt.RealFromFloat64(math.Copysign(0, -1))
	bin := wrConverter()
	type pdu struct {
		name string
		enc  func() ([]byte, error)
		dec  func([]byte) (int, error) // the Present of the Value
		want int
	}
	cases := []pdu{
		{"WrT dec", (&wr.WrT{Id: wr.WrIdRec{A: 1, R: b10}, Value: wr.WrTValue{Present: wr.WrTValuePrBOOLEAN, BOOLEAN: &tr}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrT(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTValuePrBOOLEAN)},
		{"WrT b2", (&wr.WrT{Id: wr.WrIdRec{A: 1, R: b2}, Value: wr.WrTValue{Present: wr.WrTValuePrNULL}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrT(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTValuePrNULL)},
		{"WrT +0", (&wr.WrT{Id: wr.WrIdRec{A: 2, R: []byte{}}, Value: wr.WrTValue{Present: wr.WrTValuePrINTEGER09, INTEGER09: &n3}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrT(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTValuePrINTEGER09)},
		{"WrT -0", (&wr.WrT{Id: wr.WrIdRec{A: 2, R: mz}, Value: wr.WrTValue{Present: wr.WrTValuePrBOOLEAN, BOOLEAN: &fl}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrT(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTValuePrBOOLEAN)},
		{"WrT +INF", (&wr.WrT{Id: wr.WrIdRec{A: 3, R: pinf}, Value: wr.WrTValue{Present: wr.WrTValuePrINTEGER09, INTEGER09: &n3}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrT(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTValuePrINTEGER09)},
		{"WrTC dec", (&wr.WrTC{Id: wr.WrIdCh{Present: wr.WrIdChPrR, R: &b10}, Value: wr.WrTCValue{Present: wr.WrTCValuePrBOOLEAN, BOOLEAN: &tr}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTC(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTCValuePrBOOLEAN)},
		{"WrTC b2", (&wr.WrTC{Id: wr.WrIdCh{Present: wr.WrIdChPrR, R: &b2}, Value: wr.WrTCValue{Present: wr.WrTCValuePrNULL}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTC(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTCValuePrNULL)},
		{"WrTS dec", (&wr.WrTS{Id: wr.WrIdLs{b10, wrDec("2")}, Value: wr.WrTSValue{Present: wr.WrTSValuePrBOOLEAN, BOOLEAN: &tr}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTS(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTSValuePrBOOLEAN)},
		{"WrTS b2", (&wr.WrTS{Id: wr.WrIdLs{b2, wrDec("2")}, Value: wr.WrTSValue{Present: wr.WrTSValuePrNULL}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTS(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTSValuePrNULL)},
		{"WrTP dec", (&wr.WrTP{Id: b10, Value: wr.WrTPValue{Present: wr.WrTPValuePrBOOLEAN, BOOLEAN: &tr}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTP(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTPValuePrBOOLEAN)},
		{"WrTP b2", (&wr.WrTP{Id: b2, Value: wr.WrTPValue{Present: wr.WrTPValuePrNULL}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTP(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTPValuePrNULL)},
		{"WrTP 0", (&wr.WrTP{Id: []byte{}, Value: wr.WrTPValue{Present: wr.WrTPValuePrINTEGER09, INTEGER09: &n3}}).Encode,
			func(b []byte) (int, error) { o, err := wr.DecodeWrTP(b); return wrPr(o, err, func() int { return int(o.Value.Present) }) }, int(wr.WrTPValuePrINTEGER09)},
	}
	for _, c := range cases {
		b, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		got, err := c.dec(b)
		if err != nil || got != c.want {
			t.Errorf("%s: decoded Present %d, %v, want %d", c.name, got, err, c.want)
		}
		if bin != "" {
			pdu := strings.Fields(c.name)[0]
			if re, err := wrConv(t, bin, pdu, b, "-iaper", "-oaper"); err != nil || !bytes.Equal(re, b) {
				t.Errorf("%s: C re-encodes % x as % x (%v)", c.name, b, re, err)
			}
		}
	}
	// the value of the other base is another row: with its type it is refused
	_, err := (&wr.WrT{Id: wr.WrIdRec{A: 1, R: b10}, Value: wr.WrTValue{Present: wr.WrTValuePrNULL}}).Encode()
	if !errors.Is(err, rt.ErrIOCMismatch) {
		t.Errorf("WrT base 10 id with the base 2 row's type: %v, want ErrIOCMismatch", err)
	}
	_, err = (&wr.WrT{Id: wr.WrIdRec{A: 1, R: b2}, Value: wr.WrTValue{Present: wr.WrTValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	if !errors.Is(err, rt.ErrIOCMismatch) {
		t.Errorf("WrT base 2 id with the base 10 row's type: %v, want ErrIOCMismatch", err)
	}
	_, err = (&wr.WrT{Id: wr.WrIdRec{A: 2, R: mz}, Value: wr.WrTValue{Present: wr.WrTValuePrINTEGER09, INTEGER09: &n3}}).Encode()
	if !errors.Is(err, rt.ErrIOCMismatch) {
		t.Errorf("WrT -0 with the +0 row's type: %v, want ErrIOCMismatch", err)
	}
	_, err = (&wr.WrTP{Id: b2, Value: wr.WrTPValue{Present: wr.WrTPValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	if !errors.Is(err, rt.ErrIOCMismatch) {
		t.Errorf("WrTP base 2 id with the base 10 row's type: %v, want ErrIOCMismatch", err)
	}
	// an id in no row
	_, err = (&wr.WrTP{Id: wrDec("2.5"), Value: wr.WrTPValue{Present: wr.WrTPValuePrNULL}}).Encode()
	if !errors.Is(err, rt.ErrIOCUnknown) {
		t.Errorf("WrTP id in no row: %v, want ErrIOCUnknown", err)
	}
}

func wrPr[T any](o *T, err error, f func() int) (int, error) {
	if err != nil {
		return 0, err
	}
	return f(), nil
}

// Mandatory extension additions (pointers in Go), INTEGER members wider than
// int64 and a CHOICE alternative named `present` (tests/e2e/extwide.asn).
// Copied into the generated module by tests/run-e2e.sh together with
// seqof_test.go (the siCase helpers) and default_test.go (the converter
// helpers).
//
// Per case of ewCases: Go APER == the C converter's APER of the same value
// written as XER, Go's decode gives the value back, and the converter's XER of
// the Go APER is the given XER. The "old version" tests decode bytes produced
// by the C converter from a value of ExtOld, the type before b and c existed.
package e2e

import (
	"bytes"
	"math"
	"testing"

	ew "asn1cgo.test/go/extwide"
)

func ewCases() []siCase {
	var cs []siCase
	add := func(c siCase) { cs = append(cs, c) }
	u64 := func(v uint64) *uint64 { return &v }
	i64 := func(v int64) *int64 { return &v }
	bp := siPtr[bool]
	bl := siBool
	el := func(name string, inner ...string) string {
		s := "<" + name + ">"
		for _, i := range inner {
			s += i
		}
		return s + "</" + name + ">"
	}
	wrap := el
	u := func(v uint64) string { return utoa(v) }

	// ---- AC1: mandatory extension additions ----
	nw := func(name string, v *ew.ExtNew, parts ...string) {
		add(siMk(name, "ExtNew", wrap("ExtNew", parts...), v, ew.DecodeExtNew))
	}
	// both additions absent: what an old sender produces; the C encoder
	// treats a NULL addition as absent
	nw("extnew-none", &ew.ExtNew{A: 2}, el("a", "2"))
	nw("extnew-b", &ew.ExtNew{A: 0, B: bp(true)}, el("a", "0"), el("b", bl(true)))
	nw("extnew-c", &ew.ExtNew{A: 3, C: i64(7)}, el("a", "3"), el("c", "7"))
	nw("extnew-bc", &ew.ExtNew{A: 1, B: bp(false), C: i64(5)}, el("a", "1"), el("b", bl(false)), el("c", "5"))

	mx := func(name string, v *ew.ExtMix, parts ...string) {
		add(siMk(name, "ExtMix", wrap("ExtMix", parts...), v, ew.DecodeExtMix))
	}
	d := []byte{0xAB, 0xCD}
	mx("extmix-none", &ew.ExtMix{A: 1}, el("a", "1"))
	mx("extmix-d", &ew.ExtMix{A: 1, D: &d}, el("a", "1"), el("d", "ABCD"))
	mx("extmix-c", &ew.ExtMix{A: 2, C: i64(0)}, el("a", "2"), el("c", "0"))
	mx("extmix-bcd", &ew.ExtMix{A: 3, B: bp(true), C: i64(7), D: &d},
		el("a", "3"), el("b", bl(true)), el("c", "7"), el("d", "ABCD"))

	// a DEFAULT addition is a plain value; a mandatory one next to it a pointer
	df := func(name string, v *ew.ExtDef, parts ...string) {
		add(siMk(name, "ExtDef", wrap("ExtDef", parts...), v, ew.DecodeExtDef))
	}
	// the C XER writer spells out a DEFAULT member
	df("extdef-default", &ew.ExtDef{A: 1, B: ew.ExtDefBDefault}, el("a", "1"), el("b", bl(true)))
	df("extdef-b", &ew.ExtDef{A: 1, B: false}, el("a", "1"), el("b", bl(false)))
	df("extdef-c", &ew.ExtDef{A: 0, B: true, C: i64(4)}, el("a", "0"), el("b", bl(true)), el("c", "4"))
	df("extdef-bc", &ew.ExtDef{A: 0, B: false, C: i64(4)}, el("a", "0"), el("b", bl(false)), el("c", "4"))

	// ---- AC2: INTEGER_t members (range 0..2^40-1, uint64 in Go) ----
	wm := func(name string, v *ew.WideMem, parts ...string) {
		add(siMk(name, "WideMem", wrap("WideMem", parts...), v, ew.DecodeWideMem))
	}
	wideVals := []struct {
		n string
		v uint64
	}{{"0", 0}, {"2", 2}, {"2p32", 1 << 32}, {"max", 1<<40 - 1}}
	for _, x := range wideVals {
		wm("widemem-"+x.n, &ew.WideMem{A: x.v, C: true}, el("a", u(x.v)), el("c", bl(true)))
		wm("widemem-opt-"+x.n, &ew.WideMem{A: 1, B: u64(x.v), C: false},
			el("a", "1"), el("b", u(x.v)), el("c", bl(false)))
	}
	wm("widemem-both-max", &ew.WideMem{A: 1<<40 - 1, B: u64(1<<40 - 1), C: true},
		el("a", u(1<<40-1)), el("b", u(1<<40-1)), el("c", bl(true)))

	wa := func(name string, v *ew.WideAlt, inner string) {
		add(siMk(name, "WideAlt", wrap("WideAlt", inner), v, ew.DecodeWideAlt))
	}
	for _, x := range wideVals {
		wa("widealt-a-"+x.n, &ew.WideAlt{Present: ew.WideAltPrA, A: u64(x.v)}, el("a", u(x.v)))
	}
	wa("widealt-b", &ew.WideAlt{Present: ew.WideAltPrB, B: bp(true)}, el("b", bl(true)))

	add(siMk("widelist-3", "WideList",
		wrap("WideList", "<INTEGER>0</INTEGER>", "<INTEGER>"+u(1<<32)+"</INTEGER>", "<INTEGER>"+u(1<<40-1)+"</INTEGER>"),
		&ew.WideList{0, 1 << 32, 1<<40 - 1}, ew.DecodeWideList))
	add(siMk("wideinseq", "WideInSeq",
		wrap("WideInSeq", el("l", "<INTEGER>"+u(1<<40-1)+"</INTEGER>", "<INTEGER>2</INTEGER>"), el("x", el("p", u(1<<32)))),
		&ew.WideInSeq{L: ew.WideInSeqL{1<<40 - 1, 2}, X: ew.WideInSeqX{Present: ew.WideInSeqXPrP, P: u64(1 << 32)}},
		ew.DecodeWideInSeq))

	// ---- AC2: the full uint64 range, the cases the C codec can encode ----
	add(siMk("u64opt-absent", "U64Opt", wrap("U64Opt", el("a", bl(true))), &ew.U64Opt{A: true}, ew.DecodeU64Opt))
	add(siMk("u64opt-absent-false", "U64Opt", wrap("U64Opt", el("a", bl(false))), &ew.U64Opt{A: false}, ew.DecodeU64Opt))
	add(siMk("u64alt-b", "U64Alt", wrap("U64Alt", el("b", bl(true))), &ew.U64Alt{Present: ew.U64AltPrB, B: bp(true)}, ew.DecodeU64Alt))

	// ---- AC3: a CHOICE alternative named present ----
	pc := func(name string, v *ew.PresChoice, inner string) {
		add(siMk(name, "PresChoice", wrap("PresChoice", inner), v, ew.DecodePresChoice))
	}
	pc("preschoice-present-0", &ew.PresChoice{Present: ew.PresChoicePrPresent, PresentAlt: i64(0)}, el("present", "0"))
	pc("preschoice-present-3", &ew.PresChoice{Present: ew.PresChoicePrPresent, PresentAlt: i64(3)}, el("present", "3"))
	pc("preschoice-b", &ew.PresChoice{Present: ew.PresChoicePrB, B: bp(false)}, el("b", bl(false)))
	pa := func(name string, v *ew.PresSeqAlt, inner string) {
		add(siMk(name, "PresSeqAlt", wrap("PresSeqAlt", inner), v, ew.DecodePresSeqAlt))
	}
	pa("pressegalt-b", &ew.PresSeqAlt{Present: ew.PresSeqAltPrB, B: bp(true)}, el("b", bl(true)))
	pa("pressegalt-present", &ew.PresSeqAlt{Present: ew.PresSeqAltPrPresent, PresentAlt: &ew.PresSeqAltPresent{Q: 2}},
		el("present", el("q", "2")))
	return cs
}

func utoa(v uint64) string {
	if v == 0 {
		return "0"
	}
	var b []byte
	for ; v > 0; v /= 10 {
		b = append([]byte{byte('0' + v%10)}, b...)
	}
	return string(b)
}

func TestExtWideRoundTrip(t *testing.T) {
	for _, c := range ewCases() {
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

func TestExtWideCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range ewCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if re, ok := siConv(t, bin, c, aper, "-iaper", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, aper)
		}
		xer, ok := siConv(t, bin, c, aper, "-iaper", "-oxer")
		if !ok {
			continue
		}
		if got := bsXML(xer); siSelfClose(got) != siSelfClose(c.xer) {
			t.Errorf("%s: C XER = %s, want %s", c.name, got, c.xer)
		}
		if re, ok := siConv(t, bin, c, xer, "-ixer", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: XER round trip -> APER % x != Go % x", c.name, re, aper)
		}
	}
}

// A nil mandatory extension addition is encoded as absent: the same bytes as a
// value of the version that predates the addition, and no error (this is what
// the C runtime does with a NULL pointer, SEQUENCE__handle_extensions).
func TestExtNilMandatoryAddition(t *testing.T) {
	for a := int64(0); a <= 3; a++ {
		newB, err := (&ew.ExtNew{A: a}).Encode()
		if err != nil {
			t.Fatalf("a=%d: Encode of nil additions: %v", a, err)
		}
		oldB, err := (&ew.ExtOld{A: a}).Encode()
		if err != nil {
			t.Fatal(err)
		}
		if !bytes.Equal(newB, oldB) {
			t.Errorf("a=%d: ExtNew{A} = % x, ExtOld{A} = % x", a, newB, oldB)
		}
	}
}

// Bytes produced by the C converter from an ExtOld value (an older sender)
// decode into the newer type with the additions nil, in every type that
// extends it.
func TestExtOldVersionDecode(t *testing.T) {
	bin := converter(t)
	for a := int64(0); a <= 3; a++ {
		c := siCase{name: "extold-" + itoa(a), pdu: "ExtOld"}
		old, ok := siConv(t, bin, c, []byte("<ExtOld><a>"+itoa(a)+"</a></ExtOld>"), "-ixer", "-oaper")
		if !ok {
			continue
		}
		n, err := ew.DecodeExtNew(old)
		if err != nil {
			t.Errorf("a=%d: DecodeExtNew(% x): %v", a, old, err)
		} else if want := (&ew.ExtNew{A: a}); !equalExt(n, want) {
			t.Errorf("a=%d: ExtNew = %+v, want %+v", a, n, want)
		}
		m, err := ew.DecodeExtMix(old)
		if err != nil {
			t.Errorf("a=%d: DecodeExtMix: %v", a, err)
		} else if m.A != a || m.B != nil || m.C != nil || m.D != nil {
			t.Errorf("a=%d: ExtMix = %+v", a, m)
		}
		df, err := ew.DecodeExtDef(old)
		if err != nil {
			t.Errorf("a=%d: DecodeExtDef: %v", a, err)
		} else if df.A != a || df.B != ew.ExtDefBDefault || df.C != nil {
			t.Errorf("a=%d: ExtDef = %+v (B must be its DEFAULT, C nil)", a, df)
		}
	}
}

func equalExt(a, b *ew.ExtNew) bool {
	return a.A == b.A && a.B == nil && b.B == nil && a.C == nil && b.C == nil
}

// The full uint64 range: INTEGER (0..2^64-1) encodes in every value. The C
// converter's XER input cannot be used to build the reference for values
// >= 2^63 (its XER decoder models INTEGER on a signed 64-bit), so the C
// codec is checked on the Go bytes instead: converter APER -> APER must give
// them back unchanged, and the Go decode must give the value back.
func TestU64RangeMatchesC(t *testing.T) {
	bin := converter(t)
	for _, v := range []uint64{0, 5, 1 << 63, 1<<63 + 5, math.MaxUint64} {
		b := utoa(v)
		vv := v
		check := func(name, pdu string, aper []byte, err error) {
			t.Helper()
			if err != nil {
				t.Errorf("%s %s: encode: %v", name, b, err)
				return
			}
			if re := convPDU(t, bin, pdu, aper, "-iaper", "-oaper"); !bytes.Equal(re, aper) {
				t.Errorf("%s %s: C APER round trip % x, Go % x", name, b, re, aper)
			}
		}
		aper, err := (&ew.U64Mem{A: v}).Encode()
		check("U64Mem", "U64Mem", aper, err)
		if err == nil {
			if d, err := ew.DecodeU64Mem(aper); err != nil || d.A != v {
				t.Errorf("U64Mem %s: decode: %+v, %v", b, d, err)
			}
		}
		aper, err = (&ew.U64Opt{A: true, B: &vv}).Encode()
		check("U64Opt", "U64Opt", aper, err)
		if err == nil {
			if d, err := ew.DecodeU64Opt(aper); err != nil || d.B == nil || *d.B != v {
				t.Errorf("U64Opt %s: decode: %+v, %v", b, d, err)
			}
		}
		aper, err = (&ew.U64Alt{Present: ew.U64AltPrA, A: &vv}).Encode()
		check("U64Alt", "U64Alt", aper, err)
		if err == nil {
			if d, err := ew.DecodeU64Alt(aper); err != nil || d.A == nil || *d.A != v {
				t.Errorf("U64Alt %s: decode: %+v, %v", b, d, err)
			}
		}
	}
}

// TestExtWideNamedSigned: a NAMED wide INTEGER type with a negative lower
// bound (int64 in Go, INTEGER_t in C) round-trips negative values wherever it
// is referenced, and encodes like the same range written inline; a named
// unsigned wide type still round-trips its full range.
func TestExtWideNamedSigned(t *testing.T) {
	const lo, hi = -1099511627776, 1099511627775
	for _, v := range []int64{0, 1, -1, -5, lo, hi, lo + 1, hi - 1} {
		s := ew.SWide(v)
		u := ew.UWide(uint64(v) & 0xFFFFFFFFFF)
		m := &ew.SWideMem{A: s, B: &s, C: v, U: u, V: &u}
		b, err := m.Encode()
		if err != nil {
			t.Errorf("SWideMem %d: encode: %v", v, err)
			continue
		}
		d, err := ew.DecodeSWideMem(b)
		if err != nil {
			t.Errorf("SWideMem %d: decode % x: %v", v, b, err)
			continue
		}
		if d.A != s || d.B == nil || *d.B != s || d.C != v || d.U != u || d.V == nil || *d.V != u {
			t.Errorf("SWideMem %d: got %+v (b=%v v=%v)", v, d, d.B, d.V)
		}
		// a and c share the range: their APER bytes must be identical, so
		// re-encoding with a and c swapped gives the same message.
		m2 := &ew.SWideMem{A: ew.SWide(m.C), B: m.B, C: int64(m.A), U: u, V: &u}
		if b2, err := m2.Encode(); err != nil || !bytes.Equal(b, b2) {
			t.Errorf("SWideMem %d: named vs inline encoding differ: % x / % x (%v)", v, b, b2, err)
		}

		l := ew.SWideList{s, ew.SWide(-v), s}
		if lo == v {
			l[1] = ew.SWide(hi)
		}
		lb, err := l.Encode()
		if err != nil {
			t.Errorf("SWideList %d: encode: %v", v, err)
		} else if ld, err := ew.DecodeSWideList(lb); err != nil || len(*ld) != 3 || (*ld)[0] != l[0] || (*ld)[1] != l[1] {
			t.Errorf("SWideList %d: decode % x: %v %v", v, lb, ld, err)
		}

		for _, a := range []*ew.SWideAlt{
			{Present: ew.SWideAltPrA, A: &s},
			{Present: ew.SWideAltPrU, U: &u},
		} {
			ab, err := a.Encode()
			if err != nil {
				t.Errorf("SWideAlt %d/%d: encode: %v", v, a.Present, err)
				continue
			}
			ad, err := ew.DecodeSWideAlt(ab)
			if err != nil || ad.Present != a.Present ||
				(a.A != nil && *ad.A != *a.A) || (a.U != nil && *ad.U != *a.U) {
				t.Errorf("SWideAlt %d/%d: decode % x: %+v %v", v, a.Present, ab, ad, err)
			}
		}
	}
}

// AC5: an extensible INTEGER constraint (0..10, ...) lets a value outside the
// root through the C constraint check, which Decode and DecodeUPER run: X.691
// encodes such a value as an extension value. A non-extensible INTEGER (0..10)
// still refuses it.
func TestExtWideExtensibleInteger(t *testing.T) {
	i64 := func(v int64) *int64 { return &v }
	vals := []int64{0, 10, 11, 100, -1000, 70000}
	for _, v := range vals {
		in := &ew.ExtInt{A: v, B: i64(v), C: v, D: 7}
		// C is (-5..5, ..., 20..30): the root is -5..5
		a, err := in.Encode()
		if err != nil {
			t.Fatalf("APER encode of %d: %v", v, err)
		}
		out, err := ew.DecodeExtInt(a)
		if err != nil {
			t.Fatalf("APER decode of %d: %v", v, err)
		}
		if out.A != v || out.B == nil || *out.B != v || out.C != v || out.D != 7 {
			t.Errorf("APER round trip of %d: got %+v", v, out)
		}
		u, err := in.EncodeUPER()
		if err != nil {
			t.Fatalf("UPER encode of %d: %v", v, err)
		}
		out, err = ew.DecodeUPERExtInt(u)
		if err != nil {
			t.Fatalf("UPER decode of %d: %v", v, err)
		}
		if out.A != v || out.B == nil || *out.B != v || out.C != v || out.D != 7 {
			t.Errorf("UPER round trip of %d: got %+v", v, out)
		}
	}
	l := ew.ExtIntList{3, 100, -7}
	a, err := l.Encode()
	if err != nil {
		t.Fatalf("list encode: %v", err)
	}
	if lo, err := ew.DecodeExtIntList(a); err != nil || len(*lo) != 3 || (*lo)[1] != 100 {
		t.Errorf("list round trip: %v %v", lo, err)
	}
	// the non-extensible member keeps refusing a value outside 0..10
	for _, v := range []int64{11, 100, -1} {
		bad := &ew.ExtInt{A: 1, C: 0, D: v}
		if _, err := bad.Encode(); err == nil {
			t.Errorf("APER encode accepted D=%d", v)
		}
		if _, err := bad.EncodeUPER(); err == nil {
			t.Errorf("UPER encode accepted D=%d", v)
		}
	}
}

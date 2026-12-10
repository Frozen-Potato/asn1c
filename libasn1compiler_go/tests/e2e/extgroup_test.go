// "[[ ]]" extension addition groups (tests/e2e/extgroup.asn): each group is an
// optional nested struct, Ext<N> *<T>Ext<N>. Copied into the generated module
// by tests/run-e2e.sh together with seqof_test.go (the siCase helpers)
// and default_test.go (the converter helpers). In XER the components of a
// group are written as elements of the SEQUENCE holding it.
//
// Per case of egCases: Go APER == the C converter's APER of the same value
// written as XER, Go's decode gives the value back, and the converter's XER of
// the Go APER is the given XER. The "old version" tests decode bytes produced
// by the C converter from a value of GrpOld, the type before any group existed.
package e2e

import (
	"bytes"
	"fmt"
	"reflect"
	"testing"

	eg "asn1cgo.test/go/extgroup"
)

func egCases() []siCase {
	var cs []siCase
	add := func(c siCase) { cs = append(cs, c) }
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
	// the components of a [[ ]] group are elements of the SEQUENCE itself
	// in XER (X.693), with no element of the group's own
	grp := func(inner ...string) string {
		s := ""
		for _, i := range inner {
			s += i
		}
		return s
	}

	one := func(name string, v *eg.GrpOne, parts ...string) {
		add(siMk(name, "GrpOne", el("GrpOne", parts...), v, eg.DecodeGrpOne))
	}
	one("one-absent", &eg.GrpOne{A: 2}, el("a", "2"))
	one("one-present", &eg.GrpOne{A: 1, Ext1: &eg.GrpOneExt1{B: true, C: 5}},
		el("a", "1"), grp(el("b", bl(true)), el("c", "5")))
	one("one-present-zero", &eg.GrpOne{A: 0, Ext1: &eg.GrpOneExt1{B: false, C: 0}},
		el("a", "0"), grp(el("b", bl(false)), el("c", "0")))

	mu := func(name string, v *eg.GrpMulti, parts ...string) {
		add(siMk(name, "GrpMulti", el("GrpMulti", parts...), v, eg.DecodeGrpMulti))
	}
	mu("multi-none", &eg.GrpMulti{A: 3}, el("a", "3"))
	mu("multi-1", &eg.GrpMulti{A: 3, Ext1: &eg.GrpMultiExt1{B: true}},
		el("a", "3"), grp(el("b", bl(true))))
	mu("multi-2", &eg.GrpMulti{A: 3, Ext2: &eg.GrpMultiExt2{C: true}},
		el("a", "3"), grp(el("c", bl(true))))
	mu("multi-2-opt", &eg.GrpMulti{A: 3, Ext2: &eg.GrpMultiExt2{C: false, D: i64(6)}},
		el("a", "3"), grp(el("c", bl(false)), el("d", "6")))
	mu("multi-both", &eg.GrpMulti{A: 0, Ext1: &eg.GrpMultiExt1{B: false}, Ext2: &eg.GrpMultiExt2{C: true, D: i64(0)}},
		el("a", "0"), grp(el("b", bl(false))), grp(el("c", bl(true)), el("d", "0")))

	mx := func(name string, v *eg.GrpMixed, parts ...string) {
		add(siMk(name, "GrpMixed", el("GrpMixed", parts...), v, eg.DecodeGrpMixed))
	}
	mx("mixed-none", &eg.GrpMixed{A: 1}, el("a", "1"))
	mx("mixed-plain", &eg.GrpMixed{A: 1, X: bp(true), Y: i64(3), Z: bp(false)},
		el("a", "1"), el("x", bl(true)), el("y", "3"), el("z", bl(false)))
	mx("mixed-ext1", &eg.GrpMixed{A: 1, Ext1: &eg.GrpMixedExt1{B: true}},
		el("a", "1"), grp(el("b", bl(true))))
	mx("mixed-ext2", &eg.GrpMixed{A: 1, Ext2: &eg.GrpMixedExt2{C: true, D: bp(false)}},
		el("a", "1"), grp(el("c", bl(true)), el("d", bl(false))))
	mx("mixed-all", &eg.GrpMixed{A: 2, X: bp(false), Ext1: &eg.GrpMixedExt1{B: false}, Y: i64(7),
		Ext2: &eg.GrpMixedExt2{C: false}, Z: bp(true)},
		el("a", "2"), el("x", bl(false)), grp(el("b", bl(false))), el("y", "7"),
		grp(el("c", bl(false))), el("z", bl(true)))
	mx("mixed-y-only", &eg.GrpMixed{A: 0, Y: i64(2)}, el("a", "0"), el("y", "2"))

	in := func(name string, v *eg.GrpInline, parts ...string) {
		add(siMk(name, "GrpInline", el("GrpInline", parts...), v, eg.DecodeGrpInline))
	}
	in("inline-none", &eg.GrpInline{S: eg.GrpInlineS{P: true}}, el("s", el("p", bl(true))))
	in("inline-s1", &eg.GrpInline{S: eg.GrpInlineS{P: false, Ext1: &eg.GrpInlineSExt1{Q: true}}},
		el("s", el("p", bl(false)), grp(el("q", bl(true)))))
	in("inline-s2", &eg.GrpInline{S: eg.GrpInlineS{P: true, Ext2: &eg.GrpInlineSExt2{R: false}}},
		el("s", el("p", bl(true)), grp(el("r", bl(false)))))
	in("inline-o", &eg.GrpInline{S: eg.GrpInlineS{P: true},
		O: &eg.GrpInlineO{P: false, Ext1: &eg.GrpInlineOExt1{Q: 3}}},
		el("s", el("p", bl(true))), el("o", el("p", bl(false)), grp(el("q", "3"))))
	in("inline-all", &eg.GrpInline{
		S: eg.GrpInlineS{P: true, Ext1: &eg.GrpInlineSExt1{Q: false}, Ext2: &eg.GrpInlineSExt2{R: true}},
		O: &eg.GrpInlineO{P: true}, Ext1: &eg.GrpInlineExt1{T: true}},
		el("s", el("p", bl(true)), grp(el("q", bl(false))), grp(el("r", bl(true)))),
		el("o", el("p", bl(true))), grp(el("t", bl(true))))

	df := func(name string, v *eg.GrpDef, parts ...string) {
		add(siMk(name, "GrpDef", el("GrpDef", parts...), v, eg.DecodeGrpDef))
	}
	df("def-absent", &eg.GrpDef{A: 3}, el("a", "3"))
	// A group whose components are all OPTIONAL/DEFAULT and all at their
	// defaults is encoded as an ABSENT group (X.696 16.5.3 + 31.9, X.691 19.5 +
	// 19.9): the APER is 60 (extension bit 0, a=3), where it used to be
	// e0 20 01 00 (group present, its three preamble bits 000). The decoder
	// therefore returns Ext1 nil, which X.680 25.12 makes equal to the group
	// of defaults. The converter writes BASIC-XER, where an absent group has
	// no elements (only CXER, X.693 9.5, writes the DEFAULT components), so
	// the XER is that of def-absent, not <c>4</c><d><true/></d>.
	dd := siMk("def-at-default", "GrpDef", el("GrpDef", el("a", "3")),
		&eg.GrpDef{A: 3, Ext1: &eg.GrpDefExt1{C: eg.GrpDefExt1CDefault, D: eg.GrpDefExt1DDefault}}, eg.DecodeGrpDef)
	dd.dec = func(b []byte) error {
		got, err := eg.DecodeGrpDef(b)
		if err != nil {
			return err
		}
		if want := (&eg.GrpDef{A: 3}); !reflect.DeepEqual(got, want) {
			return fmt.Errorf("decoded %+v, want %+v", got, want)
		}
		return nil
	}
	add(dd)
	df("def-away", &eg.GrpDef{A: 3, Ext1: &eg.GrpDefExt1{B: bp(true), C: 9, D: false}},
		el("a", "3"), grp(el("b", bl(true)), el("c", "9"), el("d", bl(false))))
	df("def-c-away", &eg.GrpDef{A: 0, Ext1: &eg.GrpDefExt1{C: 0, D: true}},
		el("a", "0"), grp(el("c", "0"), el("d", bl(true))))

	// an extension marker pair: the XER order is the textual one, the
	// addition group before the trailing roots d, e and f
	tl := func(name string, v *eg.GrpTail, parts ...string) {
		add(siMk(name, "GrpTail", el("GrpTail", parts...), v, eg.DecodeGrpTail))
	}
	tl("tail-min", &eg.GrpTail{A: 1, E: true, F: eg.GrpTailFDefault},
		el("a", "1"), el("e", bl(true)), el("f", "4"))
	tl("tail-opt", &eg.GrpTail{A: 2, D: i64(3), E: false, F: 9},
		el("a", "2"), el("d", "3"), el("e", bl(false)), el("f", "9"))
	tl("tail-ext", &eg.GrpTail{A: 0, Ext1: &eg.GrpTailExt1{B: true, C: 5}, E: true, F: eg.GrpTailFDefault},
		el("a", "0"), grp(el("b", bl(true)), el("c", "5")), el("e", bl(true)), el("f", "4"))
	tl("tail-all", &eg.GrpTail{A: 3, Ext1: &eg.GrpTailExt1{B: false, C: 7}, D: i64(0), E: false, F: 0},
		el("a", "3"), grp(el("b", bl(false)), el("c", "7")), el("d", "0"), el("e", bl(false)), el("f", "0"))

	// SEQUENCE { ... } has an extension bit although it has no component
	add(siMk("empty", "GrpEmpty", el("GrpEmpty"), &eg.GrpEmpty{}, eg.DecodeGrpEmpty))
	ei := func(name string, a bool) {
		add(siMk(name, "GrpEmptyIn", el("GrpEmptyIn", el("e"), el("a", bl(a))),
			&eg.GrpEmptyIn{A: a}, eg.DecodeGrpEmptyIn))
	}
	ei("empty-in-true", true)
	ei("empty-in-false", false)
	return cs
}

func TestExtGroupRoundTrip(t *testing.T) {
	for _, c := range egCases() {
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

func TestExtGroupCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range egCases() {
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

// Bytes produced by the C converter from a GrpOld value (a sender that predates
// every group) decode with each group nil, in every type that extends it; a
// DEFAULT member of an absent group stays unreachable (the group is nil).
func TestExtGroupOldVersionDecode(t *testing.T) {
	bin := converter(t)
	for a := int64(0); a <= 3; a++ {
		c := siCase{name: "grpold-" + itoa(a), pdu: "GrpOld"}
		old, ok := siConv(t, bin, c, []byte("<GrpOld><a>"+itoa(a)+"</a></GrpOld>"), "-ixer", "-oaper")
		if !ok {
			continue
		}
		if v, err := eg.DecodeGrpOne(old); err != nil || v.A != a || v.Ext1 != nil {
			t.Errorf("a=%d: GrpOne = %+v, %v", a, v, err)
		}
		if v, err := eg.DecodeGrpMulti(old); err != nil || v.A != a || v.Ext1 != nil || v.Ext2 != nil {
			t.Errorf("a=%d: GrpMulti = %+v, %v", a, v, err)
		}
		if v, err := eg.DecodeGrpMixed(old); err != nil || v.A != a || v.X != nil || v.Ext1 != nil ||
			v.Y != nil || v.Ext2 != nil || v.Z != nil {
			t.Errorf("a=%d: GrpMixed = %+v, %v", a, v, err)
		}
		if v, err := eg.DecodeGrpDef(old); err != nil || v.A != a || v.Ext1 != nil {
			t.Errorf("a=%d: GrpDef = %+v, %v", a, v, err)
		}
	}
}

// A decoder of the version without the addition (GrpTailOld) finds the
// roots d, e and f although the group is written before them: the bytes
// the C converter writes from a GrpTail value, in BER-like XER order and in
// PER order, decode with the older type.
func TestExtGroupTailOldVersion(t *testing.T) {
	bin := converter(t)
	c := siCase{name: "tail-old", pdu: "GrpTail"}
	x := "<GrpTail><a>2</a><b><true/></b><c>5</c><d>3</d><e><false/></e><f>9</f></GrpTail>"
	aper, ok := siConv(t, bin, c, []byte(x), "-ixer", "-oaper")
	if !ok {
		return
	}
	v, err := eg.DecodeGrpTailOld(aper)
	if err != nil {
		t.Fatalf("GrpTailOld decode % x: %v", aper, err)
	}
	if v.A != 2 || v.D == nil || *v.D != 3 || v.E || v.F != 9 {
		t.Errorf("GrpTailOld = %+v", v)
	}
	// and the other way: what the old version writes decodes with the new
	oldB, err := (&eg.GrpTailOld{A: 1, E: true, F: 4}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	n, err := eg.DecodeGrpTail(oldB)
	if err != nil || n.A != 1 || !n.E || n.F != 4 || n.Ext1 != nil {
		t.Errorf("GrpTail = %+v, %v", n, err)
	}
}

// A nil group is absent: the same bytes as a value of the version that predates
// the group, and no error.
func TestExtGroupNilIsAbsent(t *testing.T) {
	for a := int64(0); a <= 3; a++ {
		oldB, err := (&eg.GrpOld{A: a}).Encode()
		if err != nil {
			t.Fatal(err)
		}
		for name, e := range map[string]siEncoder{
			"GrpOne": &eg.GrpOne{A: a}, "GrpMulti": &eg.GrpMulti{A: a},
			"GrpMixed": &eg.GrpMixed{A: a}, "GrpDef": &eg.GrpDef{A: a},
		} {
			b, err := e.Encode()
			if err != nil || !bytes.Equal(b, oldB) {
				t.Errorf("a=%d %s: % x, %v; want % x", a, name, b, err, oldB)
			}
		}
	}
}

// The extension bit of SEQUENCE { ... } (X.691 19.1) is a 0 bit in the first
// bit of the value: the APER bytes of a standalone value and of an inline one.
func TestExtGroupEmptyBytes(t *testing.T) {
	for _, c := range []struct {
		e    siEncoder
		want []byte
	}{
		{&eg.GrpEmpty{}, []byte{0x00}},
		{&eg.GrpEmptyIn{A: true}, []byte{0x40}},
		{&eg.GrpEmptyIn{A: false}, []byte{0x00}},
	} {
		b, err := c.e.Encode()
		if err != nil || !bytes.Equal(b, c.want) {
			t.Errorf("%T: % x, %v; want % x", c.e, b, err, c.want)
		}
	}
	// the extension bit set: an addition this version does not know is skipped
	// (80: ext bit 1 and the addition bitmap length, 80: its one presence bit,
	// 01 80: the open type of x BOOLEAN TRUE, 80: a TRUE)
	if v, err := eg.DecodeGrpEmptyIn([]byte{0x80, 0x80, 0x01, 0x80, 0x80}); err != nil || !v.A {
		t.Errorf("GrpEmptyIn with an unknown addition: %+v, %v", v, err)
	}
}

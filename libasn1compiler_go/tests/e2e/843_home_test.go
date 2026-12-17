package e2e

import (
	"bytes"
	"fmt"
	"reflect"
	"testing"

	c843 "asn1cgo.test/go/g843call"
	d843 "asn1cgo.test/go/g843decl"
	c844 "asn1cgo.test/go/g844call"
	c845 "asn1cgo.test/go/g845call"
	f845 "asn1cgo.test/go/g845free"
	t845 "asn1cgo.test/go/g845third"
	u845 "asn1cgo.test/go/g845user"
	c846 "asn1cgo.test/go/g846call"
	d846 "asn1cgo.test/go/g846decl"
	c847 "asn1cgo.test/go/g847call"
	c848 "asn1cgo.test/go/g848call"
	d850 "asn1cgo.test/go/g850decl"
	l850 "asn1cgo.test/go/g850lib"
	c850a "asn1cgo.test/go/g850call1"
	c850b "asn1cgo.test/go/g850call2"
)

// Row 438 (tests/e2e/843 to 850 .asn): instances of parameterized types in the
// package of the module that avoids the Go import cycle. Every value is
// encoded in APER and UPER in Go, decoded back in Go, and re-encoded by the C
// converter from the encoding (which must give the same bytes).
type homeCase struct {
	name, pdu string
	enc       func() ([]byte, error)
	encU      func() ([]byte, error)
	dec       func([]byte) error
	decU      func([]byte) error
}

type homeUPER interface{ EncodeUPER() ([]byte, error) }

func homeMk[T any](name, pdu string, v *T, dec, decU func([]byte) (*T, error)) homeCase {
	check := func(f func([]byte) (*T, error)) func([]byte) error {
		return func(b []byte) error {
			got, err := f(b)
			if err != nil {
				return err
			}
			if !reflect.DeepEqual(got, v) {
				return fmt.Errorf("decoded %+v, want %+v", got, v)
			}
			return nil
		}
	}
	return homeCase{name: name, pdu: pdu,
		enc:  func() ([]byte, error) { return any(v).(siEncoder).Encode() },
		encU: func() ([]byte, error) { return any(v).(homeUPER).EncodeUPER() },
		dec:  check(dec), decU: check(decU)}
}

func homeCases() []homeCase {
	yes, no := true, false
	l := func(b bool) c843.G843Local { return c843.G843Local{A: b} }
	var cs []homeCase

	// 843: the shapes of the member
	pair := func(a bool, n int64) c843.G843PairP0 { return c843.G843PairP0{P: l(a), N: n} }
	cs = append(cs,
		homeMk("843/Mem", "G843Mem", &c843.G843Mem{T: pair(true, 4), Z: 7}, c843.DecodeG843Mem, c843.DecodeUPERG843Mem),
		homeMk("843/Inl", "G843Inl", &c843.G843Inl{T: d843.G843PairP1{P: d843.G843PairP1P{B: true}, N: 2}}, c843.DecodeG843Inl, c843.DecodeUPERG843Inl),
		homeMk("843/Tagged", "G843Tagged", &c843.G843Tagged{T: c843.G843PairP2{P: l(true), N: 9}, Z: true}, c843.DecodeG843Tagged, c843.DecodeUPERG843Tagged),
		homeMk("843/Opt/present", "G843Opt", &c843.G843Opt{T: &c843.G843PairP0{P: l(false), N: 1}}, c843.DecodeG843Opt, c843.DecodeUPERG843Opt),
		homeMk("843/Opt/absent", "G843Opt", &c843.G843Opt{Z: true}, c843.DecodeG843Opt, c843.DecodeUPERG843Opt),
		homeMk("843/Dflt/default", "G843Dflt", &c843.G843Dflt{T: c843.G843DfltTDefault(), Z: true}, c843.DecodeG843Dflt, c843.DecodeUPERG843Dflt),
		homeMk("843/Dflt/other", "G843Dflt", &c843.G843Dflt{T: pair(false, 8)}, c843.DecodeG843Dflt, c843.DecodeUPERG843Dflt),
		homeMk("843/Choice/a", "G843Choice", &c843.G843Choice{Present: c843.G843ChoicePrA, A: &c843.G843PairP0{P: l(true), N: 5}}, c843.DecodeG843Choice, c843.DecodeUPERG843Choice),
		homeMk("843/Choice/b", "G843Choice", &c843.G843Choice{Present: c843.G843ChoicePrB, B: &c843.G843AltP0{Present: c843.G843AltP0PrA, A: &c843.G843Local{A: true}}}, c843.DecodeG843Choice, c843.DecodeUPERG843Choice),
		homeMk("843/Choice/c", "G843Choice", &c843.G843Choice{Present: c843.G843ChoicePrC, C: &c843.G843LstP0{l(true), l(false)}}, c843.DecodeG843Choice, c843.DecodeUPERG843Choice),
		homeMk("843/SeqOf", "G843SeqOf", &c843.G843SeqOf{pair(true, 1), pair(false, 2)}, c843.DecodeG843SeqOf, c843.DecodeUPERG843SeqOf),
		homeMk("843/Set", "G843Set", &c843.G843Set{A: pair(true, 3), B: &c843.G843BagP0{X: l(true), Y: &yes}}, c843.DecodeG843Set, c843.DecodeUPERG843Set),
		homeMk("843/Set/min", "G843Set", &c843.G843Set{A: pair(false, 0)}, c843.DecodeG843Set, c843.DecodeUPERG843Set),
		homeMk("843/Alias2", "G843Alias2", &c843.G843Alias2{P: l(true), N: 6}, c843.DecodeG843Alias2, c843.DecodeUPERG843Alias2),
		homeMk("843/Lst2", "G843Lst2", &c843.G843Lst2{l(true), l(false), l(true)}, c843.DecodeG843Lst2, c843.DecodeUPERG843Lst2),
		homeMk("843/Both", "G843Both", &c843.G843Both{A: &c843.G843PairP0{P: l(true), N: 1}, B: &c843.G843PairP0{P: l(false), N: 2}}, c843.DecodeG843Both, c843.DecodeUPERG843Both),
	)
	ex := d843.G843EnuP0Y
	cs = append(cs, homeMk("843/Both/enum", "G843Both", &c843.G843Both{C: &ex}, c843.DecodeG843Both, c843.DecodeUPERG843Both))

	// 844: nested instances and a template that uses a template
	l4 := c844.G844Local{A: true}
	p1 := c844.G844PairP1{P: l4, N: 3}
	p0 := c844.G844PairP0{P: p1, N: 4}
	cs = append(cs,
		homeMk("844/Nest", "G844Nest", &c844.G844Nest{T: p0, Z: true}, c844.DecodeG844Nest, c844.DecodeUPERG844Nest),
		homeMk("844/Use", "G844Use", &c844.G844Use{T: c844.G844WrapP0{W: p1, F: true}, U: &c844.G844WrapP1{W: p0}}, c844.DecodeG844Use, c844.DecodeUPERG844Use),
		homeMk("844/Two2", "G844Two2", &c844.G844Two2{T: c844.G844TwoP0{P: l4, Q: p1}, U: c844.G844TwoP1{P: 2, Q: l4}}, c844.DecodeG844Two2, c844.DecodeUPERG844Two2),
		homeMk("844/Choice", "G844Choice", &c844.G844Choice{T: &c844.G844AltP0{Present: c844.G844AltP0PrB, B: &p1}, U: &c844.G844AltP1{Present: c844.G844AltP1PrA, A: &p1}}, c844.DecodeG844Choice, c844.DecodeUPERG844Choice),
		homeMk("844/Alias", "G844Alias", func() *c844.G844Alias {
			v := c844.G844Alias(c844.G844Wrap2P0{W: c844.G844WrapP0{W: p1, F: true}, G: true})
			return &v
		}(), c844.DecodeG844Alias, c844.DecodeUPERG844Alias),
	)

	// 845: actuals of several modules
	th := t845.G845ThLocal{C: 1, K: true}
	cl := c845.G845Local{A: true}
	fr := f845.G845FrLocal{F: 4}
	cs = append(cs,
		homeMk("845/Mix", "G845Mix", &c845.G845Mix{T: c845.G845TwoP0{P: cl, Q: th}, U: c845.G845TwoP1{P: th, Q: cl}}, c845.DecodeG845Mix, c845.DecodeUPERG845Mix),
		homeMk("845/Third2", "G845Third2", &c845.G845Third2{T: t845.G845PairP0{P: th, N: 2}}, c845.DecodeG845Third2, c845.DecodeUPERG845Third2),
		homeMk("845/Free2", "G845Free2", &c845.G845Free2{T: f845.G845PairP1{P: fr, N: 3}}, c845.DecodeG845Free2, c845.DecodeUPERG845Free2),
		homeMk("845/Three", "G845Three", &c845.G845Three{T: t845.G845TwoP2{P: fr, Q: th}, V: c845.G845TwoP3{P: cl, Q: fr}}, c845.DecodeG845Three, c845.DecodeUPERG845Three),
		homeMk("845/User", "G845Use", &u845.G845Use{T: t845.G845PairP2{P: th, N: 9}, Z: true}, u845.DecodeG845Use, u845.DecodeUPERG845Use),
	)

	// 846: the body of the template uses types, a value and an enumeration
	l6 := c846.G846Local{A: true, B: d846.G846ColorBlue}
	s6 := c846.G846BodyP0S{d846.G846ColorRed}
	in6 := d846.G846Inner{I: 2, C: d846.G846ColorGreen}
	cs = append(cs,
		homeMk("846/Use/default", "G846Use", &c846.G846Use{T: *c846.NewG846BodyP0(), U: c846.G846ValP0{P: l6, V: 7}}, c846.DecodeG846Use, c846.DecodeUPERG846Use),
		homeMk("846/Use/full", "G846Use", &c846.G846Use{
			T: c846.G846BodyP0{P: l6, C: d846.G846ColorBlue, L: 5, S: &s6, N: &in6},
			U: c846.G846ValP0{P: l6, V: 0},
			W: &d846.G846ValP1{P: in6, V: 200}}, c846.DecodeG846Use, c846.DecodeUPERG846Use),
	)

	// 847: an object set parameter whose set is in the calling module
	l7 := c847.G847Local{A: true}
	set7 := c847.G847Set{Id: 1, Value: c847.G847SetValue{Present: c847.G847SetValuePrG847Local, G847Local: &l7}}
	num := c847.G847Num(42)
	set7n := c847.G847Set{Id: 2, Value: c847.G847SetValue{Present: c847.G847SetValuePrG847Num, G847Num: &num}}
	cs = append(cs,
		homeMk("847/Use", "G847Use", &c847.G847Use{F: set7, Z: true}, c847.DecodeG847Use, c847.DecodeUPERG847Use),
		homeMk("847/List", "G847List", &c847.G847List{set7, set7n}, c847.DecodeG847List, c847.DecodeUPERG847List),
		homeMk("847/Mixed", "G847Mixed", &c847.G847Mixed{P: c847.G847PairP0{P: l7, N: 3}, F: set7n}, c847.DecodeG847Mixed, c847.DecodeUPERG847Mixed),
	)

	// 848: recursion through the instance
	l8 := c848.G848Local{A: true, Sub: &c848.G848RecP0{P: c848.G848Local{}}}
	cs = append(cs,
		homeMk("848/Use", "G848Use", &c848.G848Use{R: c848.G848RecP0{P: l8, Next: &c848.G848RecP0{P: c848.G848Local{A: true}}}, Z: 2}, c848.DecodeG848Use, c848.DecodeUPERG848Use),
	)

	// 850: one instance in the package of the module of the actual, used by two modules
	l0 := l850.G850Local{C: d850.G850ColorGreen}
	cs = append(cs,
		homeMk("850/One", "G850One", &c850a.G850One{T: l850.G850PairP0{P: l0, N: 5}, Z: true}, c850a.DecodeG850One, c850a.DecodeUPERG850One),
		homeMk("850/Two", "G850Two", &c850b.G850Two{T: &l850.G850PairP1{P: l0, N: 6}, Y: 3}, c850b.DecodeG850Two, c850b.DecodeUPERG850Two),
	)
	_ = no
	return cs
}

func TestHomeInstanceRoundTrip(t *testing.T) {
	for _, c := range homeCases() {
		a, err := c.enc()
		if err != nil {
			t.Errorf("%s: APER encode: %v", c.name, err)
			continue
		}
		if err := c.dec(a); err != nil {
			t.Errorf("%s: APER decode % x: %v", c.name, a, err)
		}
		u, err := c.encU()
		if err != nil {
			t.Errorf("%s: UPER encode: %v", c.name, err)
			continue
		}
		if err := c.decU(u); err != nil {
			t.Errorf("%s: UPER decode % x: %v", c.name, u, err)
		}
	}
}

func TestHomeInstanceCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range homeCases() {
		si := siCase{name: c.name, pdu: c.pdu}
		a, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if re, ok := siConv(t, bin, si, a, "-iaper", "-oaper"); ok && !bytes.Equal(re, a) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, a)
		}
		u, err := c.encU()
		if err != nil {
			t.Errorf("%s: UPER encode: %v", c.name, err)
			continue
		}
		if re, ok := siConv(t, bin, si, u, "-iper", "-oper"); ok && !bytes.Equal(re, u) {
			t.Errorf("%s: C UPER re-encode % x != Go % x", c.name, re, u)
		}
	}
}

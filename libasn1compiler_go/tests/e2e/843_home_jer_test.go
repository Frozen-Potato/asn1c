package e2e

import (
	"fmt"
	"reflect"
	"testing"

	c843 "asn1cgo.test/go/g843call"
	c844 "asn1cgo.test/go/g844call"
	c845 "asn1cgo.test/go/g845call"
	t845 "asn1cgo.test/go/g845third"
	c846 "asn1cgo.test/go/g846call"
	c848 "asn1cgo.test/go/g848call"
	l850 "asn1cgo.test/go/g850lib"
	c850a "asn1cgo.test/go/g850call1"
)

// Row 438: the JER round trip of instances that live in the package of the
// module of the actual parameter (built only with -gen-JER).
type homeJER interface{ EncodeJER() ([]byte, error) }

func homeJerRT[T any](t *testing.T, name string, v *T, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := any(v).(homeJER).EncodeJER()
	if err != nil {
		t.Errorf("%s: JER encode: %v", name, err)
		return
	}
	got, err := dec(b)
	if err != nil {
		t.Errorf("%s: JER decode %s: %v", name, b, err)
		return
	}
	if !reflect.DeepEqual(got, v) {
		t.Errorf("%s: %s", name, fmt.Sprintf("JER %s decoded %+v, want %+v", b, got, v))
	}
}

func TestHomeInstanceJER(t *testing.T) {
	l := c843.G843Local{A: true}
	homeJerRT(t, "843/Mem", &c843.G843Mem{T: c843.G843PairP0{P: l, N: 4}, Z: 7}, c843.DecodeJERG843Mem)
	homeJerRT(t, "843/Choice", &c843.G843Choice{Present: c843.G843ChoicePrC, C: &c843.G843LstP0{l}}, c843.DecodeJERG843Choice)
	homeJerRT(t, "843/Alias2", &c843.G843Alias2{P: l, N: 6}, c843.DecodeJERG843Alias2)
	l4 := c844.G844Local{A: true}
	p1 := c844.G844PairP1{P: l4, N: 3}
	homeJerRT(t, "844/Nest", &c844.G844Nest{T: c844.G844PairP0{P: p1, N: 4}, Z: true}, c844.DecodeJERG844Nest)
	th := t845.G845ThLocal{C: 1, K: true}
	homeJerRT(t, "845/Mix", &c845.G845Mix{T: c845.G845TwoP0{P: c845.G845Local{A: true}, Q: th}, U: c845.G845TwoP1{P: th}}, c845.DecodeJERG845Mix)
	homeJerRT(t, "846/Use", &c846.G846Use{T: *c846.NewG846BodyP0(), U: c846.G846ValP0{V: 7}}, c846.DecodeJERG846Use)
	homeJerRT(t, "848/Use", &c848.G848Use{R: c848.G848RecP0{P: c848.G848Local{A: true}, Next: &c848.G848RecP0{}}, Z: 2}, c848.DecodeJERG848Use)
	homeJerRT(t, "850/One", &c850a.G850One{T: l850.G850PairP0{N: 5}, Z: true}, c850a.DecodeJERG850One)
}

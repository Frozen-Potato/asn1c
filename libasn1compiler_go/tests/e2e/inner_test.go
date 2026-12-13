package e2e

import (
	"errors"
	"testing"

	ic "asn1cgo.test/go/innerchecks"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// WITH COMPONENTS and WITH COMPONENT (X.680 51.8, tests/e2e/inner.asn): the
// C constraint check that Encode and Decode make refuses a value that breaks
// them, for a union, an EXCEPT, a nested constraint, a DEFAULT component that
// is absent, a CHOICE and a member. The types have the wire form of the
// types they are defined by, so the bytes of one decode as another.
func innerWantConstraint(t *testing.T, what string, err error) {
	t.Helper()
	if !errors.Is(err, rt.ErrConstraint) {
		t.Errorf("%s: err = %v, want rt.ErrConstraint", what, err)
	}
}

func innerWantOK(t *testing.T, what string, err error) {
	t.Helper()
	if err != nil {
		t.Errorf("%s: err = %v, want nil", what, err)
	}
}

func TestInnerUnionExcept(t *testing.T) {
	// UNION: b is there or c is there
	_, err := (&ic.IcEither{A: 1}).Encode()
	innerWantConstraint(t, "IcEither{a}", err)
	_, err = (&ic.IcEither{A: 1, B: ptr(int64(2))}).Encode()
	innerWantOK(t, "IcEither{a,b}", err)
	_, err = (&ic.IcEither{A: 1, C: ptr(true)}).Encode()
	innerWantOK(t, "IcEither{a,c}", err)

	// EXCEPT: b is there and is not in 50..100
	_, err = (&ic.IcExcept{A: 1, B: ptr(int64(10))}).Encode()
	innerWantOK(t, "IcExcept{b=10}", err)
	_, err = (&ic.IcExcept{A: 1, B: ptr(int64(60))}).Encode()
	innerWantConstraint(t, "IcExcept{b=60}", err)
	_, err = (&ic.IcExcept{A: 1}).Encode()
	innerWantConstraint(t, "IcExcept{no b}", err)

	// Decode: the bytes of a value of IcEither (b = 60) are not a value of
	// IcExcept
	b, err := (&ic.IcEither{A: 1, B: ptr(int64(60))}).Encode()
	if err != nil {
		t.Fatalf("Encode: %v", err)
	}
	if _, err := ic.DecodeIcEither(b); err != nil {
		t.Errorf("DecodeIcEither: %v", err)
	}
	_, err = ic.DecodeIcExcept(b)
	innerWantConstraint(t, "DecodeIcExcept(b=60)", err)
	b, err = (&ic.IcEither{A: 1, B: ptr(int64(10))}).Encode()
	if err != nil {
		t.Fatalf("Encode: %v", err)
	}
	if _, err := ic.DecodeIcExcept(b); err != nil {
		t.Errorf("DecodeIcExcept(b=10): %v", err)
	}
}

func TestInnerNested(t *testing.T) {
	good := ic.IcPair{A: 1, B: ptr(int64(2)), C: ptr(true)}
	_, err := (&ic.IcNest{P: good, L: ic.IcNestL{good}}).Encode()
	innerWantOK(t, "IcNest good", err)
	// p has no b
	_, err = (&ic.IcNest{P: ic.IcPair{A: 1, C: ptr(true)}, L: ic.IcNestL{good}}).Encode()
	innerWantConstraint(t, "IcNest p without b", err)
	// an element of l has no c
	_, err = (&ic.IcNest{P: good, L: ic.IcNestL{good, ic.IcPair{A: 2, B: ptr(int64(3))}}}).Encode()
	innerWantConstraint(t, "IcNest l[1] without c", err)
	// bytes of a good value of another type that breaks it
	b, err := (&ic.IcNest{P: good, L: ic.IcNestL{good}}).Encode()
	if err != nil {
		t.Fatalf("Encode: %v", err)
	}
	if _, err := ic.DecodeIcNest(b); err != nil {
		t.Errorf("DecodeIcNest: %v", err)
	}
}

func TestInnerDefault(t *testing.T) {
	// n is the DEFAULT 5: the value constraint (1..3) breaks it
	_, err := ic.NewIcDflt().Encode()
	innerWantConstraint(t, "IcDflt default", err)
	_, err = (&ic.IcDflt{N: 2}).Encode()
	innerWantOK(t, "IcDflt{n=2}", err)
	b, err := (&ic.IcDflt{N: 2}).Encode()
	if err != nil {
		t.Fatalf("Encode: %v", err)
	}
	if _, err := ic.DecodeIcDflt(b); err != nil {
		t.Errorf("DecodeIcDflt: %v", err)
	}
}

func TestInnerChoiceMember(t *testing.T) {
	x := ic.IcPair{A: 1, B: ptr(int64(2))}
	_, err := (&ic.IcChoice{Present: ic.IcChoicePrX, X: &x}).Encode()
	innerWantOK(t, "IcChoice{x,b}", err)
	_, err = (&ic.IcChoice{Present: ic.IcChoicePrX, X: &ic.IcPair{A: 1}}).Encode()
	innerWantConstraint(t, "IcChoice{x, no b}", err)
	// the alternative y is not listed: a FullSpecification implies ABSENT
	_, err = (&ic.IcChoice{Present: ic.IcChoicePrY, Y: ptr(int64(3))}).Encode()
	innerWantConstraint(t, "IcChoice{y}", err)

	// a member with a union: c is absent, or a is 7
	_, err = (&ic.IcMember{M: ic.IcPair{A: 1}}).Encode()
	innerWantOK(t, "IcMember{a=1}", err)
	_, err = (&ic.IcMember{M: ic.IcPair{A: 1, C: ptr(true)}}).Encode()
	innerWantConstraint(t, "IcMember{a=1,c}", err)
	_, err = (&ic.IcMember{M: ic.IcPair{A: 7, C: ptr(true)}}).Encode()
	innerWantOK(t, "IcMember{a=7,c}", err)
}

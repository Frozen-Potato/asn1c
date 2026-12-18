package e2e

import (
	"errors"
	"reflect"
	"testing"

	r926 "asn1cgo.test/go/g926rec"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

func chain926(n int) *r926.G926Top {
	x := &r926.G926X{}
	for i := 1; i < n; i++ {
		x = &r926.G926X{A1: r926.G926T{A: 1}, R: x}
	}
	return &r926.G926Top{X: *x}
}

// Row 461 audit (926-many-refs-rec.asn, generated alone by run-e2e.sh): G926X
// refers to itself after five references to G926T, more references than the
// module has types; it is recursive, so a value nested deeper than the limit
// is refused with ErrDepth (the recursion and its depth guard were lost), and
// 64 levels round-trip.
func TestManyRefsRecursionDepth(t *testing.T) {
	if _, err := chain926(100).Encode(); !errors.Is(err, rt.ErrDepth) {
		t.Errorf("926 Encode 100 levels: err = %v, want %v", err, rt.ErrDepth)
	}
	if bal := rt.ArenaBalance(); bal != 0 {
		t.Errorf("926: ArenaBalance = %d, want 0", bal)
	}
	v := chain926(64)
	b, err := v.Encode()
	if err != nil {
		t.Fatalf("926 Encode 64 levels: %v", err)
	}
	got, err := r926.DecodeG926Top(b)
	if err != nil {
		t.Fatalf("926 Decode 64 levels: %v", err)
	}
	if !reflect.DeepEqual(got, v) {
		t.Errorf("926: 64 levels decoded to another value")
	}
}

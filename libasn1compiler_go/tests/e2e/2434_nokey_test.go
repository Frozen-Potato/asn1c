package m2434

import (
	"errors"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// An object without a value for the referenced field of a component relation
// is not selected (X.681 13.1, X.682 10.19).

type pdu interface{ EncodeUPER() ([]byte, error) }

func check[T any](t *testing.T, good bool, what string, in pdu,
	dec func([]byte) (*T, error)) {
	t.Helper()
	octets, err := in.EncodeUPER()
	if !good {
		if !errors.Is(err, rt.ErrConstraint) {
			t.Errorf("%s: accepted: %v", what, err)
		}
		return
	}
	if err != nil {
		t.Errorf("%s: refused: %v", what, err)
		return
	}
	if _, err := dec(octets); err != nil {
		t.Errorf("%s: not decoded: %v", what, err)
	}
}

func TestKeyWithoutValue(t *testing.T) {
	check(t, false, "NScB 20 1", &NScB{B: 20, N: 1}, DecodeUPERNScB)
	check(t, false, "NScB 40 1", &NScB{B: 40, N: 1}, DecodeUPERNScB)
	check(t, false, "NScB 99 1", &NScB{B: 99, N: 1}, DecodeUPERNScB)
	check(t, false, "IScB 20 1", &IScB{B: 20, I: 1}, DecodeUPERIScB)
	check(t, false, "IScB 40 1", &IScB{B: 40, I: 1}, DecodeUPERIScB)
	check(t, false, "IScB 99 1", &IScB{B: 99, I: 1}, DecodeUPERIScB)
	check(t, true, "NScB 20 2", &NScB{B: 20, N: 2}, DecodeUPERNScB)
	check(t, true, "NScB 40 4", &NScB{B: 40, N: 4}, DecodeUPERNScB)
	check(t, true, "IScB 20 2", &IScB{B: 20, I: 2}, DecodeUPERIScB)
	check(t, true, "IScB 40 4", &IScB{B: 40, I: 4}, DecodeUPERIScB)
	check(t, true, "NSxB 20 1", &NSxB{B: 20, N: 1}, DecodeUPERNSxB)
	check(t, true, "NSxB 40 1", &NSxB{B: 40, N: 1}, DecodeUPERNSxB)
	check(t, true, "NSxB 99 1", &NSxB{B: 99, N: 1}, DecodeUPERNSxB)
	check(t, false, "ISxB 20 1", &ISxB{B: 20, I: 1}, DecodeUPERISxB)
	check(t, false, "ISxB 40 1", &ISxB{B: 40, I: 1}, DecodeUPERISxB)
	check(t, false, "ISxB 99 1", &ISxB{B: 99, I: 1}, DecodeUPERISxB)
	check(t, true, "ISxB 20 2", &ISxB{B: 20, I: 2}, DecodeUPERISxB)
	check(t, true, "ISxB 20 9", &ISxB{B: 20, I: 9}, DecodeUPERISxB)
	check(t, true, "ISxB 40 4", &ISxB{B: 40, I: 4}, DecodeUPERISxB)
	check(t, false, "NDcB 20 1", &NDcB{B: 20, N: 1}, DecodeUPERNDcB)
	check(t, false, "NDcB 40 1", &NDcB{B: 40, N: 1}, DecodeUPERNDcB)
	check(t, false, "NDcB 99 1", &NDcB{B: 99, N: 1}, DecodeUPERNDcB)
	check(t, false, "IDcB 20 1", &IDcB{B: 20, I: 1}, DecodeUPERIDcB)
	check(t, false, "IDcB 40 1", &IDcB{B: 40, I: 1}, DecodeUPERIDcB)
	check(t, false, "IDcB 99 1", &IDcB{B: 99, I: 1}, DecodeUPERIDcB)
	check(t, true, "NDcB 20 2", &NDcB{B: 20, N: 2}, DecodeUPERNDcB)
	check(t, true, "NDcB 40 4", &NDcB{B: 40, N: 4}, DecodeUPERNDcB)
	check(t, true, "IDcB 20 2", &IDcB{B: 20, I: 2}, DecodeUPERIDcB)
	check(t, true, "IDcB 40 4", &IDcB{B: 40, I: 4}, DecodeUPERIDcB)
	check(t, true, "NDxB 20 1", &NDxB{B: 20, N: 1}, DecodeUPERNDxB)
	check(t, true, "NDxB 40 1", &NDxB{B: 40, N: 1}, DecodeUPERNDxB)
	check(t, true, "NDxB 99 1", &NDxB{B: 99, N: 1}, DecodeUPERNDxB)
	check(t, false, "IDxB 20 1", &IDxB{B: 20, I: 1}, DecodeUPERIDxB)
	check(t, false, "IDxB 40 1", &IDxB{B: 40, I: 1}, DecodeUPERIDxB)
	check(t, false, "IDxB 99 1", &IDxB{B: 99, I: 1}, DecodeUPERIDxB)
	check(t, true, "IDxB 20 2", &IDxB{B: 20, I: 2}, DecodeUPERIDxB)
	check(t, true, "IDxB 20 9", &IDxB{B: 20, I: 9}, DecodeUPERIDxB)
	check(t, true, "IDxB 40 4", &IDxB{B: 40, I: 4}, DecodeUPERIDxB)
}

package m2431

import (
	"errors"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// A component relation which refers to a value set field (X.682 10.19 b,
// 10.20). The octets to decode are made with the type of the extensible set
// without a UNIQUE field, which permits everything.

type pdu interface{ EncodeUPER() ([]byte, error) }

func check[T any](t *testing.T, good bool, what string, in, any pdu,
	dec func([]byte) (*T, error)) {
	t.Helper()
	octets, err := any.EncodeUPER()
	if err != nil {
		t.Fatalf("%s: %v", what, err)
	}
	_, encErr := in.EncodeUPER()
	_, decErr := dec(octets)
	if good && (encErr != nil || decErr != nil) {
		t.Errorf("%s: refused: %v, %v", what, encErr, decErr)
	}
	if !good && (!errors.Is(encErr, rt.ErrConstraint) ||
		!errors.Is(decErr, rt.ErrConstraint)) {
		t.Errorf("%s: accepted: %v, %v", what, encErr, decErr)
	}
}

func TestValueSetKeys(t *testing.T) {
	check(t, true, "YUc 1 1", &YUc{X: 1, Y: 1}, &YNx{X: 1, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 1 12", &ZUc{X: 1, Z: 12}, &ZNx{X: 1, Z: 12}, DecodeUPERZUc)
	check(t, false, "MUc 1 2 20", &MUc{X: 1, K: 2, Z: 20}, &MNx{X: 1, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 1 3 7", &WUc{X: 1, K: 3, N: 7}, &WNx{X: 1, K: 3, N: 7}, DecodeUPERWUc)
	check(t, true, "YUc 2 1", &YUc{X: 2, Y: 1}, &YNx{X: 2, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 2 12", &ZUc{X: 2, Z: 12}, &ZNx{X: 2, Z: 12}, DecodeUPERZUc)
	check(t, true, "MUc 2 2 20", &MUc{X: 2, K: 2, Z: 20}, &MNx{X: 2, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 2 3 7", &WUc{X: 2, K: 3, N: 7}, &WNx{X: 2, K: 3, N: 7}, DecodeUPERWUc)
	check(t, false, "YUc 3 1", &YUc{X: 3, Y: 1}, &YNx{X: 3, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 3 12", &ZUc{X: 3, Z: 12}, &ZNx{X: 3, Z: 12}, DecodeUPERZUc)
	check(t, true, "MUc 3 2 20", &MUc{X: 3, K: 2, Z: 20}, &MNx{X: 3, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 3 3 7", &WUc{X: 3, K: 3, N: 7}, &WNx{X: 3, K: 3, N: 7}, DecodeUPERWUc)
	check(t, false, "YUc 5 1", &YUc{X: 5, Y: 1}, &YNx{X: 5, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 5 12", &ZUc{X: 5, Z: 12}, &ZNx{X: 5, Z: 12}, DecodeUPERZUc)
	check(t, true, "MUc 5 2 20", &MUc{X: 5, K: 2, Z: 20}, &MNx{X: 5, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 5 3 7", &WUc{X: 5, K: 3, N: 7}, &WNx{X: 5, K: 3, N: 7}, DecodeUPERWUc)
	check(t, false, "YUc 9 1", &YUc{X: 9, Y: 1}, &YNx{X: 9, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 9 12", &ZUc{X: 9, Z: 12}, &ZNx{X: 9, Z: 12}, DecodeUPERZUc)
	check(t, false, "MUc 9 2 20", &MUc{X: 9, K: 2, Z: 20}, &MNx{X: 9, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 9 3 7", &WUc{X: 9, K: 3, N: 7}, &WNx{X: 9, K: 3, N: 7}, DecodeUPERWUc)
	check(t, false, "YUc 7 1", &YUc{X: 7, Y: 1}, &YNx{X: 7, Y: 1}, DecodeUPERYUc)
	check(t, false, "ZUc 7 12", &ZUc{X: 7, Z: 12}, &ZNx{X: 7, Z: 12}, DecodeUPERZUc)
	check(t, false, "MUc 7 2 20", &MUc{X: 7, K: 2, Z: 20}, &MNx{X: 7, K: 2, Z: 20}, DecodeUPERMUc)
	check(t, false, "WUc 7 3 7", &WUc{X: 7, K: 3, N: 7}, &WNx{X: 7, K: 3, N: 7}, DecodeUPERWUc)
	check(t, true, "YUx 1 1", &YUx{X: 1, Y: 1}, &YNx{X: 1, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 1 12", &ZUx{X: 1, Z: 12}, &ZNx{X: 1, Z: 12}, DecodeUPERZUx)
	check(t, false, "MUx 1 2 20", &MUx{X: 1, K: 2, Z: 20}, &MNx{X: 1, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 1 3 7", &WUx{X: 1, K: 3, N: 7}, &WNx{X: 1, K: 3, N: 7}, DecodeUPERWUx)
	check(t, true, "YUx 2 1", &YUx{X: 2, Y: 1}, &YNx{X: 2, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 2 12", &ZUx{X: 2, Z: 12}, &ZNx{X: 2, Z: 12}, DecodeUPERZUx)
	check(t, true, "MUx 2 2 20", &MUx{X: 2, K: 2, Z: 20}, &MNx{X: 2, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 2 3 7", &WUx{X: 2, K: 3, N: 7}, &WNx{X: 2, K: 3, N: 7}, DecodeUPERWUx)
	check(t, false, "YUx 3 1", &YUx{X: 3, Y: 1}, &YNx{X: 3, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 3 12", &ZUx{X: 3, Z: 12}, &ZNx{X: 3, Z: 12}, DecodeUPERZUx)
	check(t, true, "MUx 3 2 20", &MUx{X: 3, K: 2, Z: 20}, &MNx{X: 3, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 3 3 7", &WUx{X: 3, K: 3, N: 7}, &WNx{X: 3, K: 3, N: 7}, DecodeUPERWUx)
	check(t, false, "YUx 5 1", &YUx{X: 5, Y: 1}, &YNx{X: 5, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 5 12", &ZUx{X: 5, Z: 12}, &ZNx{X: 5, Z: 12}, DecodeUPERZUx)
	check(t, true, "MUx 5 2 20", &MUx{X: 5, K: 2, Z: 20}, &MNx{X: 5, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 5 3 7", &WUx{X: 5, K: 3, N: 7}, &WNx{X: 5, K: 3, N: 7}, DecodeUPERWUx)
	check(t, false, "YUx 9 1", &YUx{X: 9, Y: 1}, &YNx{X: 9, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 9 12", &ZUx{X: 9, Z: 12}, &ZNx{X: 9, Z: 12}, DecodeUPERZUx)
	check(t, false, "MUx 9 2 20", &MUx{X: 9, K: 2, Z: 20}, &MNx{X: 9, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 9 3 7", &WUx{X: 9, K: 3, N: 7}, &WNx{X: 9, K: 3, N: 7}, DecodeUPERWUx)
	check(t, false, "YUx 7 1", &YUx{X: 7, Y: 1}, &YNx{X: 7, Y: 1}, DecodeUPERYUx)
	check(t, true, "ZUx 7 12", &ZUx{X: 7, Z: 12}, &ZNx{X: 7, Z: 12}, DecodeUPERZUx)
	check(t, false, "MUx 7 2 20", &MUx{X: 7, K: 2, Z: 20}, &MNx{X: 7, K: 2, Z: 20}, DecodeUPERMUx)
	check(t, false, "WUx 7 3 7", &WUx{X: 7, K: 3, N: 7}, &WNx{X: 7, K: 3, N: 7}, DecodeUPERWUx)
	check(t, true, "YNc 1 1", &YNc{X: 1, Y: 1}, &YNx{X: 1, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 1 12", &ZNc{X: 1, Z: 12}, &ZNx{X: 1, Z: 12}, DecodeUPERZNc)
	check(t, false, "MNc 1 2 20", &MNc{X: 1, K: 2, Z: 20}, &MNx{X: 1, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 1 3 7", &WNc{X: 1, K: 3, N: 7}, &WNx{X: 1, K: 3, N: 7}, DecodeUPERWNc)
	check(t, true, "YNc 2 1", &YNc{X: 2, Y: 1}, &YNx{X: 2, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 2 12", &ZNc{X: 2, Z: 12}, &ZNx{X: 2, Z: 12}, DecodeUPERZNc)
	check(t, true, "MNc 2 2 20", &MNc{X: 2, K: 2, Z: 20}, &MNx{X: 2, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 2 3 7", &WNc{X: 2, K: 3, N: 7}, &WNx{X: 2, K: 3, N: 7}, DecodeUPERWNc)
	check(t, false, "YNc 3 1", &YNc{X: 3, Y: 1}, &YNx{X: 3, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 3 12", &ZNc{X: 3, Z: 12}, &ZNx{X: 3, Z: 12}, DecodeUPERZNc)
	check(t, true, "MNc 3 2 20", &MNc{X: 3, K: 2, Z: 20}, &MNx{X: 3, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 3 3 7", &WNc{X: 3, K: 3, N: 7}, &WNx{X: 3, K: 3, N: 7}, DecodeUPERWNc)
	check(t, false, "YNc 5 1", &YNc{X: 5, Y: 1}, &YNx{X: 5, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 5 12", &ZNc{X: 5, Z: 12}, &ZNx{X: 5, Z: 12}, DecodeUPERZNc)
	check(t, true, "MNc 5 2 20", &MNc{X: 5, K: 2, Z: 20}, &MNx{X: 5, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 5 3 7", &WNc{X: 5, K: 3, N: 7}, &WNx{X: 5, K: 3, N: 7}, DecodeUPERWNc)
	check(t, false, "YNc 9 1", &YNc{X: 9, Y: 1}, &YNx{X: 9, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 9 12", &ZNc{X: 9, Z: 12}, &ZNx{X: 9, Z: 12}, DecodeUPERZNc)
	check(t, false, "MNc 9 2 20", &MNc{X: 9, K: 2, Z: 20}, &MNx{X: 9, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 9 3 7", &WNc{X: 9, K: 3, N: 7}, &WNx{X: 9, K: 3, N: 7}, DecodeUPERWNc)
	check(t, false, "YNc 7 1", &YNc{X: 7, Y: 1}, &YNx{X: 7, Y: 1}, DecodeUPERYNc)
	check(t, false, "ZNc 7 12", &ZNc{X: 7, Z: 12}, &ZNx{X: 7, Z: 12}, DecodeUPERZNc)
	check(t, false, "MNc 7 2 20", &MNc{X: 7, K: 2, Z: 20}, &MNx{X: 7, K: 2, Z: 20}, DecodeUPERMNc)
	check(t, false, "WNc 7 3 7", &WNc{X: 7, K: 3, N: 7}, &WNx{X: 7, K: 3, N: 7}, DecodeUPERWNc)
	check(t, true, "YNx 1 1", &YNx{X: 1, Y: 1}, &YNx{X: 1, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 1 12", &ZNx{X: 1, Z: 12}, &ZNx{X: 1, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 1 2 20", &MNx{X: 1, K: 2, Z: 20}, &MNx{X: 1, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 1 3 7", &WNx{X: 1, K: 3, N: 7}, &WNx{X: 1, K: 3, N: 7}, DecodeUPERWNx)
	check(t, true, "YNx 2 1", &YNx{X: 2, Y: 1}, &YNx{X: 2, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 2 12", &ZNx{X: 2, Z: 12}, &ZNx{X: 2, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 2 2 20", &MNx{X: 2, K: 2, Z: 20}, &MNx{X: 2, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 2 3 7", &WNx{X: 2, K: 3, N: 7}, &WNx{X: 2, K: 3, N: 7}, DecodeUPERWNx)
	check(t, true, "YNx 3 1", &YNx{X: 3, Y: 1}, &YNx{X: 3, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 3 12", &ZNx{X: 3, Z: 12}, &ZNx{X: 3, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 3 2 20", &MNx{X: 3, K: 2, Z: 20}, &MNx{X: 3, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 3 3 7", &WNx{X: 3, K: 3, N: 7}, &WNx{X: 3, K: 3, N: 7}, DecodeUPERWNx)
	check(t, true, "YNx 5 1", &YNx{X: 5, Y: 1}, &YNx{X: 5, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 5 12", &ZNx{X: 5, Z: 12}, &ZNx{X: 5, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 5 2 20", &MNx{X: 5, K: 2, Z: 20}, &MNx{X: 5, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 5 3 7", &WNx{X: 5, K: 3, N: 7}, &WNx{X: 5, K: 3, N: 7}, DecodeUPERWNx)
	check(t, true, "YNx 9 1", &YNx{X: 9, Y: 1}, &YNx{X: 9, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 9 12", &ZNx{X: 9, Z: 12}, &ZNx{X: 9, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 9 2 20", &MNx{X: 9, K: 2, Z: 20}, &MNx{X: 9, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 9 3 7", &WNx{X: 9, K: 3, N: 7}, &WNx{X: 9, K: 3, N: 7}, DecodeUPERWNx)
	check(t, true, "YNx 7 1", &YNx{X: 7, Y: 1}, &YNx{X: 7, Y: 1}, DecodeUPERYNx)
	check(t, true, "ZNx 7 12", &ZNx{X: 7, Z: 12}, &ZNx{X: 7, Z: 12}, DecodeUPERZNx)
	check(t, true, "MNx 7 2 20", &MNx{X: 7, K: 2, Z: 20}, &MNx{X: 7, K: 2, Z: 20}, DecodeUPERMNx)
	check(t, true, "WNx 7 3 7", &WNx{X: 7, K: 3, N: 7}, &WNx{X: 7, K: 3, N: 7}, DecodeUPERWNx)
}

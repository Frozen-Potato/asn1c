package moduletestforeignlistelement

// An alias of a list of another module uses that module's element type.

import (
	"reflect"
	"testing"

	"asn1cgo.test/go/lists2543"
)

type codec[T any] interface {
	*T
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func both[T any, P codec[T]](t *testing.T, v P, der func([]byte) (P, error),
	uper func([]byte) (P, error)) {
	t.Helper()
	for _, c := range []struct {
		enc func() ([]byte, error)
		dec func([]byte) (P, error)
	}{{v.Encode, der}, {v.EncodeUPER, uper}} {
		b, err := c.enc()
		if err != nil {
			t.Fatal(err)
		}
		got, err := c.dec(b)
		if err != nil || !reflect.DeepEqual(got, v) {
			t.Fatalf("%x: %v %+v, want %+v", b, err, got, v)
		}
	}
}

func TestForeignListElement(t *testing.T) {
	yes := true
	five := int64(5)
	seqs := A{{X: 1, Y: &yes}, {X: 2}}
	both(t, &seqs, DecodeA, DecodeUPERA)
	enums := B{lists2543.EnumsMemberQ}
	both(t, &enums, DecodeB, DecodeUPERB)
	choices := C{{Present: lists2543.ChoicesMemberPrI, I: &five}}
	both(t, &choices, DecodeC, DecodeUPERC)
	nested := D{lists2543.NestedMember{{Z: 3}}}
	both(t, &nested, DecodeD, DecodeUPERD)
	numbers := F{1, 5}
	both(t, &numbers, DecodeF, DecodeUPERF)
	bits := G{{Bytes: []byte{0x80}, BitsUnused: 7}}
	both(t, &bits, DecodeG, DecodeUPERG)
	alias := H{{X: 7}}
	both(t, &alias, DecodeH, DecodeUPERH)
}

package modulerows

import (
	"encoding/hex"
	"errors"
	"reflect"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// A selected row without a value for the field permits none (X.682 10.6 NOTE,
// 10.20). A value set field member has the Type of the field (X.681 14.3) and
// a value of the set of the row (10.6 c): the octets are those of the type.

type rowsPDU[T any] interface {
	*T
	EncodeUPER() ([]byte, error)
}

func rowsCheck[T any, P rowsPDU[T]](t *testing.T, good bool, in P,
	octets string, dec func([]byte) (*T, error)) {
	t.Helper()
	b, err := hex.DecodeString(octets)
	if err != nil {
		t.Fatal(err)
	}
	enc, encErr := in.EncodeUPER()
	got, decErr := dec(b)
	if !good {
		if !errors.Is(encErr, rt.ErrConstraint) {
			t.Errorf("%+v: encode: %v", *in, encErr)
		}
		if !errors.Is(decErr, rt.ErrConstraint) {
			t.Errorf("%+v: decode %s: %v", *in, octets, decErr)
		}
		return
	}
	if encErr != nil || hex.EncodeToString(enc) != octets {
		t.Errorf("%+v: encode: %X, %v", *in, enc, encErr)
	}
	if decErr != nil || !reflect.DeepEqual(got, (*T)(in)) {
		t.Errorf("%+v: decode %s: %+v, %v", *in, octets, got, decErr)
	}
}

func TestRows(t *testing.T) {
	one, two, three, five, ten, thirty := int64(1), int64(2), int64(3),
		int64(5), int64(10), int64(30)

	rowsCheck(t, true, &TRow{1, &ten}, "8080808500", DecodeUPERTRow)
	rowsCheck(t, false, &TRow{2, &ten}, "8081008500", DecodeUPERTRow)
	rowsCheck(t, true, &TRow{2, nil}, "008100", DecodeUPERTRow)
	rowsCheck(t, true, &TRow{3, &thirty}, "8081808f00", DecodeUPERTRow)

	rowsCheck(t, true, &TOpen{2, TOpenValue{Present: TOpenValuePrINTEGER,
		INTEGER: &five}}, "0102020105", DecodeUPERTOpen)

	rowsCheck(t, true, &TPlain{10}, "010a", DecodeUPERTPlain)
	rowsCheck(t, false, &TPlain{7}, "0107", DecodeUPERTPlain)

	rowsCheck(t, true, &TSet{1, &two}, "8080808100", DecodeUPERTSet)
	rowsCheck(t, false, &TSet{1, &three}, "8080808180", DecodeUPERTSet)
	rowsCheck(t, true, &TSet{2, &three}, "8081008180", DecodeUPERTSet)
	rowsCheck(t, false, &TSet{2, &one}, "8081008080", DecodeUPERTSet)
	rowsCheck(t, false, &TSet{3, &one}, "8081808080", DecodeUPERTSet)
	rowsCheck(t, true, &TSet{3, nil}, "008180", DecodeUPERTSet)

	rowsCheck(t, true, &TAny{3}, "0103", DecodeUPERTAny)
	rowsCheck(t, false, &TAny{6}, "0106", DecodeUPERTAny)
}

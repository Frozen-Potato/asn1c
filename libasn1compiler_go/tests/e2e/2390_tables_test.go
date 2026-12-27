package moduletables

import (
	"encoding/hex"
	"errors"
	"reflect"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Every table constraint of a component is checked (X.680 49.1, X.682 10.6,
// 10.19 to 10.21): a good value is encoded and decoded back, a bad one is
// refused by both. The UPER octets are those which the encoder writes.

type tablesPDU[T any] interface {
	*T
	EncodeUPER() ([]byte, error)
}

func tablesCheck[T any, P tablesPDU[T]](t *testing.T, good bool, in P,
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

func TestSeveralTables(t *testing.T) {
	yes, five, s := true, int64(5), "a"

	// the table of the defined type and the component relation
	tablesCheck(t, true, &TValue{1, 10}, "0101010a", DecodeUPERTValue)
	tablesCheck(t, false, &TValue{1, 20}, "01010114", DecodeUPERTValue)
	tablesCheck(t, false, &TValue{2, 10}, "0102010a", DecodeUPERTValue)

	// two component relations
	tablesCheck(t, true,
		&TTwo{2, 2, TTwoValue{Present: TTwoValuePrINTEGER, INTEGER: &five}},
		"01020102020105", DecodeUPERTTwo)
	tablesCheck(t, false,
		&TTwo{1, 2, TTwoValue{Present: TTwoValuePrBOOLEAN, BOOLEAN: &yes}},
		"010101020180", DecodeUPERTTwo)
	tablesCheck(t, false,
		&TTwo{2, 3, TTwoValue{Present: TTwoValuePrINTEGER, INTEGER: &five}},
		"01020103020105", DecodeUPERTTwo)

	// the table of the defined type of an open type
	tablesCheck(t, true,
		&TDefined{2, TDefinedValue{Present: TDefinedValuePrINTEGER,
			INTEGER: &five}},
		"0102020105", DecodeUPERTDefined)
	tablesCheck(t, false,
		&TDefined{3, TDefinedValue{Present: TDefinedValuePrIA5String,
			IA5String: &s}},
		"01030201c2", DecodeUPERTDefined)

	// two simple tables
	tablesCheck(t, true, &TSimple{20}, "0114", DecodeUPERTSimple)
	tablesCheck(t, false, &TSimple{10}, "010a", DecodeUPERTSimple)
}

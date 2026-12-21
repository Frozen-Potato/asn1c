package e2e

import (
	"reflect"
	"testing"

	do "asn1cgo.test/go/do"
)

// Row 541: a member typed by a class field whose type is written in the
// class (CE.&o, a SEQUENCE written in place, and the other kinds) next to a
// table constrained open type is an ordinary member of its struct: it is
// converted as the type it is, in both directions, and round-trips through
// APER, UPER and JER.

func dopenRT[T any](t *testing.T, name string, v *T,
	enc []func() ([]byte, error), dec []func([]byte) (*T, error)) {
	t.Helper()
	for i := range enc {
		b, err := enc[i]()
		if err != nil {
			t.Fatalf("%s: encode %d: %v", name, i, err)
		}
		got, err := dec[i](b)
		if err != nil || !reflect.DeepEqual(got, v) {
			t.Fatalf("%s: codec %d: got=%+v err=%v want=%+v", name, i, got, err, v)
		}
	}
}

func dopI(v int64) *int64 { return &v }
func dopB(v bool) *bool   { return &v }

func TestDopenMembers(t *testing.T) {
	d := do.T1D{X: 5}
	t1 := &do.T1{C: 1, Value: do.T1Value{Present: do.T1ValuePrBOOLEAN, BOOLEAN: dopB(true)}, D: d}
	dopenRT(t, "T1", t1,
		[]func() ([]byte, error){t1.Encode, t1.EncodeUPER, t1.EncodeJER},
		[]func([]byte) (*do.T1, error){do.DecodeT1, do.DecodeUPERT1, do.DecodeJERT1})

	t2 := &do.T2{D: do.T2D{X: 99}, C: 2, Value: do.T2Value{Present: do.T2ValuePrINTEGER0255, INTEGER0255: dopI(200)}}
	dopenRT(t, "T2", t2,
		[]func() ([]byte, error){t2.Encode, t2.EncodeUPER, t2.EncodeJER},
		[]func([]byte) (*do.T2, error){do.DecodeT2, do.DecodeUPERT2, do.DecodeJERT2})

	// OPTIONAL: absent and present
	for _, p := range []*do.T3D{nil, {X: 7}} {
		t3 := &do.T3{C: 1, D: p, Value: do.T3Value{Present: do.T3ValuePrBOOLEAN, BOOLEAN: dopB(false)}, Z: 4}
		dopenRT(t, "T3", t3,
			[]func() ([]byte, error){t3.Encode, t3.EncodeUPER, t3.EncodeJER},
			[]func([]byte) (*do.T3, error){do.DecodeT3, do.DecodeUPERT3, do.DecodeJERT3})
	}

	// a CHOICE, a SEQUENCE OF, an ENUMERATED, named numbers, named bits
	// and an OCTET STRING written in the class
	for _, q := range []bool{false, true} {
		d := do.T4D{Present: do.T4DPrP, P: dopI(3)}
		if q {
			d = do.T4D{Present: do.T4DPrQ, Q: dopB(true)}
		}
		t4 := &do.T4{C: 2, Value: do.T4Value{Present: do.T4ValuePrINTEGER0255, INTEGER0255: dopI(17)},
			D: d, L: do.T4L{1, 2, 3}, E: 1, N: 2,
			B: do.BitString{Bytes: []byte{0xc0}, BitsUnused: 6}, S: []byte{1, 2, 3}}
		dopenRT(t, "T4", t4,
			[]func() ([]byte, error){t4.Encode, t4.EncodeUPER, t4.EncodeJER},
			[]func([]byte) (*do.T4, error){do.DecodeT4, do.DecodeUPERT4, do.DecodeJERT4})
	}

	e := int32(1)
	for _, p := range []*int32{nil, &e} {
		t5 := &do.T5{C: 1, Value: do.T5Value{Present: do.T5ValuePrBOOLEAN, BOOLEAN: dopB(true)}, D: do.T5D{X: 1}, E: p}
		dopenRT(t, "T5", t5,
			[]func() ([]byte, error){t5.Encode, t5.EncodeUPER, t5.EncodeJER},
			[]func([]byte) (*do.T5, error){do.DecodeT5, do.DecodeUPERT5, do.DecodeJERT5})
	}

	t6 := do.NewT6()
	t6.C = 1
	t6.Value = do.T6Value{Present: do.T6ValuePrBOOLEAN, BOOLEAN: dopB(true)}
	dopenRT(t, "T6", t6,
		[]func() ([]byte, error){t6.Encode, t6.EncodeUPER, t6.EncodeJER},
		[]func([]byte) (*do.T6, error){do.DecodeT6, do.DecodeUPERT6, do.DecodeJERT6})
}

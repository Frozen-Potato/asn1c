package e2e

import (
	"reflect"
	"testing"

	parr "asn1cgo.test/go/arr"
	pb "asn1cgo.test/go/b"
	pe "asn1cgo.test/go/e"
	msg "asn1cgo.test/go/m2581"
	pmath "asn1cgo.test/go/math"
	pn "asn1cgo.test/go/n"
	ps "asn1cgo.test/go/s"
	psd "asn1cgo.test/go/sd1"
	punsafe "asn1cgo.test/go/unsafe"
	pv "asn1cgo.test/go/v"
)

// Row 952: glue.go of a module which uses types of modules named like its own
// variables or like packages it imports.
func Test2581PackageNames(t *testing.T) {
	m := &msg.Msg{}
	m.S0 = pn.Seq0{A: 1, B: false}
	m.E0 = pn.En0(0)
	m.O0 = pn.Oct0{0, 1}
	n0 := pn.Num0(5)
	m.N0 = &n0
	m.Ls0 = msg.MsgLs0{{A: 7, B: true}}
	m.Le0 = msg.MsgLe0{1, 0}
	m.S1 = pv.Seq1{A: 2, B: false}
	m.E1 = pv.En1(0)
	m.O1 = pv.Oct1{1, 1}
	n1 := pv.Num1(5)
	m.N1 = &n1
	m.Ls1 = msg.MsgLs1{{A: 7, B: true}}
	m.Le1 = msg.MsgLe1{1, 0}
	m.S2 = pb.Seq2{A: 3, B: false}
	m.E2 = pb.En2(0)
	m.O2 = pb.Oct2{2, 1}
	n2 := pb.Num2(5)
	m.N2 = &n2
	m.Ls2 = msg.MsgLs2{{A: 7, B: true}}
	m.Le2 = msg.MsgLe2{1, 0}
	m.S3 = pe.Seq3{A: 4, B: false}
	m.E3 = pe.En3(0)
	m.O3 = pe.Oct3{3, 1}
	n3 := pe.Num3(5)
	m.N3 = &n3
	m.Ls3 = msg.MsgLs3{{A: 7, B: true}}
	m.Le3 = msg.MsgLe3{1, 0}
	m.S4 = ps.Seq4{A: 5, B: false}
	m.E4 = ps.En4(0)
	m.O4 = ps.Oct4{4, 1}
	n4 := ps.Num4(5)
	m.N4 = &n4
	m.Ls4 = msg.MsgLs4{{A: 7, B: true}}
	m.Le4 = msg.MsgLe4{1, 0}
	m.S5 = pmath.Seq5{A: 6, B: false}
	m.E5 = pmath.En5(0)
	m.O5 = pmath.Oct5{5, 1}
	n5 := pmath.Num5(5)
	m.N5 = &n5
	m.Ls5 = msg.MsgLs5{{A: 7, B: true}}
	m.Le5 = msg.MsgLe5{1, 0}
	m.S6 = punsafe.Seq6{A: 7, B: false}
	m.E6 = punsafe.En6(0)
	m.O6 = punsafe.Oct6{6, 1}
	n6 := punsafe.Num6(5)
	m.N6 = &n6
	m.Ls6 = msg.MsgLs6{{A: 7, B: true}}
	m.Le6 = msg.MsgLe6{1, 0}
	m.S7 = parr.Seq7{A: 8, B: false}
	m.E7 = parr.En7(0)
	m.O7 = parr.Oct7{7, 1}
	n7 := parr.Num7(5)
	m.N7 = &n7
	m.Ls7 = msg.MsgLs7{{A: 7, B: true}}
	m.Le7 = msg.MsgLe7{1, 0}
	m.S8 = psd.Seq8{A: 9, B: false}
	m.E8 = psd.En8(0)
	m.O8 = psd.Oct8{8, 1}
	n8 := psd.Num8(5)
	m.N8 = &n8
	m.Ls8 = msg.MsgLs8{{A: 7, B: true}}
	m.Le8 = msg.MsgLe8{1, 0}
	for _, c := range []struct {
		name string
		enc  func() ([]byte, error)
		dec  func([]byte) (*msg.Msg, error)
	}{
		{"BER", m.Encode, msg.DecodeMsg},
		{"UPER", m.EncodeUPER, msg.DecodeUPERMsg},
		{"JER", m.EncodeJER, msg.DecodeJERMsg},
	} {
		b, err := c.enc()
		if err != nil {
			t.Fatalf("%s: encode: %v", c.name, err)
		}
		got, err := c.dec(b)
		if err != nil {
			t.Fatalf("%s: decode %x: %v", c.name, b, err)
		}
		if !reflect.DeepEqual(got, m) {
			t.Errorf("%s: got %+v, want %+v", c.name, got, m)
		}
	}
}

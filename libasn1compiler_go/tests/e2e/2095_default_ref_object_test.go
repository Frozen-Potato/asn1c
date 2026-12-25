// KNOWN-ISSUES row 666 (tests/tests-asn1c-compiler/2095): a DEFAULT given as
// a value reference in a type written in an information object is the same
// default as in the type assigned by name: a member equal to it is not
// encoded (X.691 19.5) and an absent member is filled in by the decoder.
package e2e

import (
	"bytes"
	"fmt"
	"reflect"
	"testing"

	ref "asn1cgo.test/go/moduledefaultrefinobject"
)

func TestDefaultRefInObject(t *testing.T) {
	enc := func(f func() ([]byte, error)) []byte {
		t.Helper()
		b, err := f()
		if err != nil {
			t.Fatal(err)
		}
		return b
	}
	// The PDU with the given id, whose open type holds body
	pdu := func(id byte, body []byte) []byte {
		return append([]byte{1, id, byte(len(body))}, body...)
	}
	cases := []struct {
		id   byte
		body []byte // UPER of the type by name, every member at its default
		want string // and its fields
	}{
		{1, enc(ref.NewDrT().EncodeUPER), fmt.Sprintf("%+v", *ref.NewDrT())},
		{2, enc(ref.NewDrS().EncodeUPER), "{A:5 B:true}"},
		{3, []byte{0}, "{A:5}"},
		{4, []byte{0}, "{A:7 B:9 N:3 V:7 W:7}"},
	}
	for _, c := range cases {
		in := pdu(c.id, c.body)
		p, err := ref.DecodeUPERDrPDU(in)
		if err != nil {
			t.Fatalf("id %d: decode % x: %v", c.id, in, err)
		}
		alt := reflect.ValueOf(p.Value).Field(int(c.id))
		if alt.IsNil() {
			t.Fatalf("id %d: alternative %d is not set", c.id, c.id)
		}
		if got := fmt.Sprintf("%+v", alt.Elem().Interface()); got != c.want {
			t.Errorf("id %d: decoded %s, want %s", c.id, got, c.want)
		}
		if got := enc(p.EncodeUPER); !bytes.Equal(got, in) {
			t.Errorf("id %d: encoded % x, want % x", c.id, got, in)
		}
	}
}

package moduleparameterizedobjects

import (
	"bytes"
	"testing"
)

// Parameterized objects and object sets (X.683). The octets are those of the
// module written without parameters (check-2440 has the BER ones).
func TestParameterized(t *testing.T) {
	for _, in := range [][]byte{
		{0x01, 0x01, 0x01, 0x80},             // Ty = BOOLEAN
		{0x01, 0x02, 0x02, 0x01, 0x07},       // [5] INTEGER
		{0x01, 0x03, 0x01, 0x80},             // [0] Ty
		{0x01, 0x04, 0x03, 0x80, 0x83, 0x80}, // names of the template's module
		{0x01, 0x05, 0x01, 0x00},             // Foo of the actual's module
		{0x01, 0x06, 0x01, 0xa0},             // o.&T, INTEGER (0..7)
		{0x01, 0x07, 0x02, 0x01, 0x02},       // object set dummy
		{0x01, 0x08, 0x01, 0x00},             // a dummy passed on
		{0x01, 0x09, 0x01, 0x80},             // pn{n} in a set
		{0x01, 0x0a, 0x01, 0x01},             // SEQUENCE OF Ty
		{0x01, 0x0b, 0x01, 0x40},             // value set, (4..9)
		{0x01, 0x0c, 0x02, 0x01, 0x05},       // class dummy
		{0x01, 0x0e, 0x01, 0xc0},             // written in the template's module
		{0x01, 0x0f, 0x03, 0x01, 0x07, 0x80}, // automatic tags on a dummy
	} {
		a, err := DecodeUPERA(in)
		if err != nil {
			t.Fatalf("A %x: %v", in, err)
		}
		if out, err := a.EncodeUPER(); err != nil || !bytes.Equal(out, in) {
			t.Errorf("A %x: %x, %v", in, out, err)
		}
		b, err := DecodeUPERB(in)
		if err != nil {
			t.Fatalf("B %x: %v", in, err)
		}
		if out, err := b.EncodeUPER(); err != nil || !bytes.Equal(out, in) {
			t.Errorf("B %x: %x, %v", in, out, err)
		}
	}
	// outside of the object set {S1}
	if _, err := DecodeUPERA([]byte{0x01, 0x07, 0x02, 0x01, 0x03}); err == nil {
		t.Error("a value outside of {S1} is taken")
	}
}

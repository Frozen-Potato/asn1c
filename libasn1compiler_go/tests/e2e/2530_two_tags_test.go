package moduletwotags

import (
	"bytes"
	"testing"
)

// A tag written before another tag (X.680 31.2.1): the bytes are those of
// the same types written with a name for every inner tagged type.

type pdu interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

// The encodings of "d" are those of "h", and are read again
func same[D, H pdu](t *testing.T, d D, h H,
	direct func([]byte) (D, error)) {
	t.Helper()
	for i, enc := range [][2]func() ([]byte, error){
		{d.Encode, h.Encode}, {d.EncodeUPER, h.EncodeUPER},
		{d.EncodeJER, h.EncodeJER}} {
		a, errA := enc[0]()
		b, errB := enc[1]()
		if errA != nil || errB != nil || !bytes.Equal(a, b) {
			t.Fatalf("encoding %d: %x %x %v %v", i, a, b, errA, errB)
		}
		if i == 0 {
			again, err := direct(a)
			if err != nil {
				t.Fatal(err)
			}
			c, err := again.Encode()
			if err != nil || !bytes.Equal(a, c) {
				t.Errorf("read again: %x %x %v", a, c, err)
			}
		}
	}
}

func TestTwoTags(t *testing.T) {
	b, c, x := int64(2), int64(3), int64(4)
	same(t, &S{A: 1, B: &b, C: c, D: true, E: SE{Present: SEPrX, X: &x}},
		&HS{A: 1, B: (*U4)(&b), C: U6(c), D: true,
			E: U13{Present: U13PrX, X: &x}}, DecodeS)
}

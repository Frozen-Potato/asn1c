package m2450

import (
	"strings"
	"testing"
)

// Without -fopen-type-unknown a value of an object set which has no object
// cannot be read or written.
func TestEmptySetRefused(t *testing.T) {
	_, err := (&E{Id: 7}).EncodeUPER()
	if err == nil {
		t.Error("encoded")
	}
	// id 7, then the open type of one octet
	v, err := DecodeUPERE([]byte{0x01, 0x07, 0x01, 0x80})
	if err == nil {
		t.Errorf("decoded: %+v", v)
	} else if !strings.Contains(err.Error(), "E") {
		t.Error(err)
	}
	t.Log(err)
}

func TestNoTypeRefused(t *testing.T) {
	// an absent OPTIONAL open type is a value
	for _, in := range []*NB{{Id: 1}, {Id: 2}} {
		b, err := in.EncodeUPER()
		if err != nil {
			t.Fatal(err)
		}
		if back, err := DecodeUPERNB(b); err != nil || back.Value != nil {
			t.Errorf("NB %x: %+v, %v", b, back, err)
		}
	}
	for _, e := range []func() ([]byte, error){
		(&NA{Id: 1}).EncodeUPER, (&NC{Id: 1}).EncodeUPER,
	} {
		if b, err := e(); err == nil {
			t.Errorf("encoded: %x", b)
		}
	}
	if v, err := DecodeUPERNC([]byte{0x01, 0x07, 0x01, 0x80}); err == nil {
		t.Errorf("decoded: %+v", v)
	}
}

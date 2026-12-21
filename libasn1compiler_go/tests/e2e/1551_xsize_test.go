package e2e

import (
	"reflect"
	"testing"

	xs "asn1cgo.test/go/xs"
)

// An extensible SIZE accepts a value outside the root: it is encoded and
// decoded as an extension value (X.691 11.9), and the constraint check of
// the decoder accepts it (X.680 50.2 NOTE 6).
func TestXsizeExtensionValue(t *testing.T) {
	top := xs.Top{
		O: xs.Oct{1, 2, 3, 4, 5, 6},
		B: xs.Bit{Bytes: []byte{0xfc}, BitsUnused: 2},
		S: "abcdef",
	}
	aper, err := top.Encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := xs.DecodeTop(aper)
	if err != nil || !reflect.DeepEqual(*got, top) {
		t.Fatalf("APER round-trip: got=%+v err=%v want=%+v", got, err, top)
	}
	uper, err := top.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	got, err = xs.DecodeUPERTop(uper)
	if err != nil || !reflect.DeepEqual(*got, top) {
		t.Fatalf("UPER round-trip: got=%+v err=%v want=%+v", got, err, top)
	}
}

package e2e

import (
	"testing"

	"asn1cgo.test/go/jertext"
)

func TestJERAnnexBText(t *testing.T) {
	const want = `{"class":"r\"é\\\\d","capitalized":"Red","inherited":"RED","plain":"red"}`
	got, err := jertext.DecodeJERContainer([]byte(want))
	if err != nil {
		t.Fatal(err)
	}
	if got.Capitalized != jertext.MyEnumeratedRed ||
		got.Inherited != jertext.MyEnumeratedRed || got.Plain != jertext.MyEnumeratedRed {
		t.Fatalf("DecodeJERContainer = %+v", got)
	}
	encoded, err := got.EncodeJER()
	if err != nil || string(encoded) != want {
		t.Fatalf("EncodeJER = %s, %v, want %s", encoded, err, want)
	}
}

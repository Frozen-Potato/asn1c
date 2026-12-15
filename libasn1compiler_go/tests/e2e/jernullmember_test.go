package e2e

import (
	"testing"

	"asn1cgo.test/go/jernullmember"
)

func TestJERNullMember(t *testing.T) {
	in := `{"optInt":null,"defInt":null,"optStr":null,"optNull":null,"mandInt":42,"extOpt":null}`
	got, err := jernullmember.DecodeJERSeqNull([]byte(in))
	if err != nil {
		t.Fatalf("DecodeJERSeqNull(%s): %v", in, err)
	}
	if got.OptInt != nil || got.DefInt != 7 || got.OptStr != nil || got.OptNull == nil || got.MandInt != 42 || got.ExtOpt != nil {
		t.Fatalf("DecodeJERSeqNull unexpected fields: %+v", got)
	}
	enc, err := got.EncodeJER()
	if err != nil || string(enc) != `{"optNull":null,"mandInt":42}` {
		t.Fatalf("EncodeJER = %s, %v", enc, err)
	}

	setIn := `{"optInt":null,"defInt":null,"optNull":null,"mandInt":9}`
	setGot, err := jernullmember.DecodeJERSetNull([]byte(setIn))
	if err != nil {
		t.Fatalf("DecodeJERSetNull(%s): %v", setIn, err)
	}
	if setGot.OptInt != nil || setGot.DefInt != 7 || setGot.OptNull == nil || setGot.MandInt != 9 {
		t.Fatalf("DecodeJERSetNull unexpected fields: %+v", setGot)
	}
	setEnc, err := setGot.EncodeJER()
	if err != nil || string(setEnc) != `{"optNull":null,"mandInt":9}` {
		t.Fatalf("Set EncodeJER = %s, %v", setEnc, err)
	}
}

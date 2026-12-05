// JER of the open-type SEQUENCE / SET with renamed members and class fields
// (tests/e2e/renopen.asn); copied by tests/run-e2e.sh for its -gen-JER run.
package e2e

import (
	"bytes"
	"testing"

	ro "asn1cgo.test/go/renopen"
)

func TestJERRenOpen(t *testing.T) {
	in := ro.NewRenSeqId2(7)
	const want = `{"rid":2,"rprio":"ignore","rvalue":7}`
	got, err := in.EncodeJER()
	if err != nil {
		t.Fatalf("EncodeJER: %v", err)
	}
	if string(got) != want {
		t.Fatalf("EncodeJER = %s, want %s", got, want)
	}
	aper, err := in.Encode()
	if err != nil {
		t.Fatal(err)
	}
	for _, s := range []string{want, `{"rvalue":7,"rid":2,"rprio":"ignore"}`} {
		out, err := ro.DecodeJERRenSeq([]byte(s))
		if err != nil {
			t.Fatalf("DecodeJER(%s): %v", s, err)
		}
		b, err := out.Encode()
		if err != nil || !bytes.Equal(b, aper) {
			t.Fatalf("APER of DecodeJER(%s) = % x (%v), want % x", s, b, err, aper)
		}
	}
	if _, err := ro.DecodeJERRenSeq([]byte(`{"rid":99,"rprio":"ignore","rvalue":7}`)); err == nil {
		t.Error("DecodeJER of the id 99 succeeded")
	}
}

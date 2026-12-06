// JER of the OPTIONAL open type member (tests/e2e/optopen.asn); copied by
// tests/run-e2e.sh for its -gen-JER run.
package e2e

import (
	"bytes"
	"testing"

	oo "asn1cgo.test/go/optopen"
)

func TestJEROptOpen(t *testing.T) {
	cases := []struct {
		name string
		in   oo.OSeq
		want string
	}{
		{"present", oo.NewOSeqId2(7), `{"oid":2,"oprio":"ignore","oval":7}`},
		{"absent", oo.OSeq{Oid: 2, Oprio: oo.OPrioIgnore}, `{"oid":2,"oprio":"ignore"}`},
	}
	for _, c := range cases {
		got, err := c.in.EncodeJER()
		if err != nil {
			t.Fatalf("%s: EncodeJER: %v", c.name, err)
		}
		if string(got) != c.want {
			t.Fatalf("%s: EncodeJER = %s, want %s", c.name, got, c.want)
		}
		aper, err := c.in.Encode()
		if err != nil {
			t.Fatal(err)
		}
		out, err := oo.DecodeJEROSeq([]byte(c.want))
		if err != nil {
			t.Fatalf("%s: DecodeJER(%s): %v", c.name, c.want, err)
		}
		b, err := out.Encode()
		if err != nil || !bytes.Equal(b, aper) {
			t.Fatalf("%s: APER of DecodeJER = % x (%v), want % x", c.name, b, err, aper)
		}
	}
}

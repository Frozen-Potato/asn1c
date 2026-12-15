package e2e

import (
	"testing"

	"asn1cgo.test/go/jernametextforms"
)

func TestJERNameTextForms(t *testing.T) {
	in := `{"Σ":1,"A":true,"\n":2,"x-\tB-Ω":3,"ref-Σ":4}`
	got, err := jernametextforms.DecodeJERSeqForms([]byte(in))
	if err != nil {
		t.Fatalf("DecodeJERSeqForms(%s): %v", in, err)
	}
	if got.A != 1 || !got.B || got.C != 2 || got.D != 3 || got.E != 4 {
		t.Fatalf("DecodeJERSeqForms unexpected: %+v", got)
	}
	enc, err := got.EncodeJER()
	if err != nil || string(enc) != in {
		t.Fatalf("EncodeJER = %s, %v, want %s", enc, err, in)
	}

	for _, s := range []string{`"Ω"`, `"B"`, `"t\n3"`} {
		egot, err := jernametextforms.DecodeJEREnumForms([]byte(s))
		if err != nil {
			t.Fatalf("DecodeJEREnumForms(%s): %v", s, err)
		}
		eenc, err := egot.EncodeJER()
		if err != nil || string(eenc) != s {
			t.Fatalf("Enum EncodeJER = %s, %v, want %s", eenc, err, s)
		}
	}
}

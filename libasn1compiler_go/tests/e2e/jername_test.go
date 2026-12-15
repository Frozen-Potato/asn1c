package e2e

import (
	"testing"

	"asn1cgo.test/go/jername"
)

func TestJERAnnexBName(t *testing.T) {
	const present = `{"_A_":123,"_B_":true,"_C_":"Hello"}`
	const absent = `{"_B_":true,"_C_":"Hello"}`
	for _, tt := range []struct{ input, want string }{
		{present, present},
		{absent, absent},
		{`{"_C_":"Hello","_B_":true}`, absent},
	} {
		got, err := jername.DecodeJERMySequence1([]byte(tt.input))
		if err != nil || !got.B {
			t.Fatalf("DecodeJERMySequence1(%s) = %+v, %v", tt.input, got, err)
		}
		encoded, err := got.EncodeJER()
		if err != nil || string(encoded) != tt.want {
			t.Fatalf("EncodeJER = %s, %v, want %s", encoded, err, tt.want)
		}
	}
	// X.697 16.2 lets a later version name an addition "old": skipped.
	skipped, err := jername.DecodeJEROptionalNames([]byte(`{"old":4}`))
	if err != nil {
		t.Fatalf("DecodeJEROptionalNames: %v", err)
	}
	if encoded, err := skipped.EncodeJER(); err != nil || string(encoded) != `{}` {
		t.Fatalf("EncodeJER = %s, %v, want {}", encoded, err)
	}
}

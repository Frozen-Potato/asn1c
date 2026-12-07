// JER of a REAL (tests/e2e/real32.asn): X.697 23.4 gives a base 10 value as
// {"base10Value": number}; every decoder reads it as well as the JSON number
// (X.697 6.3). A Go REAL is a float32 or float64, a base 2 value, so the
// encoder writes the number; a base 10 value cannot be carried in Go.
// Copied by tests/run-e2e.sh for its -gen-JER run.
package e2e

import (
	"testing"

	r32 "asn1cgo.test/go/real32"
)

func TestJERReal32Base10Value(t *testing.T) {
	dec := jerDec["real32.RsM2"]
	if dec == nil {
		t.Fatalf("no DecodeJERRsM2")
	}
	for _, in := range []string{
		`{"a":true,"r":2.5}`,
		`{"a":true,"r":{"base10Value":2.5}}`,
		`{"a":true,"r":{ "base10Value" : 25E-1 }}`,
	} {
		v, err := dec([]byte(in))
		if err != nil {
			t.Errorf("DecodeJER(%s): %v", in, err)
			continue
		}
		m, ok := v.(*r32.RsM2)
		if !ok || !m.A || m.R != 2.5 {
			t.Errorf("DecodeJER(%s) = %+v, want a=true r=2.5", in, v)
			continue
		}
		js, err := m.EncodeJER()
		if err != nil {
			t.Errorf("EncodeJER: %v", err)
		} else if back, err := dec(js); err != nil || back.(*r32.RsM2).R != 2.5 {
			t.Errorf("EncodeJER(%s) = %s does not read back: %v", in, js, err)
		}
	}
	// the float narrowed type reads the object too
	if v, err := jerDec["real32.RsM"]([]byte(`{"a":true,"r":{"base10Value":-0.5}}`)); err != nil ||
		v.(*r32.RsM).R != -0.5 {
		t.Errorf("RsM base10Value: %+v, %v", v, err)
	}
	for _, bad := range []string{
		`{"a":true,"r":{}}`,
		`{"a":true,"r":{"base10Value":1,"base10Value":2}}`,
		`{"a":true,"r":{"base10value":1}}`,
		`{"a":true,"r":{"base10Value":"1"}}`,
		`{"a":true,"r":{"base10Value":1E400}}`,
	} {
		if v, err := dec([]byte(bad)); err == nil {
			t.Errorf("DecodeJER(%s) = %+v, want an error", bad, v)
		}
	}
}

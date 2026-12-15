package e2e

import (
	"testing"

	"asn1cgo.test/go/jerobjectgo"
)

// X.697 17 and 30.3: an OBJECT set-of is a JSON object, the name of a member
// is the JER encoding of the key.
func TestJEROBJECT(t *testing.T) {
	const want = `{"m":{"one":1,"two":2},"n":{"XDHASD":{"a":-3716,"b":true},"JJHAATU":{"a":916}},"o":[{"key":"k","value":3}]}`
	got, err := jerobjectgo.DecodeJERObHolder([]byte(want))
	if err != nil {
		t.Fatal(err)
	}
	if len(got.M) != 2 || got.M[0].Key != "one" || got.M[1].Value != 2 {
		t.Fatalf("M = %+v", got.M)
	}
	if got.N == nil || len(*got.N) != 2 || (*got.N)[0].K != "XDHASD" || (*got.N)[0].V.A != -3716 {
		t.Fatalf("N = %+v", got.N)
	}
	if len(got.O) != 1 || got.O[0].Key != "k" {
		t.Fatalf("O = %+v", got.O)
	}
	encoded, err := got.EncodeJER()
	if err != nil || string(encoded) != want {
		t.Fatalf("EncodeJER = %s, %v, want %s", encoded, err, want)
	}
	// Members in a different order, escapes in the names
	got, err = jerobjectgo.DecodeJERObHolder([]byte(`{"o":[],"m":{"aé\"":1}}`))
	if err != nil || len(got.M) != 1 || got.M[0].Key != "aé\"" {
		t.Fatalf("DecodeJERObHolder = %+v, %v", got, err)
	}
	encoded, err = got.EncodeJER()
	if err != nil || string(encoded) != "{\"m\":{\"aé\\\"\":1},\"o\":[]}" {
		t.Fatalf("EncodeJER = %s, %v", encoded, err)
	}
	for _, bad := range []string{
		`{"m":[{"key":"a","value":1}],"o":[]}`, // the array form of an OBJECT
		`{"m":{"a":"1"},"o":[]}`,
		`{"m":{},"o":{}}`, // NOT OBJECT: the array form is required
	} {
		if _, err := jerobjectgo.DecodeJERObHolder([]byte(bad)); err == nil {
			t.Errorf("accepted %s", bad)
		}
	}
}

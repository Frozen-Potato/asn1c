package e2e

import (
	"testing"

	"asn1cgo.test/go/jerarraygo"
)

// X.697 14 and 27.2: an ARRAY sequence is a JSON array with one element for
// each component; an absent one is null, the nulls at the end may be left out.
func TestJERArray(t *testing.T) {
	for _, tt := range []struct{ input, want string }{
		{`{"p":[1],"r":[]}`, `{"p":[1],"r":[]}`},
		{`{"p":[1,null,"z",7],"r":[]}`, `{"p":[1,null,"z",7],"r":[]}`},
		{`{"p":[1,false,null,null],"r":[]}`, `{"p":[1,false],"r":[]}`},
		{`{"p":[1,null,null,5],"r":[]}`, `{"p":[1],"r":[]}`},
		{`{"p":[1],"q":[1,true,3,"x"],"r":[[1,"c",true],[2,"d"]]}`, `{"p":[1],"q":[1,true,3,"x"],"r":[[1,"c",true],[2,"d"]]}`},
		{`{"p":[1],"q":[1,null,null,null],"r":[]}`, `{"p":[1],"q":[1],"r":[]}`},
		// elements of a later version of an extensible type are skipped
		{`{"p":[1],"q":[1,true,3,"x",99,"later"],"r":[]}`, `{"p":[1],"q":[1,true,3,"x"],"r":[]}`},
	} {
		got, err := jerarraygo.DecodeJERArHolder([]byte(tt.input))
		if err != nil {
			t.Fatalf("DecodeJERArHolder(%s): %v", tt.input, err)
		}
		encoded, err := got.EncodeJER()
		if err != nil || string(encoded) != tt.want {
			t.Fatalf("EncodeJER(%s) = %s, %v, want %s", tt.input, encoded, err, tt.want)
		}
	}
	got, err := jerarraygo.DecodeJERArHolder([]byte(`{"p":[1,null,"z"],"q":[1,null,3],"r":[[1,"c",true]]}`))
	if err != nil {
		t.Fatal(err)
	}
	if got.P.A != 1 || got.P.B != nil || got.P.C == nil || *got.P.C != "z" || got.P.D != 5 {
		t.Fatalf("P = %+v", got.P)
	}
	if got.Q == nil || got.Q.Ext1 == nil || got.Q.Ext1.C != 3 || got.Q.Ext1.D != nil {
		t.Fatalf("Q = %+v", got.Q)
	}
	// The trailing root component comes before the addition (27.2.1).
	if len(got.R) != 1 || got.R[0].A != 1 || got.R[0].C != "c" || got.R[0].B == nil || !*got.R[0].B {
		t.Fatalf("R = %+v", got.R)
	}
	for _, bad := range []string{
		`{"p":{"a":1},"r":[]}`,         // an object where the array is required
		`{"p":[],"r":[]}`,               // a mandatory component missing
		`{"p":[1,true,"x",5,6],"r":[]}`, // an element too many, the type is not extensible
		`{"p":[1],"q":[1,null,null,"x"],"r":[]}`, // a group with a missing mandatory component
		`{"p":[1],"r":[[1]]}`,           // the trailing root component is mandatory
	} {
		if _, err := jerarraygo.DecodeJERArHolder([]byte(bad)); err == nil {
			t.Errorf("accepted %s", bad)
		}
	}
}

// X.697 27.2.2: the null of a present mandatory component may be left out at
// the end of the array; the decoder reads the missing elements as nulls.
func TestJERArrayTrailingNull(t *testing.T) {
	for _, in := range []string{`[1,null,null]`, `[1,null]`, `[1]`} {
		got, err := jerarraygo.DecodeJERArTrail([]byte(in))
		if err != nil {
			t.Fatalf("DecodeJERArTrail(%s): %v", in, err)
		}
		if got.A != 1 || got.B != nil || got.C.Present != jerarraygo.ArNullChoicePrD || got.D != nil {
			t.Fatalf("DecodeJERArTrail(%s) = %+v", in, got)
		}
		if enc, err := got.EncodeJER(); err != nil || string(enc) != `[1,null,null]` {
			t.Fatalf("EncodeJER = %s, %v", enc, err)
		}
	}
	if _, err := jerarraygo.DecodeJERArTrail([]byte(`[]`)); err == nil {
		t.Error("accepted []")
	}
	got, err := jerarraygo.DecodeJERArOnlyNull([]byte(`[5]`))
	if err != nil || got.A != 5 {
		t.Fatalf("DecodeJERArOnlyNull([5]) = %+v, %v", got, err)
	}
	if _, err := jerarraygo.DecodeJERArOnlyNull([]byte(`[]`)); err == nil {
		t.Error("accepted []")
	}
}

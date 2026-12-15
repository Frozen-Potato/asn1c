package e2e

import (
	"testing"

	"asn1cgo.test/go/jerunwrappedgo"
)

// X.697 19 and 31.2: an UNWRAPPED choice is the encoding of its alternative;
// the decoder finds the alternative from the kind of the JSON value.
func TestJERUnwrapped(t *testing.T) {
	const want = `{"v":[1,2],"o":"s","l":[3,null,"t",{"w":"enabled"},true,[]],"plain":{"b":"s"}}`
	got, err := jerunwrappedgo.DecodeJERUwHolder([]byte(want))
	if err != nil {
		t.Fatal(err)
	}
	if got.V.Present != jerunwrappedgo.UwChoicePrE || len(*got.V.E) != 2 {
		t.Fatalf("V = %+v", got.V)
	}
	if got.O == nil || got.O.Present != jerunwrappedgo.UwWrappedPrB || *got.O.B != "s" {
		t.Fatalf("O = %+v", got.O)
	}
	kinds := []jerunwrappedgo.UwChoicePr{
		jerunwrappedgo.UwChoicePrA, jerunwrappedgo.UwChoicePrB, jerunwrappedgo.UwChoicePrD,
		jerunwrappedgo.UwChoicePrF, jerunwrappedgo.UwChoicePrC, jerunwrappedgo.UwChoicePrE,
	}
	if len(got.L) != len(kinds) {
		t.Fatalf("L = %+v", got.L)
	}
	for i, k := range kinds {
		if got.L[i].Present != k {
			t.Errorf("L[%d].Present = %d, want %d", i, got.L[i].Present, k)
		}
	}
	// NOT UNWRAPPED on a use of the alias keeps the wrapper object.
	if got.N.Present != jerunwrappedgo.UwWrappedPrB {
		t.Fatalf("N = %+v", got.N)
	}
	encoded, err := got.EncodeJER()
	if err != nil || string(encoded) != want {
		t.Fatalf("EncodeJER = %s, %v, want %s", encoded, err, want)
	}
	// The member names of an object tell the alternatives apart (19.2.3).
	for _, tt := range []struct {
		input string
		want  jerunwrappedgo.UwObjectsPr
	}{
		{`{"left":1}`, jerunwrappedgo.UwObjectsPrP},
		{`{"shared":true,"left":1}`, jerunwrappedgo.UwObjectsPrP},
		{`{"left2":1,"shared":false}`, jerunwrappedgo.UwObjectsPrQ},
		{`[3,true]`, jerunwrappedgo.UwObjectsPrS},
	} {
		obj, err := jerunwrappedgo.DecodeJERUwObjects([]byte(tt.input))
		if err != nil || obj.Present != tt.want {
			t.Fatalf("DecodeJERUwObjects(%s) = %+v, %v", tt.input, obj, err)
		}
	}
	for _, bad := range []string{`{"shared":true}`, `{"left":1,"left2":1}`, `"x"`, `7`, `[3]`} {
		if _, err := jerunwrappedgo.DecodeJERUwObjects([]byte(bad)); err == nil {
			t.Errorf("accepted %s", bad)
		}
	}
	// A wrapped value is refused where the choice is unwrapped.
	if _, err := jerunwrappedgo.DecodeJERUwHolder([]byte(`{"v":{"a":1},"l":[],"plain":{"b":"s"}}`)); err == nil {
		t.Error("accepted a wrapped value of an UNWRAPPED choice")
	}
}

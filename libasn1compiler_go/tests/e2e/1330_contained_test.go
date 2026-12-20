package e2e

import (
	"encoding/hex"
	"testing"

	tm "asn1cgo.test/go/timecontained"
)

// The useful time types as contained subtypes of TIME have the values and the
// encodings of their SETTINGS (X.680 38.4, 51.3.2, X.691 32.1.2).
var (
	containedPlain = tm.Plain{D: "P1D", A: "2020-01-01", O: "12:34:56",
		T: "2020-01-01T12:34:56", E: "P1D"}
	containedWritten = tm.Written{D: "P1D", A: "2020-01-01", O: "12:34:56",
		T: "2020-01-01T12:34:56", E: "P1D"}
)

func checkContained(t *testing.T, name, want string,
	plain func(*tm.Plain) ([]byte, error), written func(*tm.Written) ([]byte, error),
	decode func([]byte) (*tm.Plain, error)) {
	t.Helper()
	v, w := containedPlain, containedWritten
	b, err := plain(&v)
	if err != nil {
		t.Fatalf("%s: %v", name, err)
	}
	if want != "" && hex.EncodeToString(b) != want {
		t.Errorf("%s: %x, want %s", name, b, want)
	}
	if s, err := written(&w); err != nil || string(s) != string(b) {
		t.Errorf("%s: %x, with the settings written %x (%v)", name, b, s, err)
	}
	got, err := decode(b)
	if err != nil || got == nil || *got != v {
		t.Errorf("%s: round trip %x got %v (%v)", name, b, got, err)
	}
	for _, bad := range []tm.Plain{
		{D: "2020-01-01", A: v.A, O: v.O, T: v.T, E: v.E},
		{D: v.D, A: "2020", O: v.O, T: v.T, E: v.E},
		{D: v.D, A: v.A, O: "12:34", T: v.T, E: v.E},
		{D: v.D, A: v.A, O: v.O, T: "P1D", E: v.E},
		{D: v.D, A: v.A, O: v.O, T: v.T, E: "12:34:56"},
	} {
		if b, err := plain(&bad); err == nil {
			t.Errorf("%s: %v accepted: %x", name, bad, b)
		}
	}
}

func TestTimeContained(t *testing.T) {
	checkContained(t, "APER", "1004f00322e0f00322e2410040",
		(*tm.Plain).Encode, (*tm.Written).Encode, tm.DecodePlain)
	checkContained(t, "UPER", "1004f00322e0f00322e2410040",
		(*tm.Plain).EncodeUPER, (*tm.Written).EncodeUPER, tm.DecodeUPERPlain)
}

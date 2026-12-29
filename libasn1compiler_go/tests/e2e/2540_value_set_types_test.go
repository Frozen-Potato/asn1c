package moduletestvaluesettypes

// A value set type has a Go type of its own and is encoded as the type
// written with a subtype constraint (X.680 16.8).

import (
	"bytes"
	"testing"
)

const jer2540 = `{"s":1,"n":1,"e":"a","t":"bb","q":{"a":1},"m":5,` +
	`"d":1,"l":[1,2],"c":{"y":"a"},"p":{"p":3},"v":1,"id":2,"open":"a"}`

func TestValueSetTypes(t *testing.T) {
	var s Vs = 2
	p, err := DecodeJERBySet([]byte(jer2540))
	if err != nil {
		t.Fatal(err)
	}
	if p.S != 1 || len(p.L) != 2 || p.L[1] != s {
		t.Fatalf("decoded %+v", p)
	}
	der, err := p.Encode()
	if err != nil {
		t.Fatal(err)
	}
	q, err := DecodeByType(der)
	if err != nil {
		t.Fatal(err)
	}
	der2, err := q.Encode()
	if err != nil || !bytes.Equal(der, der2) {
		t.Fatalf("DER %x %x %v", der, der2, err)
	}
	uper, err := p.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	uper2, err := q.EncodeUPER()
	if err != nil || !bytes.Equal(uper, uper2) {
		t.Fatalf("UPER %x %x %v", uper, uper2, err)
	}
	p.S = 3
	if _, err := p.EncodeUPER(); err == nil {
		t.Fatal("3 is not in Vs")
	}
}

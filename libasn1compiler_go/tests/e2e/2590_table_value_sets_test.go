package e2e

import (
	"testing"

	c "asn1cgo.test/go/tablevaluesets2590"
)

// A value of a value set field is one of the sets of the selected objects
// (X.682 10.6 c, 10.19, 10.20).
func TestTableValueSets2590(t *testing.T) {
	check := func(what string, valid bool, err error) {
		if (err == nil) != valid {
			t.Errorf("%s: %v, want valid=%v", what, err, valid)
		}
	}
	for _, v := range []struct {
		id    int64
		v     byte
		valid bool
	}{{1, 1, true}, {1, 2, true}, {1, 3, false}, {2, 3, true}, {2, 1, false}} {
		_, err := (&c.Rel{Id: v.id, V: []byte{v.v}}).Encode()
		check("Rel", v.valid, err)
	}
	for _, v := range []struct {
		v     byte
		valid bool
	}{{1, true}, {3, true}, {9, false}} {
		_, err := (&c.Simple{V: []byte{v.v}}).Encode()
		check("Simple", v.valid, err)
	}
	for _, v := range []struct {
		k     byte
		v     int64
		valid bool
	}{{1, 5, true}, {1, 6, false}, {2, 6, true}, {3, 5, false}} {
		_, err := (&c.Keyed{K: []byte{v.k}, V: v.v}).Encode()
		check("Keyed", v.valid, err)
	}
}

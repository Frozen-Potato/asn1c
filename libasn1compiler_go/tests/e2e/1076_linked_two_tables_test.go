package e2e

import (
	"testing"

	lt "asn1cgo.test/go/golinkedtwotables"
)

// Both table constraints through a link field are checked
// (tests/e2e/1076-linked-two-tables.asn). Copied into the generated module
// by tests/run-e2e.sh (run_linked_two_tables).

func TestBothTablesAreChecked(t *testing.T) {
	obj := func(s string) error {
		v, err := lt.DecodeJERObj([]byte(s))
		if err == nil {
			_, err = v.Encode()
		}
		return err
	}
	list := func(s string) error {
		v, err := lt.DecodeJERList([]byte(s))
		if err == nil {
			_, err = v.Encode()
		}
		return err
	}
	for _, c := range []struct {
		dec   func(string) error
		in    string
		valid bool
	}{
		{obj, `{"id":1,"a":5,"v":10}`, true},
		{obj, `{"id":1,"a":5,"v":20}`, false},
		{obj, `{"id":2,"a":true,"v":20}`, false},
		{list, `{"id":1,"l":[5]}`, true},
		{list, `{"id":1,"l":[true]}`, false},
		{list, `{"id":2,"l":[5]}`, false},
	} {
		if err := c.dec(c.in); (err == nil) != c.valid {
			t.Errorf("%s: valid %v: %v", c.in, c.valid, err)
		}
	}
}

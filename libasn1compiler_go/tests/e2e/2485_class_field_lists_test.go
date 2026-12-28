package modulelistsofclassfieldelements

import (
	"reflect"
	"testing"
)

// Lists whose element is a class field typed in the class (X.681 14.1).

func TestListsOfClassFieldElements(t *testing.T) {
	for _, in := range []string{
		`{"id":1,"value":[{"x":1}]}`,
		`{"id":2,"value":["p","q"]}`,
		`{"id":3,"value":[{"y":1}]}`,
		`{"id":4,"value":[["q"],["p"]]}`,
		`{"id":5,"value":[{"a":true}]}`,
		`{"id":6,"value":[{"x":2}]}`,
	} {
		v, err := DecodeJERT([]byte(in))
		if err != nil {
			t.Fatalf("%s: %v", in, err)
		}
		for _, c := range []struct {
			enc func(*T) ([]byte, error)
			dec func([]byte) (*T, error)
		}{
			{(*T).Encode, DecodeT},
			{(*T).EncodeUPER, DecodeUPERT},
			{(*T).EncodeJER, DecodeJERT},
		} {
			b, err := c.enc(v)
			if err != nil {
				t.Fatalf("%s: %v", in, err)
			}
			got, err := c.dec(b)
			if err != nil || !reflect.DeepEqual(got, v) {
				t.Errorf("%s: %x: %+v, %v", in, b, got, err)
			}
		}
	}
}

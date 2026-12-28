package moduleconstructedclassfieldastype

import (
	"reflect"
	"testing"
)

// A class field whose constructed type is written in the class, named as the
// type written in an object (X.681 14.1).

func TestConstructedClassFieldAsType(t *testing.T) {
	for _, in := range []string{
		`{"id":1,"value":{"x":1}}`,
		`{"id":2,"value":{"y":3}}`,
		`{"id":3,"value":[true,false]}`,
		`{"id":4,"value":"q"}`,
		`{"id":5,"value":{"m":4}}`,
		`{"id":6,"value":{"x":2}}`,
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

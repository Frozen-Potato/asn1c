package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/module2780"
)

// Open types whose settings are instances of parameterized types: the
// generated code builds and each value comes back.
func TestOpenTypeInstance(t *testing.T) {
	for _, jer := range []string{
		`{"a":2,"b":{"id":1}}`, `{"a":4,"b":{"id":3}}`,
		`{"a":6,"b":2}`, `{"a":7,"b":{"x":5}}`,
	} {
		v, err := m.DecodeJERT([]byte(jer))
		if err != nil {
			t.Fatalf("%s: %v", jer, err)
		}
		for _, c := range []struct {
			enc func(*m.T) ([]byte, error)
			dec func([]byte) (*m.T, error)
		}{{(*m.T).Encode, m.DecodeT}, {(*m.T).EncodeUPER, m.DecodeUPERT}} {
			b, err := c.enc(v)
			if err != nil {
				t.Fatalf("%s: encode: %v", jer, err)
			}
			back, err := c.dec(b)
			if err != nil || !reflect.DeepEqual(back, v) {
				t.Errorf("%s: decode: got=%+v err=%v", jer, back, err)
			}
		}
	}
}

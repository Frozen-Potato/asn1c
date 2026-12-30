package module2657

import (
	"testing"

	"asn1cgo.test/go/asn1builtin"
)

// Encode takes the values which the inner constraints permit, no others.
func TestAssociatedInner(t *testing.T) {
	oid := []uint64{1, 2, 3}
	descriptor := "ab"
	for _, c := range []struct {
		size       int
		descriptor *string
		ok         bool
	}{{2, nil, true}, {3, nil, false}, {0, nil, false}, {1, &descriptor, false}} {
		data := make([]byte, c.size)
		v := A(asn1builtin.External{
			DirectReference:     &oid,
			DataValueDescriptor: c.descriptor,
			Encoding: asn1builtin.ExternalEncoding{
				Present:      asn1builtin.ExternalEncodingPrOctetAligned,
				OctetAligned: &data,
			},
		})
		b, err := v.Encode()
		if (err == nil) != c.ok {
			t.Fatalf("%d octets: %v", c.size, err)
		}
		if c.ok {
			if _, err := DecodeA(b); err != nil {
				t.Fatalf("decode: %v", err)
			}
		}
	}
}

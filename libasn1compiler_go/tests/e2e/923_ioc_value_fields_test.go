package e2e

import (
	"testing"

	f923 "asn1cgo.test/go/g923fields"
)

// Row 456 (923-ioc-value-fields.asn): the objects of the table have value
// fields of every built-in type; the Go package builds (the C table includes
// the header of each type) and both rows round-trip in Go (APER, UPER), the C
// converter re-encoding the Go bytes to the same bytes.
func TestIocValueFields(t *testing.T) {
	a := f923.NewG923MId1(f923.G923V{V: 200})
	b := f923.NewG923MId2(true)
	crossRun(t, []homeCase{
		homeMk("923/1", "G923M", &a, f923.DecodeG923M, f923.DecodeUPERG923M),
		homeMk("923/2", "G923M", &b, f923.DecodeG923M, f923.DecodeUPERG923M),
	})
}

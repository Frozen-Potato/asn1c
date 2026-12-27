// KNOWN-ISSUES rows 832, 833 (Go): the id of a table is typed by an instance of
// a parameterized type, of this module or of another one
package e2e

import (
	"testing"

	m "asn1cgo.test/go/mod2300"
	e "asn1cgo.test/go/mod2300e"
)

func Test2300IDInstance(t *testing.T) {
	ptr := func(v m.A2300) *m.A2300 { return &v }
	ok2299(t, ptr(m.NewA2300Id1(5)), "01010a", m.DecodeA2300)
	ok2299(t, ptr(m.NewA2300Id2(true)), "020180", m.DecodeA2300)
	v := m.NewA2300Id1(5)
	v.Type = 2 // the object of BOOLEAN
	no2299(t, &v, "", m.DecodeA2300)
	v.Type = 3 // no object of the set
	no2299(t, &v, "03010a", m.DecodeA2300)

	other := func(v e.B2300) *e.B2300 { return &v }
	ok2299(t, other(e.NewB2300Id1(5)), "01010a", e.DecodeB2300)
	ok2299(t, other(e.NewB2300Id2(true)), "020180", e.DecodeB2300)
	w := e.NewB2300Id1(5)
	w.Type = 3
	no2299(t, &w, "03010a", e.DecodeB2300)
}

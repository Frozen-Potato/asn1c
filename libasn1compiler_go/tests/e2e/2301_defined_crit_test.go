// KNOWN-ISSUES row 833 (Go): a member of a defined type which names a class
// field (TopC ::= CL.&crit), constrained by the id. The aligned PER octets are
// worked by hand from X.691, and are those of the C code of the module.
package e2e

import (
	"testing"

	m "asn1cgo.test/go/mod2301"
)

func Test2301DefinedCrit(t *testing.T) {
	ptr := func(v m.T2301) *m.T2301 { return &v }
	ok2299(t, ptr(m.NewT2301Id1(5)), "28010a", m.DecodeT2301)
	ok2299(t, ptr(m.NewT2301Id2(true)), "400180", m.DecodeT2301)

	v := m.NewT2301Id1(5)
	v.C = m.Crit2301Reject // the criticality of the other object
	no2299(t, &v, "20010a", m.DecodeT2301)
	v = m.NewT2301Id1(5)
	v.Id = 3 // no object of the set
	no2299(t, &v, "68010a", m.DecodeT2301)
	v.Id = 2 // the object of BOOLEAN
	no2299(t, &v, "", m.DecodeT2301)

	ignore, reject := m.Crit2301Ignore, m.Crit2301Reject
	u := m.NewU2301Id1(5)
	u.C = &ignore
	ok2299(t, &u, "800140010a", m.DecodeU2301)
	u.C = nil
	ok2299(t, &u, "0001010a", m.DecodeU2301)
	u.C = &reject
	no2299(t, &u, "800100010a", m.DecodeU2301)
}

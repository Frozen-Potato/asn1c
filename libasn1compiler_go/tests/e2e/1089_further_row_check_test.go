package e2e

import (
	"testing"

	fr "asn1cgo.test/go/modulefurtherrowcheck"
)

// Row 1089: the package of a module with a check of a row type builds, and the
// check refuses. Copied into the generated module by tests/run-e2e.sh
// (run_further_row_check).
func TestFurtherRowCheck(t *testing.T) {
	for _, c := range []struct {
		jer   string
		valid bool
	}{
		{`{"id":1,"v":5}`, true},
		{`{"id":1,"v":6}`, false},
		{`{"id":2,"v":true}`, true},
	} {
		m, err := fr.DecodeJERMsg([]byte(c.jer))
		if err == nil {
			_, err = m.Encode()
		}
		if (err == nil) != c.valid {
			t.Errorf("%s: %v", c.jer, err)
		}
	}
}

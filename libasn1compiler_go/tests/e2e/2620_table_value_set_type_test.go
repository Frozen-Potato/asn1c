// A defined type which is a value set field with a table constraint refuses a
// value which no object of the set permits (X.682 10.6 c).

package moduletablevaluesettype

import "testing"

func TestTableValueSetType(t *testing.T) {
	good, bad := Tu{1}, Tu{9}
	if _, err := (&A{M: &good}).Encode(); err != nil {
		t.Errorf("a value of the set: %v", err)
	}
	if _, err := (&A{M: &bad}).Encode(); err == nil {
		t.Error("a value of no set of an object was encoded")
	}
}

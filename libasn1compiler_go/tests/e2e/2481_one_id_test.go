package moduleobjectswithoneid

import (
	"reflect"
	"testing"
)

// Objects with one value of an &id which is not UNIQUE (X.682 10.19): each
// object which gives another constructor has one of its own. The values of
// every object, also of a later one of an id, go round in APER, UPER and
// JER; the type of no object of the id is refused.

func TestObjectsWithOneId(t *testing.T) {
	// one name for each constructor, objects which give the same one share it
	_ = []any{NewTId1BOOLEAN, NewTId1INTEGER, NewTId2, NewTId3BOOLEAN,
		NewTId3BOOLEAN2, NewTId4}
	if v := NewTId1INTEGER(7); v.Id != 1 || v.V != 2 ||
		v.Value.Present != TValuePrINTEGER || *v.Value.INTEGER != 7 {
		t.Errorf("NewTId1INTEGER: %+v", v)
	}
	if v := NewTId3BOOLEAN2(true); v.Id != 3 || v.V != 2 {
		t.Errorf("NewTId3BOOLEAN2: %+v", v)
	}
	values := []T{NewTId1BOOLEAN(true), NewTId2(), NewTId3BOOLEAN(false),
		NewTId3BOOLEAN2(true), NewTId4(), NewTId1INTEGER(0),
		NewTId1INTEGER(-100000)}
	codecs := []struct {
		name string
		enc  func(*T) ([]byte, error)
		dec  func([]byte) (*T, error)
	}{
		{"APER", (*T).Encode, DecodeT},
		{"UPER", (*T).EncodeUPER, DecodeUPERT},
		{"JER", (*T).EncodeJER, DecodeJERT},
	}
	for i := range values {
		for _, c := range codecs {
			b, err := c.enc(&values[i])
			if err != nil {
				t.Fatalf("%s value %d: %v", c.name, i, err)
			}
			got, err := c.dec(b)
			if err != nil {
				t.Fatalf("%s value %d: %x: %v", c.name, i, b, err)
			}
			if !reflect.DeepEqual(*got, values[i]) {
				t.Errorf("%s value %d: %x: got %+v", c.name, i, b, got)
			}
		}
	}
	bad := NewTId2()
	bad.Id = 1
	if b, err := bad.EncodeUPER(); err == nil {
		t.Errorf("encoded: %x", b)
	}
	if v, err := DecodeJERT([]byte(`{"id":2,"v":1,"value":1}`)); err == nil {
		t.Errorf("decoded: %+v", v)
	}
}

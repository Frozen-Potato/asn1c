package e2e

import (
	"reflect"
	"testing"

	m "asn1cgo.test/go/moduleiocsametypediffconstrok"
)

func TestConstrainedAlternatives(t *testing.T) {
	first := m.NewHolderId1(m.Sub{A: 7})
	second := m.NewHolderId2(m.Sub{A: 8})
	if first.Id != 1 || first.Value.Present != m.HolderValuePrSub || first.Value.Sub == nil ||
		second.Id != 2 || second.Value.Present != m.HolderValuePrSub2 || second.Value.Sub2 == nil {
		t.Fatal("incorrect open type alternatives")
	}
	for _, v := range []*m.Holder{&first, &second} {
		for _, codec := range []struct {
			encode func() ([]byte, error)
			decode func([]byte) (*m.Holder, error)
		}{{v.Encode, m.DecodeHolder}, {v.EncodeUPER, m.DecodeUPERHolder}} {
			b, err := codec.encode()
			if err != nil {
				t.Fatal(err)
			}
			got, err := codec.decode(b)
			if err != nil || !reflect.DeepEqual(got, v) {
				t.Errorf("id %d decoded %+v, error %v", v.Id, got, err)
			}
		}
	}
}

package moduleclassfieldinobjecttype

import (
	"reflect"
	"testing"
)

// Class fields named in a type which is written in an object (X.681 11.7,
// 14.1): every alternative goes round in APER, UPER and JER.

func TestClassFieldInObjectType(t *testing.T) {
	values := []T{
		NewTId1(5),
		NewTId3(TValueSEQUENCEOFCLIdInner{1, 2, 1}),
		NewTId4(TValueSEQUENCEOFCLV{true, false}),
		NewTId5(TValueSEQUENCEOFCLS{{X: 7}, {X: -8}}),
		NewTId7(TValueSETOFSEQUENCEOFCLId{{4, 5}}),
		NewTId8(TValueSEQUENCEACLSBCLECSEQUENCEOFCLId{
			A: TValueSEQUENCEACLSBCLECSEQUENCEOFCLIdA{X: 9}, B: 1,
			C: TValueSEQUENCEACLSBCLECSEQUENCEOFCLIdC{10}}),
		NewTId9(TValueCHOICEACLSBSEQUENCEOFCLV{
			Present: TValueCHOICEACLSBSEQUENCEOFCLVPrB,
			B:       &TValueCHOICEACLSBSEQUENCEOFCLVB{true}}),
	}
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
				t.Fatalf("%s id %d: %v", c.name, values[i].Id, err)
			}
			got, err := c.dec(b)
			if err != nil {
				t.Fatalf("%s id %d: %x: %v", c.name, values[i].Id, b, err)
			}
			if !reflect.DeepEqual(*got, values[i]) {
				t.Errorf("%s id %d: %x: got %+v", c.name, values[i].Id, b, got)
			}
		}
	}
}

package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	ig "asn1cgo.test/go/moduleimpliedgroups"
)

// With EXTENSIBILITY IMPLIED a [[ ]] group has no extension marker of its own
// (X.680 13.4, X.691 19.9): these are the octets of the module with every
// marker written out, as the C codec writes them (check-2853).
func TestImpliedGroups(t *testing.T) {
	yes := true
	v := &ig.T{
		G: ig.TG{A: 1, Ext1: &ig.TGExt1{B: 2, C: &yes}},
		S: ig.TS{A: 1, Ext1: &ig.TSExt1{B: 2, C: &yes}, Ext2: &ig.TSExt2{D: &struct{}{}}},
		N: ig.TN{A: 1, Ext1: &ig.TNExt1{B: ig.TNExt1B{X: 3}}},
	}
	for _, c := range []struct {
		name, want string
		enc        func(*ig.T) ([]byte, error)
		dec        func([]byte) (*ig.T, error)
	}{
		{"aper", "4001010104800102808001010380048001028001808001010103000103",
			(*ig.T).Encode, ig.DecodeT},
		{"uper", "40404040e020502020207038081400180808080818040c00",
			(*ig.T).EncodeUPER, ig.DecodeUPERT},
	} {
		want, _ := hex.DecodeString(c.want)
		got, err := c.enc(v)
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
		} else if !reflect.DeepEqual(got, want) {
			t.Errorf("%s: Go writes %x, want %x", c.name, got, want)
		}
		back, err := c.dec(want)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s: decode: got=%+v err=%v", c.name, back, err)
		}
	}
}

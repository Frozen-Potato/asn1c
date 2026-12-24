package e2e

import (
	"bytes"
	"encoding/hex"
	"reflect"
	"strings"
	"testing"

	om "asn1cgo.test/go/moduleopentypeobjectmodule"
	omb "asn1cgo.test/go/moduleopentypeobjectmoduleb"
)

// Objects of one set whose types are written with the same text in modules
// that give its names different meanings each have an alternative of their
// own, with the types and constraints of the module that writes them. The
// octets are those of check-1940 (X.691).

func omI(v int64) *int64    { return &v }
func omB(v []byte) *[]byte { return &v }

func TestOpenTypeObjectModules(t *testing.T) {
	enumA := om.PDUVENUMERATEDXYMax(7)
	enumB := om.PDUVENUMERATEDXYMax2(1000)
	ten := []byte("ABCDEFGHIJ")
	cases := []struct {
		id         int64
		value      om.PDUValue
		uper, aper string
	}{
		{1, om.PDUValue{Present: om.PDUValuePrINTEGER0Max, INTEGER0Max: omI(5)},
			"010101A0", "010101A0"},
		{2, om.PDUValue{Present: om.PDUValuePrINTEGER0Max2, INTEGER0Max2: omI(500)},
			"0102027D00", "01020201F4"},
		{3, om.PDUValue{Present: om.PDUValuePrSEQUENCEAINTEGER0MaxTT,
			SEQUENCEAINTEGER0MaxTT: &om.PDUVSEQUENCEAINTEGER0MaxTT{
				A: 500, T: omb.ModuleOpenTypeObjectModuleBT(70000)}},
			"0103047D222E00", "01030601F480011170"},
		{4, om.PDUValue{Present: om.PDUValuePrSEQUENCEAINTEGER0MaxTT2,
			SEQUENCEAINTEGER0MaxTT2: &om.PDUVSEQUENCEAINTEGER0MaxTT2{
				A: 5, T: om.ModuleOpenTypeObjectModuleT(2)}},
			"010401B0", "010401B0"},
		{5, om.PDUValue{Present: om.PDUValuePrOCTETSTRINGSIZE1Max,
			OCTETSTRINGSIZE1Max: omB(ten[:2])}, "010503282840", "010503204142"},
		{6, om.PDUValue{Present: om.PDUValuePrOCTETSTRINGSIZE1Max2,
			OCTETSTRINGSIZE1Max2: omB(ten)},
			"01060C02505090D1115191D2125280", "01060C00094142434445464748494A"},
		{7, om.PDUValue{Present: om.PDUValuePrENUMERATEDXYMax,
			ENUMERATEDXYMax: &enumA}, "01070180", "01070180"},
		{8, om.PDUValue{Present: om.PDUValuePrENUMERATEDXYMax2,
			ENUMERATEDXYMax2: &enumB}, "01080180", "01080180"},
		{11, om.PDUValue{Present: om.PDUValuePrSEQUENCENINTEGERFBOOLEAN,
			SEQUENCENINTEGERFBOOLEAN: &om.PDUVSEQUENCENINTEGERFBOOLEAN{N: 5, F: true}},
			"010B03010580", "010B03010580"},
		{12, om.PDUValue{Present: om.PDUValuePrSEQUENCENINTEGERFBOOLEAN2,
			SEQUENCENINTEGERFBOOLEAN2: &om.PDUVSEQUENCENINTEGERFBOOLEAN2{N: 5, F: true}},
			"010C03010580", "010C03010580"},
		{15, om.PDUValue{Present: om.PDUValuePrINTEGER0Max, INTEGER0Max: omI(5)},
			"010F01A0", "010F01A0"},
	}
	for _, c := range cases {
		in := &om.PDU{Id: c.id, Value: c.value}
		codecs := []struct {
			name string
			want string
			enc  func() ([]byte, error)
			dec  func([]byte) (*om.PDU, error)
		}{
			{"UPER", c.uper, in.EncodeUPER, om.DecodeUPERPDU},
			{"APER", c.aper, in.Encode, om.DecodePDU},
			{"JER", "", in.EncodeJER, om.DecodeJERPDU},
		}
		for _, k := range codecs {
			b, err := k.enc()
			if err != nil {
				t.Fatalf("id %d %s: encode: %v", c.id, k.name, err)
			}
			if k.want != "" {
				want, err := hex.DecodeString(strings.ToLower(k.want))
				if err != nil || !bytes.Equal(b, want) {
					t.Fatalf("id %d %s: got %X, want %s", c.id, k.name, b, k.want)
				}
			}
			got, err := k.dec(b)
			if err != nil || !reflect.DeepEqual(got, in) {
				t.Fatalf("id %d %s: decode: got=%+v err=%v", c.id, k.name, got, err)
			}
		}
	}

	// the bounds are those of each module's `max`
	for _, bad := range []*om.PDU{
		{Id: 1, Value: om.PDUValue{Present: om.PDUValuePrINTEGER0Max, INTEGER0Max: omI(8)}},
		{Id: 2, Value: om.PDUValue{Present: om.PDUValuePrINTEGER0Max2, INTEGER0Max2: omI(1001)}},
	} {
		if b, err := bad.Encode(); err == nil {
			t.Fatalf("id %d out of range: encoded as %X", bad.Id, b)
		}
	}
}

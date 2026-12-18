package e2e

import (
	"testing"

	f "asn1cgo.test/go/fields942"
	o "asn1cgo.test/go/objects941"
)

func TestObjectInstances(t *testing.T) {
	pair := o.Pair941P0{P: true}
	shared := o.Top941Value{Present: o.Top941ValuePrPair941, Pair941: &pair}
	bound := o.Top941Value{Present: o.Top941ValuePrBound941, Bound941: &o.Bound941P0{X: 6}}
	nested := o.Nested941Value{Present: o.Nested941ValuePrPair941, Pair941: &o.Pair941P1{P: pair, Q: pair}}
	imported := o.Import941Value{Present: o.Import941ValuePrPair941, Pair941: &o.Pair941P2{Q: true}}
	crossRun(t, []homeCase{
		homeMk("941/1", "Top941", &o.Top941{Id: 1, Value: shared}, o.DecodeTop941, o.DecodeUPERTop941),
		homeMk("941/2", "Top941", &o.Top941{Id: 2, Value: shared}, o.DecodeTop941, o.DecodeUPERTop941),
		homeMk("941/3", "Top941", &o.Top941{Id: 3, Value: bound}, o.DecodeTop941, o.DecodeUPERTop941),
		homeMk("941/4", "Nested941", &o.Nested941{Id: 4, Value: nested}, o.DecodeNested941, o.DecodeUPERNested941),
		homeMk("941/5", "Import941", &o.Import941{Id: 5, Value: imported}, o.DecodeImport941, o.DecodeUPERImport941),
	})
}

func TestFixedFields(t *testing.T) {
	yes := true
	crossRun(t, []homeCase{
		homeMk("942/Int", "Int942", &f.Int942{Id: 5, Value: f.Int942Value{Present: f.Int942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeInt942, f.DecodeUPERInt942),
		homeMk("942/Range", "Range942", &f.Range942{Id: 6, Value: f.Range942Value{Present: f.Range942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeRange942, f.DecodeUPERRange942),
		homeMk("942/Enum", "Enum942", &f.Enum942{Id: f.Color942Blue, Value: f.Enum942Value{Present: f.Enum942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeEnum942, f.DecodeUPEREnum942),
		homeMk("942/Text", "Text942", &f.Text942{Id: "hi", Value: f.Text942Value{Present: f.Text942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeText942, f.DecodeUPERText942),
		homeMk("942/Oct", "Oct942", &f.Oct942{Id: []byte{0xab}, Value: f.Oct942Value{Present: f.Oct942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeOct942, f.DecodeUPEROct942),
		homeMk("942/Seq", "Seq942", &f.Seq942{Id: f.Seq942Id{N: 3}, Value: f.Seq942Value{Present: f.Seq942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeSeq942, f.DecodeUPERSeq942),
		homeMk("942/Far", "Far942", &f.Far942{Id: 8, Value: f.Far942Value{Present: f.Far942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeFar942, f.DecodeUPERFar942),
		homeMk("942/Chain", "Chain942", &f.Chain942{Id: 9, Value: f.Chain942Value{Present: f.Chain942ValuePrBOOLEAN, BOOLEAN: &yes}}, f.DecodeChain942, f.DecodeUPERChain942),
	})
}

// An open type whose object set writes a CHOICE with a constructed
// alternative written inline (tests/e2e/icalt.asn): with
// -findirect-choice that alternative is a pointer in the C union, and so is a
// constructed alternative of a CHOICE inside a SEQUENCE or a CHOICE. The
// generated C converters must compile (the pointer is passed as the pointer)
// and agree with the C codec. Copied into the generated module by
// tests/run-e2e.sh together with seqof_test.go (siCase helpers), bits_test.go
// (bsXML) and default_test.go (the C converter).
//
// Per value: the C converter turns the XER into APER and UPER; Go decodes
// both, re-encodes them to the same bytes and decodes the UPER bytes to the
// same value as the APER ones. A value of the wrong id is refused.
package e2e

import (
	"bytes"
	"reflect"
	"testing"

	ic "asn1cgo.test/go/icalt"
)

// the value of the open type for each id of the object set
var icXer = map[int]string{
	1: "<CHOICE><b><w>3</w></b></CHOICE>",
	2: "<CHOICE><b><c><z>2</z></c></b></CHOICE>",
	3: "<SEQUENCE><q><b><w>1</w></b></q></SEQUENCE>",
	4: "<CHOICE><b><w>3</w></b></CHOICE>",
	5: "<CHOICE><b><INTEGER>1</INTEGER><INTEGER>7</INTEGER></b></CHOICE>",
	6: "<CHOICE><b><w>2</w></b></CHOICE>",
}

// the value of the open type selecting the other, BOOLEAN alternative
var icXerBool = map[int]string{
	1: "<CHOICE><a><true/></a></CHOICE>",
	2: "<CHOICE><b><d><true/></d></b></CHOICE>",
	3: "<SEQUENCE><q><a><true/></a></q></SEQUENCE>",
	4: "<CHOICE><a><false/></a></CHOICE>",
	5: "<CHOICE><a><true/></a></CHOICE>",
	6: "<CHOICE><a><true/></a></CHOICE>",
}

type icPdu struct {
	pdu  string
	xml  func(id int, v string) string
	dec  func([]byte) (any, error)
	decU func([]byte) (any, error)
	enc  func(any) ([]byte, error)
	encU func(any) ([]byte, error)
}

func icNum(id int) string { return itoa(int64(id)) }

func icPdus() []icPdu {
	return []icPdu{
		{"IcO", func(id int, v string) string {
			return "<IcO><type>" + icNum(id) + "</type><value>" + v + "</value></IcO>"
		},
			func(b []byte) (any, error) { return ic.DecodeIcO(b) },
			func(b []byte) (any, error) { return ic.DecodeUPERIcO(b) },
			func(v any) ([]byte, error) { return v.(*ic.IcO).Encode() },
			func(v any) ([]byte, error) { return v.(*ic.IcO).EncodeUPER() }},
		{"IcM", func(id int, v string) string {
			return "<IcM><type>" + icNum(id) + "</type><o-x>" + v + "</o-x></IcM>"
		},
			func(b []byte) (any, error) { return ic.DecodeIcM(b) },
			func(b []byte) (any, error) { return ic.DecodeUPERIcM(b) },
			func(v any) ([]byte, error) { return v.(*ic.IcM).Encode() },
			func(v any) ([]byte, error) { return v.(*ic.IcM).EncodeUPER() }},
		{"IcOpt", func(id int, v string) string {
			return "<IcOpt><type>" + icNum(id) + "</type><o>" + v + "</o></IcOpt>"
		},
			func(b []byte) (any, error) { return ic.DecodeIcOpt(b) },
			func(b []byte) (any, error) { return ic.DecodeUPERIcOpt(b) },
			func(v any) ([]byte, error) { return v.(*ic.IcOpt).Encode() },
			func(v any) ([]byte, error) { return v.(*ic.IcOpt).EncodeUPER() }},
		{"IcList", func(id int, v string) string {
			return "<IcList><SEQUENCE><type>" + icNum(id) + "</type><o>" + v + "</o></SEQUENCE></IcList>"
		},
			func(b []byte) (any, error) { return ic.DecodeIcList(b) },
			func(b []byte) (any, error) { return ic.DecodeUPERIcList(b) },
			func(v any) ([]byte, error) { return v.(*ic.IcList).Encode() },
			func(v any) ([]byte, error) { return v.(*ic.IcList).EncodeUPER() }},
	}
}

func TestIcAlt(t *testing.T) {
	bin := converter(t)
	for _, p := range icPdus() {
		for _, tab := range []map[int]string{icXer, icXerBool} {
			for id := 1; id <= 6; id++ {
				x := p.xml(id, tab[id])
				name := p.pdu + "-" + icNum(id) + "-" + tab[id]
				sc := siCase{name: name, pdu: p.pdu, xer: x}
				aper, ok := siConv(t, bin, sc, []byte(x), "-ixer", "-oaper")
				if !ok {
					continue
				}
				uper, ok := siConv(t, bin, sc, []byte(x), "-ixer", "-oper")
				if !ok {
					continue
				}
				va, err := p.dec(aper)
				if err != nil {
					t.Errorf("%s: DecodeAPER % x: %v", name, aper, err)
					continue
				}
				if re, err := p.enc(va); err != nil || !bytes.Equal(re, aper) {
					t.Errorf("%s: APER re-encode % x (%v), want % x", name, re, err, aper)
				}
				vu, err := p.decU(uper)
				if err != nil {
					t.Errorf("%s: DecodeUPER % x: %v", name, uper, err)
					continue
				}
				if !reflect.DeepEqual(va, vu) {
					t.Errorf("%s: UPER decode %+v != APER decode %+v", name, vu, va)
				}
				if re, err := p.encU(vu); err != nil || !bytes.Equal(re, uper) {
					t.Errorf("%s: UPER re-encode % x (%v), want % x", name, re, err, uper)
				}
				// and back to XER through the C converter from the Go bytes
				if xer, ok := siConv(t, bin, sc, aper, "-iaper", "-oxer"); ok && bsXML(xer) != x {
					t.Errorf("%s: C XER of the APER bytes = %s, want %s", name, bsXML(xer), x)
				}
			}
		}
	}
}

// the id selects the type: an alternative of the wrong id is not decoded
func TestIcAltWrongId(t *testing.T) {
	bin := converter(t)
	p := icPdus()[0]
	sc := siCase{name: "wrong-id", pdu: p.pdu}
	good, ok := siConv(t, bin, sc, []byte(p.xml(1, icXer[1])), "-ixer", "-oaper")
	if !ok {
		return
	}
	v, err := p.dec(good)
	if err != nil {
		t.Fatal(err)
	}
	o := v.(*ic.IcO)
	if o.Type != 1 || o.Value.Present != ic.IcOValuePrCHOICEABOOLEANBSEQUENCEWINTEGER03 {
		t.Errorf("DecodeIcO = %+v", o)
	}
	o.Type = 3
	if b, err := o.Encode(); err == nil {
		t.Errorf("id 3 with the value of id 1 encoded % x", b)
	}
}

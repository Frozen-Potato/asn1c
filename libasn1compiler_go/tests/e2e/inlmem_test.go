// An open type member that is not named value, whose object set has
// constructed types written in the objects (tests/e2e/inlmem.asn): the C
// alternatives are struct <X>__<member>__<alt> and the Go types follow. The
// member o, o-x (a hyphen), in a SET, before or after its id, OPTIONAL, in an
// enclosing type of the id, in an extension addition, in a [[ ]] group, and
// the element of a SEQUENCE OF. Copied into the generated module by
// tests/run-e2e.sh together with groupopen_test.go (the goCase helpers),
// seqof_test.go (siCase helpers), bits_test.go (bsXML) and default_test.go
// (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte and Go decodes what C encoded. An
// id that does not select the value is refused.
package e2e

import (
	"bytes"
	"reflect"
	"testing"

	im "asn1cgo.test/go/inlmem"
)

// imIDs are the ids of the object set: BOOLEAN, SEQUENCE, SEQUENCE OF, CHOICE,
// SET, SEQUENCE with an inline SEQUENCE and CHOICE, ENUMERATED. The Go union
// has one pointer field per id, after Present, in this order.
var imIDs = []int{1, 5, 6, 7, 8, 9, 10}

var imXer = map[int]string{
	1:  "<BOOLEAN><true/></BOOLEAN>",
	5:  "<SEQUENCE><y>3</y></SEQUENCE>",
	6:  "<SEQUENCE_OF><INTEGER>1</INTEGER><INTEGER>7</INTEGER></SEQUENCE_OF>",
	7:  "<CHOICE><b>2</b></CHOICE>",
	8:  "<SET><p>9</p><q><true/></q></SET>",
	9:  "<SEQUENCE><n><b><true/></b></n><c><q>3</q></c></SEQUENCE>",
	10: "<ENUMERATED><green/></ENUMERATED>",
}

func imIdx(id int) int {
	for i, v := range imIDs {
		if v == id {
			return i + 1
		}
	}
	panic("id")
}

func imInt(v reflect.Value, name string, n int64) { v.FieldByName(name).SetInt(n) }

// imUnion selects the alternative id of the value union u (a pointer to the
// generated <X>Value struct) and fills it as imXer says.
func imUnion(u any, id int) {
	v := reflect.ValueOf(u).Elem()
	v.FieldByName("Present").SetInt(int64(imIdx(id)))
	f := v.Field(imIdx(id))
	p := reflect.New(f.Type().Elem())
	e := p.Elem()
	switch id {
	case 1:
		e.SetBool(true)
	case 5:
		imInt(e, "Y", 3)
	case 6:
		e.Set(reflect.ValueOf([]int64{1, 7}))
	case 7:
		imInt(e, "Present", 2)
		b := int64(2)
		e.FieldByName("B").Set(reflect.ValueOf(&b))
	case 8:
		imInt(e, "P", 9)
		t := true
		e.FieldByName("Q").Set(reflect.ValueOf(&t))
	case 9:
		e.FieldByName("N").FieldByName("B").SetBool(true)
		c := e.FieldByName("C")
		imInt(c, "Present", 2)
		q := int64(3)
		c.FieldByName("Q").Set(reflect.ValueOf(&q))
	case 10:
		e.SetInt(1)
	}
	f.Set(p)
}

func imValue[T any](id int) T {
	var u T
	imUnion(&u, id)
	return u
}

func inlMemCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for _, id := range imIDs {
		n := func(base string) string { return base + goNum2(id) }
		code := int64(id)
		tp := "<type>" + goNum2(id) + "</type>"
		x := imXer[id]

		add(goMk(n("imo-"), "ImO", "<ImO>"+tp+"<o>"+x+"</o></ImO>",
			im.ImO{Type: code, Value: imValue[im.ImOValue](id)},
			im.DecodeImO, im.DecodeUPERImO, (*im.ImO).EncodeUPER))
		add(goMk(n("imox-"), "ImOx", "<ImOx>"+tp+"<o-x>"+x+"</o-x></ImOx>",
			im.ImOx{Type: code, Value: imValue[im.ImOxValue](id)},
			im.DecodeImOx, im.DecodeUPERImOx, (*im.ImOx).EncodeUPER))
		add(goMk(n("imset-"), "ImSet", "<ImSet>"+tp+"<o>"+x+"</o></ImSet>",
			im.ImSet{Type: code, Value: imValue[im.ImSetValue](id)},
			im.DecodeImSet, im.DecodeUPERImSet, (*im.ImSet).EncodeUPER))
		add(goMk(n("imafter-"), "ImAfter", "<ImAfter><a><true/></a><o>"+x+"</o>"+tp+"</ImAfter>",
			im.ImAfter{A: true, Type: code, Value: imValue[im.ImAfterValue](id)},
			im.DecodeImAfter, im.DecodeUPERImAfter, (*im.ImAfter).EncodeUPER))
		ov := imValue[im.ImOptValue](id)
		add(goMk(n("imopt-"), "ImOpt", "<ImOpt>"+tp+"<o>"+x+"</o></ImOpt>",
			im.ImOpt{Type: code, Value: &ov},
			im.DecodeImOpt, im.DecodeUPERImOpt, (*im.ImOpt).EncodeUPER))
		add(goMk(n("imopt-absent-"), "ImOpt", "<ImOpt>"+tp+"</ImOpt>",
			im.ImOpt{Type: code},
			im.DecodeImOpt, im.DecodeUPERImOpt, (*im.ImOpt).EncodeUPER))
		add(goMk(n("imouter-"), "ImOuter", "<ImOuter>"+tp+"<inner><o>"+x+"</o></inner></ImOuter>",
			im.ImOuter{Type: code, Inner: im.ImOuterInner{Value: imValue[im.ImOuterInnerValue](id)}},
			im.DecodeImOuter, im.DecodeUPERImOuter, (*im.ImOuter).EncodeUPER))
		add(goMk(n("imouterx-"), "ImOuterX", "<ImOuterX><inner><o-x>"+x+"</o-x></inner>"+tp+"</ImOuterX>",
			im.ImOuterX{Type: code, Inner: im.ImOuterXInner{Value: imValue[im.ImOuterXInnerValue](id)}},
			im.DecodeImOuterX, im.DecodeUPERImOuterX, (*im.ImOuterX).EncodeUPER))
		ev := imValue[im.ImExtValue](id)
		add(goMk(n("imext-"), "ImExt", "<ImExt>"+tp+"<o>"+x+"</o></ImExt>",
			im.ImExt{Type: code, Value: &ev},
			im.DecodeImExt, im.DecodeUPERImExt, (*im.ImExt).EncodeUPER))
		add(goMk(n("imgroup-"), "ImGroup", "<ImGroup>"+tp+"<o>"+x+"</o><x><true/></x></ImGroup>",
			im.ImGroup{Type: code, Ext1: &im.ImGroupExt1{Value: imValue[im.ImGroupExt1Value](id), X: true}},
			im.DecodeImGroup, im.DecodeUPERImGroup, (*im.ImGroup).EncodeUPER))
	}
	// the element of a SEQUENCE OF, each with its own id
	var l im.ImList
	lx := "<ImList>"
	for _, id := range imIDs {
		l = append(l, im.ImListMember{Type: int64(id), Value: imValue[im.ImListMemberValue](id)})
		lx += "<SEQUENCE><type>" + goNum2(id) + "</type><o>" + imXer[id] + "</o></SEQUENCE>"
	}
	add(goMk("imlist", "ImList", lx+"</ImList>", l, im.DecodeImList, im.DecodeUPERImList, (*im.ImList).EncodeUPER))
	return cs
}

func goNum2(id int) string { return itoa(int64(id)) }

func TestInlMemRoundTrip(t *testing.T) {
	for _, c := range inlMemCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if err := c.dec(aper); err != nil {
			t.Errorf("%s: decode % x: %v", c.name, aper, err)
		}
		u, err := c.uper()
		if err != nil {
			t.Errorf("%s: EncodeUPER: %v", c.name, err)
			continue
		}
		if err := c.rt(u); err != nil {
			t.Errorf("%s: DecodeUPER % x: %v", c.name, u, err)
		}
	}
}

func TestInlMemCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range inlMemCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if re, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, aper)
		}
		if xer, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oxer"); ok && bsXML(xer) != c.xer {
			t.Errorf("%s: C XER = %s, want %s", c.name, bsXML(xer), c.xer)
		}
	}
}

// An id that does not select the value (the table constraint of the C
// encoder) or that the object set does not have, and an alternative that is
// not the selected one, are refused; the member named o-x as well.
func TestInlMemChecks(t *testing.T) {
	bad := map[string]func() ([]byte, error){
		"imo id 5 with a SEQUENCE OF": func() ([]byte, error) {
			return (&im.ImO{Type: 5, Value: imValue[im.ImOValue](6)}).Encode()
		},
		"imo id 9": func() ([]byte, error) {
			return (&im.ImO{Type: 3, Value: imValue[im.ImOValue](5)}).Encode()
		},
		"imox id 1 with a SEQUENCE": func() ([]byte, error) {
			return (&im.ImOx{Type: 1, Value: imValue[im.ImOxValue](5)}).Encode()
		},
		"imset id 8 with a CHOICE": func() ([]byte, error) {
			return (&im.ImSet{Type: 8, Value: imValue[im.ImSetValue](7)}).Encode()
		},
		"imouter id 10 with a SET": func() ([]byte, error) {
			return (&im.ImOuter{Type: 10, Inner: im.ImOuterInner{Value: imValue[im.ImOuterInnerValue](8)}}).Encode()
		},
		"imo no alternative": func() ([]byte, error) {
			return (&im.ImO{Type: 5}).Encode()
		},
		"imo SEQUENCE OF empty (SIZE 1..3)": func() ([]byte, error) {
			v := im.ImO{Type: 6}
			v.Value.Present = im.ImOValuePrSEQUENCESIZE13OFINTEGER07
			v.Value.SEQUENCESIZE13OFINTEGER07 = new(im.ImOOSEQUENCESIZE13OFINTEGER07)
			return v.Encode()
		},
		"imo y out of range": func() ([]byte, error) {
			v := im.ImO{Type: 5, Value: imValue[im.ImOValue](5)}
			v.Value.SEQUENCEYINTEGER03.Y = 4
			return v.Encode()
		},
	}
	for name, f := range bad {
		if b, err := f(); err == nil {
			t.Errorf("%s: encoded % x", name, b)
		}
	}
	// the id selects the type: a SEQUENCE with the id of a CHOICE does not decode
	good, err := (&im.ImO{Type: 5, Value: imValue[im.ImOValue](5)}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	other, err := (&im.ImO{Type: 7, Value: imValue[im.ImOValue](7)}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	if bytes.Equal(good, other) {
		t.Fatalf("same encoding % x", good)
	}
	v, err := im.DecodeImO(good)
	if err != nil || v.Value.Present != im.ImOValuePrSEQUENCEYINTEGER03 || v.Value.SEQUENCEYINTEGER03 == nil || v.Value.SEQUENCEYINTEGER03.Y != 3 {
		t.Errorf("DecodeImO = %+v, %v", v, err)
	}
}

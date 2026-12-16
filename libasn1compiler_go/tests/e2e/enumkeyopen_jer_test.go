package e2e

import (
	"testing"

	ek "asn1cgo.test/go/enumkeyopen"
)

// The JER text of the open types selected by the key of an ENUMERATED type:
// the key is the enumerator, the JER OBJECT map takes it as its member name
// (X.697 19.2).
func TestEnumKeyOpenJER(t *testing.T) {
	five := int64(5)
	p1 := ek.NewEkP1Red(five)
	if b, err := p1.EncodeJER(); err != nil || string(b) != `{"id":"red","v":5}` {
		t.Errorf("P1 JER %s, %v", b, err)
	}
	p3 := ek.NewEkP3FuncX(true)
	if b, err := p3.EncodeJER(); err != nil || string(b) != `{"id":"func-x","v":true}` {
		t.Errorf("P3 JER %s, %v", b, err)
	}
	back, err := ek.DecodeJEREkP1([]byte(`{"id":"blue","v":"q"}`))
	if err != nil || back.Id != ek.EkColorBlue || back.Value.Present != ek.EkP1ValuePrUTF8String || *back.Value.UTF8String != "q" {
		t.Errorf("P1 JER decode %+v, %v", back, err)
	}

	p10 := ek.EkP10{ek.NewEkP10MemberRed(4), ek.NewEkP10MemberBlue("q")}
	b, err := p10.EncodeJER()
	if err != nil || string(b) != `{"red":4,"blue":"q"}` {
		t.Fatalf("P10 JER %s, %v", b, err)
	}
	b10, err := ek.DecodeJEREkP10(b)
	if err != nil || len(*b10) != 2 || (*b10)[0].Key != ek.EkColorRed || *(*b10)[0].Value.INTEGER != 4 ||
		(*b10)[1].Key != ek.EkColorBlue || *(*b10)[1].Value.UTF8String != "q" {
		t.Errorf("P10 JER decode %+v, %v", b10, err)
	}
	if a, err := p10.Encode(); err != nil {
		t.Errorf("P10 APER: %v", err)
	} else if d, err := ek.DecodeEkP10(a); err != nil || len(*d) != 2 {
		t.Errorf("P10 APER decode %+v, %v", d, err)
	}

	p11 := ek.EkP11{Id: ek.EkColorRed, M: ek.EkP11M{{Key: "x", Value: ek.EkP11MMemberValue{Present: ek.EkP11MMemberValuePrINTEGER, INTEGER: &five}}}}
	b, err = p11.EncodeJER()
	if err != nil || string(b) != `{"id":"red","m":{"x":5}}` {
		t.Errorf("P11 JER %s, %v", b, err)
	}
	b11, err := ek.DecodeJEREkP11([]byte(`{"id":"red","m":{"x":5}}`))
	if err != nil || b11.Id != ek.EkColorRed || len(b11.M) != 1 || *b11.M[0].Value.INTEGER != 5 {
		t.Errorf("P11 JER decode %+v, %v", b11, err)
	}
	b11.Id = ek.EkColorGreen
	if _, err := b11.EncodeJER(); err == nil {
		t.Error("P11: green selects BOOLEAN, the JER encoder wrote INTEGER")
	}
}

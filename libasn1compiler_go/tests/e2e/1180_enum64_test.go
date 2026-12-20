package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	en "asn1cgo.test/go/enmod"
)

func enConv(t *testing.T, bin, pdu string, data []byte, args ...string) []byte {
	t.Helper()
	f := filepath.Join(t.TempDir(), "in")
	if err := os.WriteFile(f, data, 0o600); err != nil {
		t.Fatal(err)
	}
	a := append(append([]string{}, args...), "-p", pdu, f)
	out, err := exec.Command(bin, a...).CombinedOutput()
	if err != nil {
		t.Fatalf("converter %v failed: %v\n%s", a, err, out)
	}
	return out
}

// enCheckC compares the bytes of Go with the C converter, for every codec:
// APER and UPER bytes, the JER text, and the C round trip through BER, OER
// and XER.
func enCheckC(t *testing.T, pdu string, aper, uper, jer []byte) {
	t.Helper()
	bin := os.Getenv("ASN1CGO_C_CONVERTER")
	if bin == "" {
		return
	}
	if re := enConv(t, bin, pdu, aper, "-iaper", "-oaper"); !bytes.Equal(re, aper) {
		t.Errorf("%s: C re-encoded APER %x != %x", pdu, re, aper)
	}
	if cu := enConv(t, bin, pdu, aper, "-iaper", "-oper"); !bytes.Equal(cu, uper) {
		t.Errorf("%s: C UPER %x != Go %x", pdu, cu, uper)
	}
	if cj := enConv(t, bin, pdu, aper, "-iaper", "-ojer"); !bytes.Equal(enNoWS(cj), enNoWS(jer)) {
		t.Errorf("%s: C JER %s != Go %s", pdu, cj, jer)
	}
	for _, k := range []struct{ out, in string }{
		{"der", "ber"}, {"oer", "oer"}, {"per", "per"}, {"xer", "xer"}, {"jer", "jer"},
	} {
		mid := enConv(t, bin, pdu, aper, "-iaper", "-o"+k.out)
		back := enConv(t, bin, pdu, mid, "-i"+k.in, "-oaper")
		if !bytes.Equal(back, aper) {
			t.Errorf("%s: %s round-trip APER %x != %x", pdu, k.out, back, aper)
		}
	}
}

func enNoWS(b []byte) []byte {
	return bytes.Join(bytes.Fields(b), nil)
}

func TestEnum64Rec(t *testing.T) {
	opt := en.BigLo
	for _, in := range []*en.Rec{
		{E: en.RecEX, B: en.BigLo, O: &opt, D: en.BigHi, X: en.ExtBig, S: en.EdgeM, I: 5},
		{E: en.RecEY, B: en.BigHi, D: en.BigMid, X: en.ExtA, S: en.EdgeP, I: -7},
	} {
		aper, err := in.Encode()
		if err != nil {
			t.Fatalf("encode: %v", err)
		}
		got, err := en.DecodeRec(aper)
		if err != nil || !reflect.DeepEqual(got, in) {
			t.Fatalf("APER round-trip: got=%+v err=%v want=%+v", got, err, in)
		}
		uper, err := in.EncodeUPER()
		if err != nil {
			t.Fatalf("UPER encode: %v", err)
		}
		gotU, err := en.DecodeUPERRec(uper)
		if err != nil || !reflect.DeepEqual(gotU, in) {
			t.Fatalf("UPER round-trip: got=%+v err=%v want=%+v", gotU, err, in)
		}
		jer, err := in.EncodeJER()
		if err != nil {
			t.Fatalf("JER encode: %v", err)
		}
		gotJ, err := en.DecodeJERRec(jer)
		if err != nil || !reflect.DeepEqual(gotJ, in) {
			t.Fatalf("JER round-trip: got=%+v err=%v want=%+v (%s)", gotJ, err, in, jer)
		}
		enCheckC(t, "Rec", aper, uper, jer)
	}
	// JER input of a value C wrote
	j := []byte(`{"e":"x","b":"lo","o":"hi","d":"hi","x":"big","s":"m","i":1}`)
	g, err := en.DecodeJERRec(j)
	if err != nil || g.E != en.RecEX || g.B != en.BigLo || *g.O != en.BigHi || g.X != en.ExtBig || g.S != en.EdgeM {
		t.Fatalf("JER input: %+v %v", g, err)
	}
}

func TestEnum64Small(t *testing.T) {
	for _, v := range []en.Over{en.OverA, en.OverB} {
		for _, u := range []en.Under{en.UnderA, en.UnderB} {
			in := &en.Ov{O: v, U: u}
			aper, err := in.Encode()
			if err != nil {
				t.Fatal(err)
			}
			uper, err := in.EncodeUPER()
			if err != nil {
				t.Fatal(err)
			}
			jer, err := in.EncodeJER()
			if err != nil {
				t.Fatal(err)
			}
			if g, err := en.DecodeOv(aper); err != nil || !reflect.DeepEqual(g, in) {
				t.Fatalf("Ov: %+v %v", g, err)
			}
			enCheckC(t, "Ov", aper, uper, jer)
		}
	}
}

func enAll(t *testing.T, pdu string, enc func() ([]byte, error), encU func() ([]byte, error),
	encJ func() ([]byte, error)) {
	t.Helper()
	aper, err := enc()
	if err != nil {
		t.Fatal(err)
	}
	uper, err := encU()
	if err != nil {
		t.Fatal(err)
	}
	jer, err := encJ()
	if err != nil {
		t.Fatal(err)
	}
	enCheckC(t, pdu, aper, uper, jer)
}

func TestEnum64ChoiceList(t *testing.T) {
	bv := en.BigHi
	ev := en.ChEQ
	edv := en.EdgeM
	for _, ch := range []*en.Ch{
		{Present: en.ChPrB, B: &bv},
		{Present: en.ChPrE, E: &ev},
		{Present: en.ChPrEd, Ed: &edv},
	} {
		enAll(t, "Ch", ch.Encode, ch.EncodeUPER, ch.EncodeJER)
		aper, _ := ch.Encode()
		if g, err := en.DecodeCh(aper); err != nil || !reflect.DeepEqual(g, ch) {
			t.Fatalf("Ch: %+v %v", g, err)
		}
		jer, _ := ch.EncodeJER()
		if g, err := en.DecodeJERCh(jer); err != nil || !reflect.DeepEqual(g, ch) {
			t.Fatalf("Ch JER: %+v %v", g, err)
		}
	}
	ls := en.Ls{en.BigLo, en.BigMid, en.BigHi}
	enAll(t, "Ls", ls.Encode, ls.EncodeUPER, ls.EncodeJER)
	aper, _ := ls.Encode()
	if g, err := en.DecodeLs(aper); err != nil || !reflect.DeepEqual(*g, ls) {
		t.Fatalf("Ls: %+v %v", g, err)
	}
	l2 := en.Ls2{en.Ls2MemberU, en.Ls2MemberV}
	enAll(t, "Ls2", l2.Encode, l2.EncodeUPER, l2.EncodeJER)
	aper, _ = l2.Encode()
	if g, err := en.DecodeLs2(aper); err != nil || !reflect.DeepEqual(*g, l2) {
		t.Fatalf("Ls2: %+v %v", g, err)
	}
}

func TestEnum64Table(t *testing.T) {
	for _, tb := range []en.Tbl{en.NewTblLo(true), en.NewTblHi(9)} {
		tb := tb
		enAll(t, "Tbl", tb.Encode, tb.EncodeUPER, tb.EncodeJER)
		aper, _ := tb.Encode()
		if g, err := en.DecodeTbl(aper); err != nil || !reflect.DeepEqual(*g, tb) {
			t.Fatalf("Tbl: %+v %v want %+v", g, err, tb)
		}
		uper, _ := tb.EncodeUPER()
		if g, err := en.DecodeUPERTbl(uper); err != nil || !reflect.DeepEqual(*g, tb) {
			t.Fatalf("Tbl UPER: %+v %v", g, err)
		}
	}
	for _, tb := range []en.Tbl2{en.NewTbl2Id1(true), en.NewTbl2Id2(3)} {
		tb := tb
		enAll(t, "Tbl2", tb.Encode, tb.EncodeUPER, tb.EncodeJER)
		aper, _ := tb.Encode()
		if g, err := en.DecodeTbl2(aper); err != nil || !reflect.DeepEqual(*g, tb) {
			t.Fatalf("Tbl2: %+v %v want %+v", g, err, tb)
		}
	}
}

func TestEnum64Misc(t *testing.T) {
	f := en.BigHi
	b := en.StBU
	c := en.StC{en.BigLo, en.BigHi}
	for _, in := range []interface {
		Encode() ([]byte, error)
		EncodeUPER() ([]byte, error)
		EncodeJER() ([]byte, error)
	}{
		&en.Inst{E: en.BigLo, F: &f},
		&en.St{A: en.BigHi, B: &b, C: &c},
		&en.Sq{X: en.BigLo, Z: []en.SqZMember{en.SqZMemberK}},
	} {
		pdu := reflect.TypeOf(in).Elem().Name()
		enAll(t, pdu, in.Encode, in.EncodeUPER, in.EncodeJER)
	}
	aper, _ := (&en.Inst{E: en.BigLo, F: &f}).Encode()
	if g, err := en.DecodeInst(aper); err != nil || g.E != en.BigLo || *g.F != en.BigHi {
		t.Fatalf("Inst: %+v %v", g, err)
	}
	sq := en.NewSq()
	if sq.X != en.BigHi {
		t.Fatalf("Sq default: %v", sq.X)
	}
	for _, v := range []en.Big{en.BigLo, en.BigHi} {
		bb := v
		a, _ := bb.Encode()
		if g, err := en.DecodeBig(a); err != nil || *g != v {
			t.Fatalf("Big: %v %v", g, err)
		}
		j, _ := bb.EncodeJER()
		if g, err := en.DecodeJERBig(j); err != nil || *g != v {
			t.Fatalf("Big JER: %v %v", g, err)
		}
	}
}

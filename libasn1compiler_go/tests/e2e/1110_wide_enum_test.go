package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	we "asn1cgo.test/go/wemod"
)

func weConv(t *testing.T, bin, pdu string, data []byte, args ...string) []byte {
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

func weCheckC(t *testing.T, pdu string, aper []byte) {
	t.Helper()
	bin := os.Getenv("ASN1CGO_C_CONVERTER")
	if bin == "" {
		return
	}
	if re := weConv(t, bin, pdu, aper, "-iaper", "-oaper"); !bytes.Equal(re, aper) {
		t.Errorf("%s: C re-encoded APER %x != %x", pdu, re, aper)
	}
	for _, k := range []struct{ out, in string }{
		{"der", "ber"}, {"oer", "oer"}, {"per", "per"}, {"xer", "xer"}, {"jer", "jer"},
	} {
		mid := weConv(t, bin, pdu, aper, "-iaper", "-o"+k.out)
		back := weConv(t, bin, pdu, mid, "-i"+k.in, "-oaper")
		if !bytes.Equal(back, aper) {
			t.Errorf("%s: %s round-trip APER %x != %x", pdu, k.out, back, aper)
		}
	}
}

func TestWideEnumRec(t *testing.T) {
	opt := we.EC
	in := &we.Rec{
		E: we.RecEY,
		N: we.EB,
		O: &opt,
		D: we.EA,
		I: []byte{0x07},
	}
	aper, err := in.Encode()
	if err != nil {
		t.Fatalf("encode: %v", err)
	}
	got, err := we.DecodeRec(aper)
	if err != nil || !reflect.DeepEqual(got, in) {
		t.Fatalf("APER round-trip: got=%+v err=%v want=%+v", got, err, in)
	}
	uper, err := in.EncodeUPER()
	if err != nil {
		t.Fatalf("UPER encode: %v", err)
	}
	gotU, err := we.DecodeUPERRec(uper)
	if err != nil || !reflect.DeepEqual(gotU, in) {
		t.Fatalf("UPER round-trip: got=%+v err=%v want=%+v", gotU, err, in)
	}
	jer, err := in.EncodeJER()
	if err != nil {
		t.Fatalf("JER encode: %v", err)
	}
	gotJ, err := we.DecodeJERRec(jer)
	if err != nil || !reflect.DeepEqual(gotJ, in) {
		t.Fatalf("JER round-trip: got=%+v err=%v want=%+v (%s)", gotJ, err, in, jer)
	}
	weCheckC(t, "Rec", aper)
}

func TestWideEnumChoiceListTbl(t *testing.T) {
	ev := we.EB
	ch1 := &we.Ch{Present: we.ChPrE, E: &ev}
	aper1, err := ch1.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if g, err := we.DecodeCh(aper1); err != nil || !reflect.DeepEqual(g, ch1) {
		t.Fatalf("Ch(e): %+v %v", g, err)
	}
	weCheckC(t, "Ch", aper1)

	eiv := we.ChEiQ
	ch2 := &we.Ch{Present: we.ChPrEi, Ei: &eiv}
	aper2, err := ch2.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if g, err := we.DecodeCh(aper2); err != nil || !reflect.DeepEqual(g, ch2) {
		t.Fatalf("Ch(ei): %+v %v", g, err)
	}
	weCheckC(t, "Ch", aper2)

	ls := we.Ls{we.EA, we.EB, we.EC}
	aperL, err := ls.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if g, err := we.DecodeLs(aperL); err != nil || !reflect.DeepEqual(*g, ls) {
		t.Fatalf("Ls: %+v %v", g, err)
	}
	weCheckC(t, "Ls", aperL)

	tb1 := we.NewTblA(true)
	aperT1, err := tb1.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if g, err := we.DecodeTbl(aperT1); err != nil || !reflect.DeepEqual(*g, tb1) {
		t.Fatalf("Tbl(a): %+v %v", g, err)
	}
	weCheckC(t, "Tbl", aperT1)

	tb2 := we.NewTblB([]byte{0x05})
	aperT2, err := tb2.Encode()
	if err != nil {
		t.Fatal(err)
	}
	if g, err := we.DecodeTbl(aperT2); err != nil || !reflect.DeepEqual(*g, tb2) {
		t.Fatalf("Tbl(b): %+v %v", g, err)
	}
	weCheckC(t, "Tbl", aperT2)
}

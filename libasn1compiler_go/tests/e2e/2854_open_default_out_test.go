package e2e

import (
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	od "asn1cgo.test/go/moduleopendefaultoutgo"
)

// Row 1049: the DEFAULT of an open type whose component relation refers out
// of its type through SET, CHOICE, SEQUENCE OF and SET OF: left out where it
// is given, filled in by the decoders. The octets come from the C converter,
// which reads the JER text of the value without the DEFAULTs.
func odRT[T any](t *testing.T, pdu, jer string, absent, given, filled *T,
	enc, uperEnc func(*T) ([]byte, error), dec, uperDec func([]byte) (*T, error)) {
	t.Helper()
	conv := os.Getenv("ASN1CGO_C_CONVERTER")
	if conv == "" {
		t.Fatal("ASN1CGO_C_CONVERTER is not set")
	}
	f := filepath.Join(t.TempDir(), "in.json")
	if err := os.WriteFile(f, []byte(jer), 0o600); err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct {
		syntax string
		enc    func(*T) ([]byte, error)
		dec    func([]byte) (*T, error)
	}{{"aper", enc, dec}, {"per", uperEnc, uperDec}} {
		want, err := exec.Command(conv, "-p", pdu, "-ijer", "-o"+c.syntax, f).Output()
		if err != nil || len(want) == 0 {
			t.Errorf("%s %s: C converter: %v", pdu, c.syntax, err)
			continue
		}
		for _, v := range []*T{absent, given} {
			got, err := c.enc(v)
			if err != nil {
				t.Errorf("%s %s: encode: %v", pdu, c.syntax, err)
			} else if !reflect.DeepEqual(got, want) {
				t.Errorf("%s %s: Go writes %x, C %x", pdu, c.syntax, got, want)
			}
		}
		back, err := c.dec(want)
		if err != nil || !reflect.DeepEqual(back, filled) {
			t.Errorf("%s %s: decode: got=%+v err=%v want=%+v", pdu, c.syntax, back, err, filled)
		}
	}
}

// A value with the DEFAULT of every open type, or with none of them
func odT(given bool) *od.T {
	five := int64(5)
	var s *od.TSetSValue
	var ch *od.TChCSValue
	var of *od.TOfLMemberValue
	var so *od.TSoLMemberValue
	var deep *od.TDeepLMemberSDMemberValue
	var late *od.TLateLMemberValue
	if given {
		s = &od.TSetSValue{Present: od.TSetSValuePrINTEGER, INTEGER: &five}
		ch = &od.TChCSValue{Present: od.TChCSValuePrINTEGER, INTEGER: &five}
		of = &od.TOfLMemberValue{Present: od.TOfLMemberValuePrINTEGER, INTEGER: &five}
		so = &od.TSoLMemberValue{Present: od.TSoLMemberValuePrINTEGER, INTEGER: &five}
		deep = &od.TDeepLMemberSDMemberValue{Present: od.TDeepLMemberSDMemberValuePrINTEGER, INTEGER: &five}
		late = &od.TLateLMemberValue{Present: od.TLateLMemberValuePrINTEGER, INTEGER: &five}
	}
	return &od.T{
		Set: od.TSet{Id: 1, S: od.TSetS{K: 0, Value: s}},
		Ch: od.TCh{Id: 1, C: od.TChC{Present: od.TChCPrS, S: &od.TChCS{Value: ch}}},
		Of: od.TOf{Id: 1, L: od.TOfL{{Value: of}, {Value: of}}},
		So: od.TSo{Id: 1, L: od.TSoL{{Value: so}}},
		Deep: od.TDeep{Id: 1, L: od.TDeepL{{Present: od.TDeepLMemberPrS,
			S: &od.TDeepLMemberS{D: od.TDeepLMemberSD{{Value: deep}}}}}},
		Late: od.TLate{Id: 1, L: od.TLateL{{Value: late}}},
	}
}

func TestOpenDefaultOut(t *testing.T) {
	odRT(t, "T", `{"set":{"id":1,"s":{"k":0}},"ch":{"id":1,"c":{"s":{}}},`+
		`"of":{"id":1,"l":[{},{}]},"so":{"id":1,"l":[{}]},`+
		`"deep":{"id":1,"l":[{"s":{"d":[{}]}}]},"late":{"l":[{}],"id":1}}`,
		odT(false), odT(true), odT(true),
		(*od.T).Encode, (*od.T).EncodeUPER, od.DecodeT, od.DecodeUPERT)

	five := int64(5)
	u := func(given bool) *od.U {
		var v *od.UACValue
		if given {
			v = &od.UACValue{Present: od.UACValuePrINTEGER, INTEGER: &five}
		}
		return &od.U{Present: od.UPrA, A: &od.UA{Id: 1, C: od.UAC{Value: v}}}
	}
	odRT(t, "U", `{"a":{"id":1,"c":{}}}`, u(false), u(true), u(true),
		(*od.U).Encode, (*od.U).EncodeUPER, od.DecodeU, od.DecodeUPERU)
}

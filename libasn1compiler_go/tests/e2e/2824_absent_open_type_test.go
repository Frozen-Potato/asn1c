package e2e

// An OPTIONAL open type absent with an id whose object has no type (X.682
// 10.17): encoded and decoded, with the octets of C.

import (
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	ab "asn1cgo.test/go/absentopen"
)

func abRT[T any](t *testing.T, pdu, jer string, v *T,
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
			t.Errorf("%s %s %s: C converter: %v", pdu, jer, c.syntax, err)
			continue
		}
		got, err := c.enc(v)
		if err != nil || !reflect.DeepEqual(got, want) {
			t.Errorf("%s %s %s: Go writes %x, %v; C %x", pdu, jer, c.syntax, got, err, want)
		}
		back, err := c.dec(want)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s %s %s: decode: got=%+v err=%v want=%+v", pdu, jer, c.syntax, back, err, v)
		}
	}
}

func abNo[T any](t *testing.T, name string, v *T, enc, uperEnc func(*T) ([]byte, error)) {
	t.Helper()
	if b, err := enc(v); err == nil {
		t.Errorf("%s: APER encoded %+v: %x", name, v, b)
	}
	if b, err := uperEnc(v); err == nil {
		t.Errorf("%s: UPER encoded %+v: %x", name, v, b)
	}
}

func TestAbsentOpenType(t *testing.T) {
	yes := true
	abRT(t, "AbInt", `{"i":1}`, &ab.AbInt{I: 1},
		(*ab.AbInt).Encode, (*ab.AbInt).EncodeUPER, ab.DecodeAbInt, ab.DecodeUPERAbInt)
	abRT(t, "AbInt", `{"i":3}`, &ab.AbInt{I: 3},
		(*ab.AbInt).Encode, (*ab.AbInt).EncodeUPER, ab.DecodeAbInt, ab.DecodeUPERAbInt)
	// an id with no type takes no value
	abNo(t, "AbInt", &ab.AbInt{I: 3, Value: &ab.AbIntValue{Present: ab.AbIntValuePrBOOLEAN, BOOLEAN: &yes}},
		(*ab.AbInt).Encode, (*ab.AbInt).EncodeUPER)
	// an id which is not in the set
	abNo(t, "AbInt", &ab.AbInt{I: 9},
		(*ab.AbInt).Encode, (*ab.AbInt).EncodeUPER)
	abRT(t, "AbLink", `{"i":1}`, &ab.AbLink{I: 1},
		(*ab.AbLink).Encode, (*ab.AbLink).EncodeUPER, ab.DecodeAbLink, ab.DecodeUPERAbLink)
	abRT(t, "AbLink", `{"i":3}`, &ab.AbLink{I: 3},
		(*ab.AbLink).Encode, (*ab.AbLink).EncodeUPER, ab.DecodeAbLink, ab.DecodeUPERAbLink)
	// an id with no type takes no value
	abNo(t, "AbLink", &ab.AbLink{I: 3, Value: &ab.AbLinkValue{Present: ab.AbLinkValuePrBOOLEAN, BOOLEAN: &yes}},
		(*ab.AbLink).Encode, (*ab.AbLink).EncodeUPER)
	// an id which is not in the set
	abNo(t, "AbLink", &ab.AbLink{I: 9},
		(*ab.AbLink).Encode, (*ab.AbLink).EncodeUPER)
	abRT(t, "AbOid", `{"i":"1.2"}`, &ab.AbOid{I: []uint64{1, 2}},
		(*ab.AbOid).Encode, (*ab.AbOid).EncodeUPER, ab.DecodeAbOid, ab.DecodeUPERAbOid)
	abRT(t, "AbOid", `{"i":"1.3"}`, &ab.AbOid{I: []uint64{1, 3}},
		(*ab.AbOid).Encode, (*ab.AbOid).EncodeUPER, ab.DecodeAbOid, ab.DecodeUPERAbOid)
	// an id with no type takes no value
	abNo(t, "AbOid", &ab.AbOid{I: []uint64{1, 3}, Value: &ab.AbOidValue{Present: ab.AbOidValuePrBOOLEAN, BOOLEAN: &yes}},
		(*ab.AbOid).Encode, (*ab.AbOid).EncodeUPER)
	// an id which is not in the set
	abNo(t, "AbOid", &ab.AbOid{I: []uint64{1, 9}},
		(*ab.AbOid).Encode, (*ab.AbOid).EncodeUPER)
	abRT(t, "AbOct", `{"i":"01"}`, &ab.AbOct{I: []byte{1}},
		(*ab.AbOct).Encode, (*ab.AbOct).EncodeUPER, ab.DecodeAbOct, ab.DecodeUPERAbOct)
	abRT(t, "AbOct", `{"i":"03"}`, &ab.AbOct{I: []byte{3}},
		(*ab.AbOct).Encode, (*ab.AbOct).EncodeUPER, ab.DecodeAbOct, ab.DecodeUPERAbOct)
	// an id with no type takes no value
	abNo(t, "AbOct", &ab.AbOct{I: []byte{3}, Value: &ab.AbOctValue{Present: ab.AbOctValuePrBOOLEAN, BOOLEAN: &yes}},
		(*ab.AbOct).Encode, (*ab.AbOct).EncodeUPER)
	// an id which is not in the set
	abNo(t, "AbOct", &ab.AbOct{I: []byte{9}},
		(*ab.AbOct).Encode, (*ab.AbOct).EncodeUPER)
	abRT(t, "AbLink", `{"i":2}`, &ab.AbLink{I: 2},
		(*ab.AbLink).Encode, (*ab.AbLink).EncodeUPER, ab.DecodeAbLink, ab.DecodeUPERAbLink)
}

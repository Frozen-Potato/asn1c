package e2e

import (
	"bytes"
	"os"
	"os/exec"
	"path/filepath"
	"testing"

	ia "asn1cgo.test/go/moduleinlineactualdefaults"
)

// Types written as actual parameters and values named where they are written
// (X.683 9.8, X.680 25.5). The octets to match come from the C converter,
// which reads the XER text of the value: not from the Go codec under test.
func wwRT[T any](t *testing.T, conv, pdu, xer string,
	enc, uperEnc func(*T) ([]byte, error), dec, uperDec func([]byte) (*T, error)) {
	t.Helper()
	if conv == "" {
		t.Fatal("the C converter is not set")
	}
	f := filepath.Join(t.TempDir(), "in.xer")
	if err := os.WriteFile(f, []byte(xer), 0o600); err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct {
		syntax string
		enc    func(*T) ([]byte, error)
		dec    func([]byte) (*T, error)
	}{{"aper", enc, dec}, {"per", uperEnc, uperDec}} {
		want, err := exec.Command(conv, "-p", pdu, "-ixer", "-o"+c.syntax, f).Output()
		if err != nil || len(want) == 0 {
			t.Errorf("%s %s: C converter: %v", pdu, c.syntax, err)
			continue
		}
		v, err := c.dec(want)
		if err != nil {
			t.Errorf("%s %s: decode: %v", pdu, c.syntax, err)
			continue
		}
		got, err := c.enc(v)
		if err != nil || !bytes.Equal(got, want) {
			t.Errorf("%s %s: Go writes %x (%v), C %x", pdu, c.syntax, got, err, want)
		}
	}
}

func w(e, x string) string { return "<" + e + "><v>" + x + "</v></" + e + ">" }

func TestInlineActualDefaults(t *testing.T) {
	c := os.Getenv("ASN1CGO_C_CONVERTER")
	wwRT(t, c, "T", "<T>"+
		w("seqi", "<a>1</a><b><true/></b>")+w("seqd", "<a>1</a><b><true/></b>")+
		w("seti", "<b>1</b><a><true/></a>")+w("setd", "<b>1</b><a><true/></a>")+
		w("choi", "<b>1</b>")+w("chod", "<b>1</b>")+
		w("lsti", "<b>1</b><a><true/></a>")+w("lstd", "<b>1</b><a><true/></a>")+
		w("enui", "<l/>")+w("enud", "<l/>")+
		w("grpi", "<a>1</a><b>2</b>")+w("grpd", "<a>1</a><b>2</b>")+
		"<reci><v><a>1</a></v><n><v><a>2</a></v></n></reci>"+
		"<recd><v><a>1</a></v><n><v><a>2</a></v></n></recd>"+
		"<obji><i>1</i><v><SEQUENCE><a>1</a><b><true/></b></SEQUENCE></v></obji>"+
		"<objd><i>1</i><v><Nin><a>1</a><b><true/></b></Nin></v></objd></T>",
		(*ia.T).Encode, (*ia.T).EncodeUPER, ia.DecodeT, ia.DecodeUPERT)
	wwRT(t, c, "U", "<U><here><v><a>1</a></v></here><there><v><a>1</a></v></there></U>",
		(*ia.U).Encode, (*ia.U).EncodeUPER, ia.DecodeU, ia.DecodeUPERU)
	wwRT(t, c, "V", "<V><v><a><q>5</q></a><b>6</b></v></V>",
		(*ia.V).Encode, (*ia.V).EncodeUPER, ia.DecodeV, ia.DecodeUPERV)
}

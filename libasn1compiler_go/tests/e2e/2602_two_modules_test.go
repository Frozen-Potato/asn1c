package e2e

import (
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	uv "asn1cgo.test/go/usever"
	v1 "asn1cgo.test/go/ver_1_3_6_1_4_1_9363_1_5_1_2602_1"
	v2 "asn1cgo.test/go/ver_1_3_6_1_4_1_9363_1_5_1_2602_2"
)

// Row 940: two modules named Ver, with different OBJECT IDENTIFIERs, define
// types of one name; a third uses both in one SEQUENCE. The octets to match
// come from the C converter, which reads the JER text of the value: not from
// the Go codec under test.
func verRT[T any](t *testing.T, pdu, jer string, v *T,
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
		if err != nil {
			t.Errorf("%s %s %s: encode: %v", pdu, jer, c.syntax, err)
		} else if !reflect.DeepEqual(got, want) {
			t.Errorf("%s %s %s: Go writes %s, C %s", pdu, jer, c.syntax,
				hex.EncodeToString(got), hex.EncodeToString(want))
		}
		back, err := c.dec(want)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s %s %s: decode: got=%+v err=%v want=%+v", pdu, jer, c.syntax, back, err, v)
		}
	}
}

func TestTwoModulesOfOneName(t *testing.T) {
	// the open types hold T, an INTEGER of its own range in each module
	verRT(t, "Both", `{"o":{"id":1,"v":200},"n":{"id":1,"v":70000},`+
		`"oi":{"x":true,"t":7},"ot":255,"nt":100000,`+
		`"os":{"b":true,"t":1},"ns":{"s":"ab","t":99999}}`,
		&uv.Both{
			O: v1.Ver136141936315126021Msg{Id: 1, Value: v1.Ver136141936315126021MsgValue{
				Present: v1.Ver136141936315126021MsgValuePrT, T: ptr(v1.Ver136141936315126021T(200))}},
			N: v2.Ver136141936315126022Msg{Id: 1, Value: v2.Ver136141936315126022MsgValue{
				Present: v2.Ver136141936315126022MsgValuePrT, T: ptr(v2.Ver136141936315126022T(70000))}},
			Oi: v1.PP0{X: true, T: 7}, Ot: 255, Nt: 100000,
			Os: v1.Ver136141936315126021S{B: true, T: 1},
			Ns: v2.Ver136141936315126022S{S: "ab", T: 99999},
		}, (*uv.Both).Encode, (*uv.Both).EncodeUPER, uv.DecodeBoth, uv.DecodeUPERBoth)
	// and S, a SEQUENCE with other components in each
	verRT(t, "Both", `{"o":{"id":2,"v":{"b":false,"t":9}},"n":{"id":2,"v":{"s":"z","t":65536}},`+
		`"oi":{"x":false,"t":0},"ot":0,"nt":0,`+
		`"os":{"b":false,"t":255},"ns":{"s":"","t":100000}}`,
		&uv.Both{
			O: v1.Ver136141936315126021Msg{Id: 2, Value: v1.Ver136141936315126021MsgValue{
				Present: v1.Ver136141936315126021MsgValuePrS,
				S:       &v1.Ver136141936315126021S{T: 9}}},
			N: v2.Ver136141936315126022Msg{Id: 2, Value: v2.Ver136141936315126022MsgValue{
				Present: v2.Ver136141936315126022MsgValuePrS,
				S:       &v2.Ver136141936315126022S{S: "z", T: 65536}}},
			Os: v1.Ver136141936315126021S{T: 255},
			Ns: v2.Ver136141936315126022S{T: 100000},
		}, (*uv.Both).Encode, (*uv.Both).EncodeUPER, uv.DecodeBoth, uv.DecodeUPERBoth)
}

func ptr[T any](v T) *T { return &v }

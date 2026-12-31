package e2e

import (
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"testing"

	fn "asn1cgo.test/go/flatnames"
	fnb "asn1cgo.test/go/flatnamesb"
)

// Row 797: a type X-flat beside a type X. The converters took X for a
// reference to X-flat and cut or changed its values. The octets to match come
// from the C converter, which reads the JER text of the value: not from the Go
// codec under test.
func fnRT[T any](t *testing.T, pdu, jer string, v *T,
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

func TestFlatNames(t *testing.T) {
	// X an ENUMERATED (32 bits in Go), X-flat an INTEGER beyond them
	fnRT(t, "FnOne", `{"a":"s","b":1099511627776}`, &fn.FnOne{A: fn.FnEnuS, B: 1 << 40},
		(*fn.FnOne).Encode, (*fn.FnOne).EncodeUPER, fn.DecodeFnOne, fn.DecodeUPERFnOne)
	// X unsigned, X-flat negative
	fnRT(t, "FnTwo", `{"a":9223372036854775808,"b":-5}`, &fn.FnTwo{A: 1 << 63, B: -5},
		(*fn.FnTwo).Encode, (*fn.FnTwo).EncodeUPER, fn.DecodeFnTwo, fn.DecodeUPERFnTwo)
	// X unsigned, X-flat an ENUMERATED
	fnRT(t, "FnThree", `{"a":9223372036854775808,"b":"q"}`,
		&fn.FnThree{A: 1 << 63, B: fn.FnWideFlatQ},
		(*fn.FnThree).Encode, (*fn.FnThree).EncodeUPER, fn.DecodeFnThree, fn.DecodeUPERFnThree)
	// X and X-flat in two modules
	fnRT(t, "FnFour", `{"a":"u","b":1099511627776}`, &fnb.FnFour{A: fn.FnFarU, B: 1 << 40},
		(*fnb.FnFour).Encode, (*fnb.FnFour).EncodeUPER, fnb.DecodeFnFour, fnb.DecodeUPERFnFour)
	// X-flat with a struct or enum name of its own, between types and between
	// members written in place
	i, q := int64(7), true
	fnRT(t, "FsAll", `{"a":{"x":5},"b":"s2","c":{"z":true},"d":{"i":7},`+
		`"e":{"y":true},"f":[1,2],"g":{"y":9},"h":{"x":3},"i":{"q":true},`+
		`"j":{"v":1,"next":{"v":2}},"k":{"w":true},"l":8,`+
		`"m":{"x":4},"m-flat":{"y":true}}`,
		&fn.FsAll{A: fn.FsSeq{X: 5}, B: fn.FsSeqFlatS2,
			C: fn.FsSeqFlatAsn1cgoTag{Z: true},
			D: fn.FsCho{Present: fn.FsChoPrI, I: &i},
			E: fn.FsChoFlat{Y: true}, F: fn.FsList{1, 2},
			G: fn.FsListFlat{Y: 9}, H: fn.FsSet{X: 3},
			I: fn.FsSetFlat{Present: fn.FsSetFlatPrQ, Q: &q},
			J: fn.FsRec{V: 1, Next: &fn.FsRec{V: 2}},
			K: fn.FsRecFlat{W: true}, L: 8,
			M: fn.FsAllM{X: 4}, MFlat: fn.FsAllMFlat{Y: true}},
		(*fn.FsAll).Encode, (*fn.FsAll).EncodeUPER, fn.DecodeFsAll, fn.DecodeUPERFsAll)
}

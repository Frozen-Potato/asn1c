package e2e

import (
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	nc "asn1cgo.test/go/nocn"
	ncb "asn1cgo.test/go/nocnb"
)

// Rows 660 and 701: types written in place and open types in a package
// generated without -fcompound-names. run_no_compound builds this test twice,
// without and with the option: both must write the octets of ncWant, which
// the C code of the same module reads and writes back unchanged.

// the octets of the module generated with -fcompound-names
var ncWant = map[string]string{
	"min/aper":    "00c0",
	"min/uper":    "00c0",
	"min/jer":     "7b22696e74223a7b227a223a337d7d",
	"mid/aper":    "6201ffe0010500",
	"mid/uper":    "6201ffe01050",
	"mid/jer":     "7b22696e6e6572223a7b2278223a2d317d2c22696e74223a7b227a223a377d2c22737769746368223a7b227361223a357d2c22666f72223a7b7d7d",
	"full/aper":   "ff02012c9e024001098001070380020102020103",
	"full/uper":   "ff02012c9e048084c041c0e0402040402060",
	"full/jer":    "7b22696e6e6572223a7b2278223a3330302c22646565706572223a7b2279223a747275657d7d2c22696e74223a7b227a223a317d2c22737769746368223a7b227362223a7b227363223a747275657d7d2c226b696e64223a226b32222c22666c616773223a7b2276616c7565223a223430222c226c656e677468223a327d2c2266756e63223a7b226678223a397d2c22666f72223a7b22666172223a7b226661223a377d7d2c22657874223a7b226578223a327d2c2267726f75706564223a7b226778223a337d7d",
	"int/aper":    "01010403011170",
	"int/uper":    "01010403011170",
	"int/jer":     "7b226964223a312c22756e696f6e223a37303030307d",
	"seq/aper":    "01020180",
	"seq/uper":    "01020180",
	"seq/jer":     "7b226964223a322c22756e696f6e223a7b226f61223a747275657d7d",
	"list/aper":   "0301010180010201000102038001fe",
	"list/uper":   "03010101800102010001020380ff00",
	"list/jer":    "7b226974656d73223a5b7b22696964223a312c22766f6964223a747275657d2c7b22696964223a322c22766f6964223a7b7d7d2c7b22696964223a322c22766f6964223a7b22666172223a7b226661223a2d327d7d7d5d7d",
	"alt1/aper":   "000101",
	"alt1/uper":   "002020",
	"alt1/jer":    "7b22616c7431223a7b226131223a317d7d",
	"alt2/aper":   "200201010102",
	"alt2/uper":   "204020202040",
	"alt2/jer":    "7b22616c7432223a5b312c325d7d",
	"alt3/aper":   "48",
	"alt3/uper":   "48",
	"alt3/jer":    "7b22616c7433223a7b227331223a747275657d7d",
	"alt3s2/aper": "500104",
	"alt3s2/uper": "500820",
	"alt3s2/jer":  "7b22616c7433223a7b227331223a66616c73652c227332223a7b227333223a347d7d7d",
	"alt4/aper":   "600240",
	"alt4/uper":   "6048",
	"alt4/jer":    "7b22616c7434223a5b66616c73652c747275655d7d",
	"alt5c1/aper": "80",
	"alt5c1/uper": "80",
	"alt5c1/jer":  "7b22616c7435223a7b226331223a6e756c6c7d7d",
	"alt5c2/aper": "98",
	"alt5c2/uper": "98",
	"alt5c2/jer":  "7b22616c7435223a7b226332223a7b226333223a747275657d7d7d",
}

type ncCodec[T any] struct {
	syntax string // of the C converter; "" for none
	enc    func(*T) ([]byte, error)
	dec    func([]byte) (*T, error)
}

func ncRT[T any](t *testing.T, name, pdu string, v *T, codecs []ncCodec[T]) {
	t.Helper()
	for i, c := range codecs {
		key := name + "/" + []string{"aper", "uper", "jer"}[i]
		b, err := c.enc(v)
		if err != nil {
			t.Errorf("%s: encode: %v", key, err)
			continue
		}
		got := hex.EncodeToString(b)
		if os.Getenv("NC_PRINT") != "" {
			t.Logf("VEC\t%q: %q,", key, got)
		} else if got != ncWant[key] {
			t.Errorf("%s: got %s, want %s", key, got, ncWant[key])
		}
		back, err := c.dec(b)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%s: decode: got=%+v err=%v want=%+v", key, back, err, v)
		}
		if conv := os.Getenv("ASN1CGO_C_CONVERTER"); conv != "" {
			f := filepath.Join(t.TempDir(), "in")
			if err := os.WriteFile(f, b, 0o600); err != nil {
				t.Fatal(err)
			}
			out, err := exec.Command(conv, "-p", pdu, "-i"+c.syntax, "-o"+c.syntax, f).Output()
			if err != nil {
				t.Errorf("%s: C converter: %v", key, err)
				continue
			}
			cgot, want := hex.EncodeToString(out), got
			if c.syntax == "jer" { // white space differs
				strip := func(s []byte) string { return strings.Join(strings.Fields(string(s)), "") }
				cgot, want = strip(out), strip(b)
			}
			if cgot != want {
				t.Errorf("%s: C writes %s, Go %s", key, cgot, want)
			}
		}
	}
}

func ncS(t *testing.T, name string, v *nc.NcS) {
	t.Helper()
	ncRT(t, name, "NcS", v, []ncCodec[nc.NcS]{
		{"aper", (*nc.NcS).Encode, nc.DecodeNcS},
		{"per", (*nc.NcS).EncodeUPER, nc.DecodeUPERNcS},
		{"jer", (*nc.NcS).EncodeJER, nc.DecodeJERNcS}})
}

func ncP(t *testing.T, name string, v *nc.NcP) {
	t.Helper()
	ncRT(t, name, "NcP", v, []ncCodec[nc.NcP]{
		{"aper", (*nc.NcP).Encode, nc.DecodeNcP},
		{"per", (*nc.NcP).EncodeUPER, nc.DecodeUPERNcP},
		{"jer", (*nc.NcP).EncodeJER, nc.DecodeJERNcP}})
}

func ncL(t *testing.T, name string, v *nc.NcL) {
	t.Helper()
	ncRT(t, name, "NcL", v, []ncCodec[nc.NcL]{
		{"aper", (*nc.NcL).Encode, nc.DecodeNcL},
		{"per", (*nc.NcL).EncodeUPER, nc.DecodeUPERNcL},
		{"jer", (*nc.NcL).EncodeJER, nc.DecodeJERNcL}})
}

func ncC(t *testing.T, name string, v *nc.NcC) {
	t.Helper()
	ncRT(t, name, "NcC", v, []ncCodec[nc.NcC]{
		{"aper", (*nc.NcC).Encode, nc.DecodeNcC},
		{"per", (*nc.NcC).EncodeUPER, nc.DecodeUPERNcC},
		{"jer", (*nc.NcC).EncodeJER, nc.DecodeJERNcC}})
}

func ncI(v int64) *int64 { return &v }
func ncT(v bool) *bool   { return &v }

func TestNoCompoundNames(t *testing.T) {
	// optional members absent, defaults at their value
	min := nc.NewNcS()
	min.Int = nc.NcSInt{Z: 3}
	ncS(t, "min", min)

	mid := nc.NewNcS()
	mid.Inner = &nc.NcSInner{X: -1}
	mid.Int = nc.NcSInt{Z: 7}
	mid.Switch = &nc.NcSSwitch{Present: nc.NcSSwitchPrSa, Sa: ncI(5)}
	mid.Func = nc.NcSFunc{Fx: 5} // the default, set by hand
	mid.For = &ncb.NcFar{}
	ncS(t, "mid", mid)

	full := nc.NewNcS()
	full.Inner = &nc.NcSInner{X: 300, Deeper: &nc.NcSInnerDeeper{Y: true}}
	full.Int = nc.NcSInt{Z: 1}
	full.Switch = &nc.NcSSwitch{Present: nc.NcSSwitchPrSb, Sb: &nc.NcSSwitchSb{Sc: true}}
	full.Kind = nc.NcSKindK2
	full.Flags = &nc.BitString{Bytes: []byte{0x40}, BitsUnused: 6}
	full.Func = nc.NcSFunc{Fx: 9}
	full.For = &ncb.NcFar{Far: &ncb.NcFarFar{Fa: 7}}
	full.Ext = &nc.NcSExt{Ex: 2}
	full.Ext1 = &nc.NcSExt1{Grouped: nc.NcSExt1Grouped{Gx: 3}}
	ncS(t, "full", full)

	ncP(t, "int", &nc.NcP{Id: 1, Value: nc.NcPValue{Present: nc.NcPValuePrINTEGER, INTEGER: ncI(70000)}})
	ncP(t, "seq", &nc.NcP{Id: 2, Value: nc.NcPValue{Present: nc.NcPValuePrSEQUENCEOaBOOLEAN,
		SEQUENCEOaBOOLEAN: &nc.NcPUnionSEQUENCEOaBOOLEAN{Oa: true}}})

	ncL(t, "list", &nc.NcL{Items: nc.NcLItems{
		{Iid: 1, Value: nc.NcLItemsMemberValue{Present: nc.NcLItemsMemberValuePrBOOLEAN, BOOLEAN: ncT(true)}},
		{Iid: 2, Value: nc.NcLItemsMemberValue{Present: nc.NcLItemsMemberValuePrNcFar, NcFar: &ncb.NcFar{}}},
		{Iid: 2, Value: nc.NcLItemsMemberValue{Present: nc.NcLItemsMemberValuePrNcFar,
			NcFar: &ncb.NcFar{Far: &ncb.NcFarFar{Fa: -2}}}},
	}})

	ncC(t, "alt1", &nc.NcC{Present: nc.NcCPrAlt1, Alt1: &nc.NcCAlt1{A1: 1}})
	ncC(t, "alt2", &nc.NcC{Present: nc.NcCPrAlt2, Alt2: &nc.NcCAlt2{1, 2}})
	ncC(t, "alt3", &nc.NcC{Present: nc.NcCPrAlt3, Alt3: &nc.NcCAlt3{S1: true}})
	ncC(t, "alt3s2", &nc.NcC{Present: nc.NcCPrAlt3, Alt3: &nc.NcCAlt3{S2: &nc.NcCAlt3S2{S3: 4}}})
	ncC(t, "alt4", &nc.NcC{Present: nc.NcCPrAlt4, Alt4: &nc.NcCAlt4{false, true}})
	ncC(t, "alt5c1", &nc.NcC{Present: nc.NcCPrAlt5, Alt5: &nc.NcCAlt5{Present: nc.NcCAlt5PrC1}})
	ncC(t, "alt5c2", &nc.NcC{Present: nc.NcCPrAlt5,
		Alt5: &nc.NcCAlt5{Present: nc.NcCAlt5PrC2, C2: &nc.NcCAlt5C2{C3: true}}})
}

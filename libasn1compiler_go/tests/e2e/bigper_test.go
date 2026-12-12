package e2e

import (
	"bytes"
	"encoding/hex"
	"reflect"
	"testing"

	bp "asn1cgo.test/go/bigper"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// PER of an INTEGER whose constraint does not fit 64 bits (tests/e2e/bigper.asn,
// KNOWN-ISSUES rows 277, 279, 292): a []byte in Go. The vectors are those of
// check-364 (computed with asn1tools 0.169.0, the semi-constrained ones by hand
// from X.691 11.7); the generated Go API must write the same UPER and APER
// bytes and read them back, and the C converter must re-encode the Go bytes of
// either kind to the other. Values outside the constraint are refused.

type bpEnc interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

// bpVector: name, content octets, UPER, APER (hex)
type bpVector struct{ name, val, uper, aper string }

func bpHex(t *testing.T, s string) []byte {
	t.Helper()
	b, err := hex.DecodeString(s)
	if err != nil {
		t.Fatal(err)
	}
	return b
}

func bpCheck[T ~[]byte](t *testing.T, v bpVector, dec, decU func([]byte) (*T, error)) {
	t.Helper()
	val := T(bpHex(t, v.val))
	e := any(&val).(bpEnc)
	a, err := e.Encode()
	if err != nil {
		t.Fatalf("%s %s: Encode: %v", v.name, v.val, err)
	}
	u, err := e.EncodeUPER()
	if err != nil {
		t.Fatalf("%s %s: EncodeUPER: %v", v.name, v.val, err)
	}
	if v.aper != "" && !bytes.Equal(a, bpHex(t, v.aper)) {
		t.Errorf("%s %s: APER % x, want %s", v.name, v.val, a, v.aper)
	}
	if v.uper != "" && !bytes.Equal(u, bpHex(t, v.uper)) {
		t.Errorf("%s %s: UPER % x, want %s", v.name, v.val, u, v.uper)
	}
	for kind, b := range map[string][]byte{"APER": a, "UPER": u} {
		d := dec
		if kind == "UPER" {
			d = decU
		}
		back, err := d(b)
		if err != nil {
			t.Errorf("%s %s: decode %s: %v", v.name, v.val, kind, err)
			continue
		}
		if !bytes.Equal(*back, val) {
			t.Errorf("%s %s: %s decoded % x", v.name, v.val, kind, []byte(*back))
		}
	}
	if bin := converter0(); bin != "" {
		if c := convPDU(t, bin, v.name, a, "-iaper", "-oper"); !bytes.Equal(c, u) {
			t.Errorf("%s %s: C UPER % x != Go % x", v.name, v.val, c, u)
		}
		if c := convPDU(t, bin, v.name, u, "-iper", "-oaper"); !bytes.Equal(c, a) {
			t.Errorf("%s %s: C APER % x != Go % x", v.name, v.val, c, a)
		}
	}
}

var bpVectors = []bpVector{
	{"BpBig", "00", "000000000000000000", "0000"},
	{"BpBig", "01", "000000000000000020", "0001"},
	{"BpBig", "056bc75e2d63100000", "ad78ebc5ac62000000", "80056bc75e2d63100000"},
	{"BpBig", "00ab54a98ceb1f0ad2", "156a95319d63e15a40", "70ab54a98ceb1f0ad2"},
	{"BpNeg", "fa9438a1d29cf00000", "000000000000000000", "0000"},
	{"BpNeg", "00", "56bc75e2d631000000", "80056bc75e2d63100000"},
	{"BpNeg", "056bc75e2d630fffff", "ad78ebc5ac61fffff0", "800ad78ebc5ac61fffff"},
	{"BpExt", "05", "000000000000000050", "0005"},
	{"BpExt", "056bc75e2d63100001", "8482b5e3af16b188000080", "8009056bc75e2d63100001"},
	{"BpExt", "ff", "80ff80", "8001ff"},
	{"BpNear", "056bc75e2d63100003", "60", "60"},
	{"BpNear256", "056bc75e2d631000c8", "c8", "c8"},
	{"BpNear256", "056bc75e2d63100000", "00", "00"},
	{"BpNear1k", "056bc75e2d631003e7", "f9c0", "03e7"},
	{"BpMixed", "fb", "000000000000000000", "0000"},
	{"BpMixed", "00", "000000000000000280", "0005"},
	{"BpMixed", "010000000000000000", "800000000000000280", "80010000000000000005"},
	{"BpSemiBig", "056bc75e2d63100000", "0100", "0100"},
	{"BpSemiBig", "056bc75e2d63100007", "0107", "0107"},
	{"BpSemiBig", "00ffffffffffffffffffffffffffffffff", "10fffffffffffffffa9438a1d29cefffff", "10fffffffffffffffa9438a1d29cefffff"},
	{"BpSemi2", "0100000000", "0100", "0100"},
	{"BpSemi2", "0100000007", "0107", "0107"},
	{"BpSemi2", "010000000100000000", "09010000000000000000", "09010000000000000000"},
	{"BpSemi2", "400000000000000000", "093fffffffff00000000", "093fffffffff00000000"},
	{"BpSemi3", "ff7fffffff", "0100", "0100"},
	{"BpSemi3", "010000000000000000", "09010000000080000001", "09010000000080000001"},
	{"BpSemi3", "00ffffffff7fffffff", "09010000000000000000", "09010000000000000000"},
	{"BpSemi3", "00", "0480000001", "0480000001"},
	{"BpSemi3", "020000000000000003", "09020000000080000004", "09020000000080000004"},
	{"BpWide2", "01000000000000000000", "80000000000000000000", "9001000000000000000000"},
	{"BpWide2", "05", "00000000000000000280", "0005"},
	{"BpWide3", "7fffffffffffffffffffffffffffffff", "fffffffffffffffffffffffffffffffe", "f07fffffffffffffffffffffffffffffff"},
	{"BpWide3", "07", "0000000000000000000000000000000e", "0007"},
	{"BpOne", "056bc75e2d63100000", "", ""},
}

func TestBigPerVectors(t *testing.T) {
	for _, v := range bpVectors {
		switch v.name {
		case "BpBig":
			bpCheck(t, bpVector{"BpBig", v.val, v.uper, v.aper}, bp.DecodeBpBig, bp.DecodeUPERBpBig)
		case "BpNeg":
			bpCheck(t, bpVector{"BpNeg", v.val, v.uper, v.aper}, bp.DecodeBpNeg, bp.DecodeUPERBpNeg)
		case "BpExt":
			bpCheck(t, bpVector{"BpExt", v.val, v.uper, v.aper}, bp.DecodeBpExt, bp.DecodeUPERBpExt)
		case "BpNear":
			bpCheck(t, bpVector{"BpNear", v.val, v.uper, v.aper}, bp.DecodeBpNear, bp.DecodeUPERBpNear)
		case "BpNear256":
			bpCheck(t, bpVector{"BpNear256", v.val, v.uper, v.aper}, bp.DecodeBpNear256, bp.DecodeUPERBpNear256)
		case "BpNear1k":
			bpCheck(t, bpVector{"BpNear1k", v.val, v.uper, v.aper}, bp.DecodeBpNear1k, bp.DecodeUPERBpNear1k)
		case "BpMixed":
			bpCheck(t, bpVector{"BpMixed", v.val, v.uper, v.aper}, bp.DecodeBpMixed, bp.DecodeUPERBpMixed)
		case "BpSemiBig":
			bpCheck(t, bpVector{"BpSemiBig", v.val, v.uper, v.aper}, bp.DecodeBpSemiBig, bp.DecodeUPERBpSemiBig)
		case "BpSemi2":
			bpCheck(t, bpVector{"BpSemi2", v.val, v.uper, v.aper}, bp.DecodeBpSemi2, bp.DecodeUPERBpSemi2)
		case "BpSemi3":
			bpCheck(t, bpVector{"BpSemi3", v.val, v.uper, v.aper}, bp.DecodeBpSemi3, bp.DecodeUPERBpSemi3)
		case "BpWide2":
			bpCheck(t, bpVector{"BpWide2", v.val, v.uper, v.aper}, bp.DecodeBpWide2, bp.DecodeUPERBpWide2)
		case "BpWide3":
			bpCheck(t, bpVector{"BpWide3", v.val, v.uper, v.aper}, bp.DecodeBpWide3, bp.DecodeUPERBpWide3)
		case "BpOne":
			bpCheck(t, bpVector{"BpOne", v.val, v.uper, v.aper}, bp.DecodeBpOne, bp.DecodeUPERBpOne)
		default:
			t.Fatalf("no case for %s", v.name)
		}
	}
	balanced(t, "bigper")
}

// A SEQUENCE and inline members with such constraints: Go encodes, decodes and
// the C converter agrees on both PER kinds.
func TestBigPerStructs(t *testing.T) {
	big20 := bpHex(t, "056bc75e2d63100000") // 10^20
	neg20 := bpHex(t, "fa9438a1d29cf00000") // -10^20
	semi := bpHex(t, "0100000000")          // 2^32
	two := bpHex(t, "01")
	tt := &bp.BpT{B: true, Big: big20, Neg: neg20, Semi: semi, Ext: &two}
	chk := func(name string, v any, pdu string, dec, decU func([]byte) (any, error)) {
		t.Helper()
		e := v.(bpEnc)
		a, err := e.Encode()
		if err != nil {
			t.Fatalf("%s: Encode: %v", name, err)
		}
		u, err := e.EncodeUPER()
		if err != nil {
			t.Fatalf("%s: EncodeUPER: %v", name, err)
		}
		for kind, b := range map[string][]byte{"APER": a, "UPER": u} {
			d := dec
			if kind == "UPER" {
				d = decU
			}
			back, err := d(b)
			if err != nil {
				t.Fatalf("%s: decode %s: %v", name, kind, err)
			}
			if !reflect.DeepEqual(back, v) {
				t.Errorf("%s: %s decoded %+v, want %+v", name, kind, back, v)
			}
		}
		if bin := converter0(); bin != "" {
			if c := convPDU(t, bin, pdu, a, "-iaper", "-oper"); !bytes.Equal(c, u) {
				t.Errorf("%s: C UPER % x != Go % x", name, c, u)
			}
			if c := convPDU(t, bin, pdu, u, "-iper", "-oaper"); !bytes.Equal(c, a) {
				t.Errorf("%s: C APER % x != Go % x", name, c, a)
			}
		}
	}
	decT := func(b []byte) (any, error) { return bp.DecodeBpT(b) }
	decTU := func(b []byte) (any, error) { return bp.DecodeUPERBpT(b) }
	chk("T", tt, "BpT", decT, decTU)
	chk("T no ext", &bp.BpT{B: false, Big: two, Neg: neg20, Semi: bpHex(t, "01ffffffffffffffff")}, "BpT", decT, decTU)
	y := true
	x := bpHex(t, "00ffffffffffffffffffffffffffffffff") // 2^128 - 1
	u := &bp.BpU{
		A: big20,
		B: &neg20,
		C: bp.BpUC{Present: bp.BpUCPrX, X: &x},
		D: bp.BpUD{bpHex(t, "01"), bpHex(t, "01000000000000000000")},
	}
	decU := func(b []byte) (any, error) { return bp.DecodeBpU(b) }
	decUU := func(b []byte) (any, error) { return bp.DecodeUPERBpU(b) }
	chk("U x", u, "BpU", decU, decUU)
	chk("U y", &bp.BpU{A: two, C: bp.BpUC{Present: bp.BpUCPrY, Y: &y}}, "BpU", decU, decUU)

	// a value outside a constraint that is not extensible
	over := bpHex(t, "056bc75e2d63100001") // 10^20 + 1
	for _, v := range []any{&bp.BpT{Big: over, Neg: two, Semi: semi}, &bp.BpT{Big: two, Neg: over, Semi: semi},
		&bp.BpT{Big: two, Neg: two, Semi: two}} { // Semi below its lower bound 2^32
		_, err := v.(bpEnc).Encode()
		wantErr(t, "aper outside", err, rt.ErrConstraint)
		_, err = v.(bpEnc).EncodeUPER()
		wantErr(t, "uper outside", err, rt.ErrConstraint)
	}
	// an extensible one takes it
	if _, err := (&bp.BpT{Big: two, Neg: two, Semi: semi, Ext: &over}).EncodeUPER(); err != nil {
		t.Errorf("extensible value: %v", err)
	}
	balanced(t, "bigper-structs")
}

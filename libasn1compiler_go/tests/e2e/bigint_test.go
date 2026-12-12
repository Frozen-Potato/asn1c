package e2e

import (
	"bytes"
	"fmt"
	"math/big"
	"strings"
	"testing"

	bi "asn1cgo.test/go/bigint"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// An unbounded INTEGER held as INTEGER_t (tests/e2e/bigint.asn, KNOWN-ISSUES
// row 240) is its content octets in Go. The APER bytes are hand-computed
// (an unconstrained INTEGER is a length and the two's complement octets, the
// length octet-aligned) and the C converter re-encodes every vector.
//
//	BiSeq a 1, b absent, c      -> 00 01 01 80
//	BiSeq a 2^70, b -1, c       -> 80 09 40 00.. (9 octets) 01 ff 80
//	BiTop 256                   -> 02 01 00
func TestBigInteger(t *testing.T) {
	p70 := new(big.Int).Lsh(big.NewInt(1), 70)
	n70 := new(big.Int).Neg(p70)
	pmCheck(t, "BiSeq 1", &bi.BiSeq{A: bi.BigI{1}, C: true}, []byte{0x00, 0x01, 0x01, 0x80}, bi.DecodeBiSeq, "BiSeq")
	big70 := bi.BigI(rt.IntegerFromBig(p70))
	if len(big70) != 9 || big70[0] != 0x40 {
		t.Fatalf("2^70 octets % x", big70)
	}
	m1 := bi.BigI{0xff}
	pmCheck(t, "BiSeq 2^70", &bi.BiSeq{A: big70, B: &m1, C: true},
		append(append([]byte{0x80, 0x09}, big70...), 0x01, 0xff, 0x80), bi.DecodeBiSeq, "BiSeq")
	nb := bi.BigI(rt.IntegerFromBig(n70))
	pmCheck(t, "BiSeq -2^70", &bi.BiSeq{A: nb, C: false}, nil, bi.DecodeBiSeq, "BiSeq")
	pmCheck(t, "BiSeq 0", &bi.BiSeq{A: bi.BigI{0}, C: true}, nil, bi.DecodeBiSeq, "BiSeq")
	pmCheck(t, "BiSeq -128", &bi.BiSeq{A: bi.BigI{0x80}, B: &bi.BigI{0x00, 0x80}, C: true}, nil, bi.DecodeBiSeq, "BiSeq")
	pmCheck(t, "BiCh a", &bi.BiCh{Present: bi.BiChPrA, A: &big70}, nil, bi.DecodeBiCh, "BiCh")
	tr := true
	pmCheck(t, "BiCh b", &bi.BiCh{Present: bi.BiChPrB, B: &tr}, nil, bi.DecodeBiCh, "BiCh")
	pmCheck(t, "BiList", &bi.BiList{{1}, big70, nb, {0}}, nil, bi.DecodeBiList, "BiList")
	pmCheck(t, "BiDef default", &bi.BiDef{A: bi.BiDefADefault, B: bi.BiDefBDefault, C: true}, nil, bi.DecodeBiDef, "BiDef")
	pmCheck(t, "BiDef other", &bi.BiDef{A: big70, B: bi.BigI{0x7f}, C: false}, nil, bi.DecodeBiDef, "BiDef")
	pmCheck(t, "BiInl", &bi.BiInl{A: big70, L: bi.BiInlL{{3}, nb}, M: &[]byte{9}}, nil, bi.DecodeBiInl, "BiInl")
	pmCheck(t, "BiInl absent", &bi.BiInl{A: []byte{0}}, nil, bi.DecodeBiInl, "BiInl")
	pmCheck(t, "BiSet", &bi.BiSet{A: big70, C: true}, nil, bi.DecodeBiSet, "BiSet")
	top := bi.BiTop{1, 0}
	pmCheck(t, "BiTop 256", &top, []byte{0x02, 0x01, 0x00}, bi.DecodeBiTop, "BiTop")
	// the C converter reads the Go bytes as the same number
	if bin := converter0(); bin != "" {
		for _, v := range []*big.Int{p70, n70, big.NewInt(-129), new(big.Int).Lsh(big.NewInt(1), 200)} {
			top := bi.BiTop(rt.IntegerFromBig(v))
			b, err := top.Encode()
			if err != nil {
				t.Fatal(err)
			}
			out := string(convPDU(t, bin, "BiTop", b, "-iaper", "-oxer"))
			if !strings.Contains(out, ">"+v.String()+"<") {
				t.Errorf("C reads % x as %q, want %s", b, out, v)
			}
		}
	}
	balanced(t, "bigint")
}

// The Go side may give any octets: Encode writes the shortest form (an empty
// slice is 0), and the C converter reads the value the same.
func TestBigIntegerCanonical(t *testing.T) {
	enc := func(a bi.BigI) []byte {
		b, err := (&bi.BiSeq{A: a, C: true}).Encode()
		if err != nil {
			t.Fatal(err)
		}
		return b
	}
	want := enc(bi.BigI{5})
	for _, a := range []bi.BigI{{0, 0, 5}, {0, 5}} {
		if got := enc(a); !bytes.Equal(got, want) {
			t.Errorf("% x: % x, want % x", a, got, want)
		}
	}
	zero := enc(bi.BigI{0})
	for _, a := range []bi.BigI{nil, {}, {0, 0}} {
		if got := enc(a); !bytes.Equal(got, zero) {
			t.Errorf("% x: % x, want % x", a, got, zero)
		}
	}
	m1 := enc(bi.BigI{0xff})
	if got := enc(bi.BigI{0xff, 0xff, 0xff}); !bytes.Equal(got, m1) {
		t.Errorf("-1 padded: % x, want % x", got, m1)
	}
	// the sign octet stays when it is needed
	if got, want := enc(bi.BigI{0, 0xff}), enc(bi.BigI{0, 0xff}); !bytes.Equal(got, want) || len(got) != 5 {
		t.Errorf("255: % x", got)
	}
	balanced(t, "bigint canonical")
}

func TestIntegerHelpers(t *testing.T) {
	for _, v := range []int64{0, 1, -1, 127, 128, -128, -129, 255, 256, 32767, -32768, 1 << 62, -1 << 63} {
		b := rt.IntegerFromInt64(v)
		if got := rt.IntegerBig(b).Int64(); got != v {
			t.Errorf("%d: % x -> %d", v, b, got)
		}
	}
	for v, want := range map[int64]string{0: "00", 127: "7f", 128: "0080", -128: "80", -129: "ff7f", 256: "0100", -256: "ff00"} {
		if got := fmt.Sprintf("%x", rt.IntegerFromInt64(v)); got != want {
			t.Errorf("%d: %s, want %s", v, got, want)
		}
	}
	if rt.IntegerBig(nil).Sign() != 0 {
		t.Errorf("nil is not 0")
	}
}

// A table whose id is an INTEGER held as INTEGER_t: the row is found by the
// value of the id, whatever the form of its octets.
func TestBigIntegerTableId(t *testing.T) {
	tr := true
	n7 := int64(7)
	hi := "hi"
	bv := bi.BiTabValue{Present: bi.BiTabValuePrBOOLEAN, BOOLEAN: &tr}
	iv := bi.BiTabValue{Present: bi.BiTabValuePrINTEGER09, INTEGER09: &n7}
	sv := bi.BiTabValue{Present: bi.BiTabValuePrUTF8String, UTF8String: &hi}
	ov := bi.BiTabValue{Present: bi.BiTabValuePrBOOLEAN, BOOLEAN: &tr}
	pmCheck(t, "tab 1", &bi.BiTab{Id: bi.BigI{1}, Value: bv}, nil, bi.DecodeBiTab, "BiTab")
	pmCheck(t, "tab 300", &bi.BiTab{Id: bi.BigI{1, 0x2c}, Value: iv}, nil, bi.DecodeBiTab, "BiTab")
	pmCheck(t, "tab -5", &bi.BiTab{Id: bi.BigI{0xfb}, Value: sv}, nil, bi.DecodeBiTab, "BiTab")
	pmCheck(t, "tab 2^40", &bi.BiTab{Id: bi.BigI{1, 0, 0, 0, 0, 0}, Value: ov}, nil, bi.DecodeBiTab, "BiTab")
	// a longer form of the same value is the same id
	for _, id := range []bi.BigI{{0, 0, 1}, {0, 1}} {
		b, err := (&bi.BiTab{Id: id, Value: bv}).Encode()
		if err != nil {
			t.Fatalf("% x: %v", id, err)
		}
		back, err := bi.DecodeBiTab(b)
		if err != nil || len(back.Id) != 1 || back.Id[0] != 1 {
			t.Errorf("% x: %+v, %v", id, back, err)
		}
	}
	_, err := (&bi.BiTab{Id: bi.BigI{7}, Value: bv}).Encode()
	wantErr(t, "unknown id", err, rt.ErrIOCUnknown)
	_, err = (&bi.BiTab{Id: bi.BigI{1}, Value: iv}).Encode()
	wantErr(t, "mismatch", err, rt.ErrIOCMismatch)
	balanced(t, "bigint table")
}

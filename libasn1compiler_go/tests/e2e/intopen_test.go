package e2e

import (
	"math/big"
	"testing"

	io "asn1cgo.test/go/intopen"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// An INTEGER with an open edge held as INTEGER_t (tests/e2e/intopen.asn,
// KNOWN-ISSUES row 266) is its content octets in Go. A semi-constrained
// INTEGER (X.691 12.2.6) is the length and the octets of value - lb; one
// with only an upper bound is unconstrained (12.2.4): the length and the
// two's complement octets. Hand-computed APER:
//
//	IoSemi 2^32+3        -> 01 03
//	IoSemi 2^40+2^32     -> 06 01 00 00 00 00 00
//
// A semi-constrained value whose distance from the lower bound is beyond 64
// bits is not written by the C encoder (KNOWN-ISSUES, new row), so the values
// of the semi-constrained types stay within it; the type with only an upper
// bound is the unconstrained INTEGER and holds 2^70.
//
//	IoUpper -2147483649  -> 05 ff 7f ff ff ff
func TestIntegerOpenEdge(t *testing.T) {
	two32 := new(big.Int).Lsh(big.NewInt(1), 32)
	p70 := new(big.Int).Lsh(big.NewInt(1), 70)
	v := func(x *big.Int) []byte { return rt.IntegerFromBig(x) }
	semi := io.IoTop1(v(new(big.Int).Add(two32, big.NewInt(3))))
	pmCheck(t, "IoSemi 2^32+3", &semi, []byte{0x01, 0x03}, io.DecodeIoTop1, "IoTop1")
	p40 := new(big.Int).Lsh(big.NewInt(1), 40)
	semi70 := io.IoTop1(v(new(big.Int).Add(p40, two32)))
	pmCheck(t, "IoSemi 2^40+2^32", &semi70, []byte{0x06, 0x01, 0, 0, 0, 0, 0}, io.DecodeIoTop1, "IoTop1")
	semi0 := io.IoTop1(v(two32))
	pmCheck(t, "IoSemi lb", &semi0, nil, io.DecodeIoTop1, "IoTop1")
	up := io.IoTop2(v(big.NewInt(-2147483649)))
	pmCheck(t, "IoUpper", &up, []byte{0x05, 0xff, 0x7f, 0xff, 0xff, 0xff}, io.DecodeIoTop2, "IoTop2")
	upBig := io.IoTop2(v(new(big.Int).Neg(p70)))
	pmCheck(t, "IoUpper -2^70", &upBig, nil, io.DecodeIoTop2, "IoTop2")

	S := func(x io.IoTop1) io.IoSemi { return io.IoSemi(x) }
	U := io.IoUpper(up)
	pmCheck(t, "IoSeq absent", &io.IoSeq{A: S(semi), C: []byte{0x07}, D: true}, nil, io.DecodeIoSeq, "IoSeq")
	pmCheck(t, "IoSeq all", &io.IoSeq{A: S(semi70), B: &U, C: v(p40), D: false}, nil, io.DecodeIoSeq, "IoSeq")
	s70 := S(semi70)
	pmCheck(t, "IoCh a", &io.IoCh{Present: io.IoChPrA, A: &s70}, nil, io.DecodeIoCh, "IoCh")
	pmCheck(t, "IoList", &io.IoList{S(semi), S(semi70), S(semi0)}, nil, io.DecodeIoList, "IoList")

	// below the lower bound: not a value of the type
	below := io.IoTop1(v(new(big.Int).Sub(two32, big.NewInt(1))))
	if _, err := below.Encode(); err == nil {
		t.Errorf("IoSemi 2^32-1 encoded")
	}
	above := io.IoTop2(v(big.NewInt(-2147483648)))
	if _, err := above.Encode(); err == nil {
		t.Errorf("IoUpper -2^31 encoded")
	}
	balanced(t, "intopen")
}

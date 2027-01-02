package rt

import "math/big"

// EnumeratedUnknown is the value the UPER, APER and JER decoders give for an
// enumeration which an extensible ENUMERATED does not list (X.680 7.2). The
// C code has the same number in ASN_ENUMERATED_UNKNOWN. No encoder takes it.
// A type which lists this number itself does not use it.
const EnumeratedUnknown = -1 << 63

// An INTEGER that nothing bounds (X.680 19) has no fixed-size Go type: the
// generated Go package holds its value as []byte, the content octets of
// X.690 8.3 (two's complement, big-endian; an empty slice is 0). Encode
// writes the shortest form of the bytes it is given; Decode returns the
// octets as received. The functions below convert to and from the Go
// number types.

// IntegerBig returns the value of the content octets b.
func IntegerBig(b []byte) *big.Int {
	v := new(big.Int)
	if len(b) == 0 {
		return v
	}
	v.SetBytes(b)
	if b[0]&0x80 != 0 {
		v.Sub(v, new(big.Int).Lsh(big.NewInt(1), uint(8*len(b))))
	}
	return v
}

// IntegerFromBig returns the shortest content octets of v.
func IntegerFromBig(v *big.Int) []byte {
	if v == nil || v.Sign() == 0 {
		return []byte{0}
	}
	if v.Sign() > 0 {
		b := v.Bytes()
		if b[0]&0x80 != 0 {
			b = append([]byte{0}, b...)
		}
		return b
	}
	// negative: the two's complement in the fewest whole octets
	n := (new(big.Int).Not(v).BitLen() + 8) / 8
	t := new(big.Int).Add(v, new(big.Int).Lsh(big.NewInt(1), uint(8*n)))
	b := t.Bytes()
	for len(b) < n {
		b = append([]byte{0}, b...)
	}
	return b
}

// IntegerFromInt64 returns the shortest content octets of v.
func IntegerFromInt64(v int64) []byte { return IntegerFromBig(big.NewInt(v)) }

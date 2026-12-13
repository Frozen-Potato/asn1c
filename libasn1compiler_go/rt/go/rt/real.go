package rt

import (
	"errors"
	"math"
	"math/big"
	"strconv"
	"strings"
)

// A REAL that asn1c holds as REAL_t (-fwide-types, no constraint that narrows
// it to a float or a double) has no fixed-size Go type: the generated Go
// package holds its value as []byte, the content octets of X.690 8.5. An empty
// slice is plus zero. Encode writes the octets it is given (the C encoders
// bring a DER, CER, PER or OER value into the canonical form of X.690 11.3,
// X.691 15.2 and X.696 12.4); Decode returns the octets as received. The base
// 2 value 1.5 (octets 80 FF 03) and the base 10 value 1.5 (octets 03 "15.E-1")
// are two values (X.680 21.3 NOTE), and a table selects by the one it holds.
// The functions below convert to and from the Go number types and text.

// ErrReal is returned for contents octets that are no REAL, and for a text
// that is no number.
var ErrReal = errors.New("rt: not a REAL value")

// RealFromFloat64 returns the content octets of the base 2 value of f: the
// binary encoding of X.690 8.5.7 with base 2, an odd mantissa and the
// shortest exponent, or the special values of 8.5.9 (PLUS-INFINITY 40,
// MINUS-INFINITY 41, NOT-A-NUMBER 42, minus zero 43); plus zero is empty.
func RealFromFloat64(f float64) []byte {
	switch {
	case math.IsNaN(f):
		return []byte{0x42}
	case math.IsInf(f, 1):
		return []byte{0x40}
	case math.IsInf(f, -1):
		return []byte{0x41}
	case f == 0:
		if math.Signbit(f) {
			return []byte{0x43}
		}
		return []byte{}
	}
	fr, ex := math.Frexp(math.Abs(f)) // f = fr * 2^ex, 0.5 <= fr < 1
	m := int64(fr * (1 << 53))
	e := int64(ex) - 53
	for m&1 == 0 {
		m >>= 1
		e++
	}
	return realBinary(f < 0, uint64(m), e)
}

// RealFromBase2 returns the content octets of the base 2 value
// mantissa x 2^exponent (X.690 8.5.7): an odd mantissa and the shortest
// exponent. A zero mantissa is plus zero.
func RealFromBase2(mantissa *big.Int, exponent int64) []byte {
	if mantissa == nil || mantissa.Sign() == 0 {
		return []byte{}
	}
	m := new(big.Int).Abs(mantissa)
	tz := int64(m.TrailingZeroBits())
	m.Rsh(m, uint(tz))
	e := exponent + tz
	return realBinaryBig(mantissa.Sign() < 0, m, e)
}

func realBinary(neg bool, m uint64, e int64) []byte {
	return realBinaryBig(neg, new(big.Int).SetUint64(m), e)
}

func realBinaryBig(neg bool, m *big.Int, e int64) []byte {
	var eb []byte
	// two's complement exponent, shortest
	for n := 1; ; n++ {
		lim := int64(1) << (8*uint(n) - 1)
		if n == 8 || (e >= -lim && e < lim) {
			for i := n - 1; i >= 0; i-- {
				eb = append(eb, byte(e>>(8*uint(i))))
			}
			break
		}
	}
	first := byte(0x80)
	if neg {
		first |= 0x40
	}
	out := []byte{first}
	if len(eb) <= 3 {
		out[0] |= byte(len(eb) - 1)
		out = append(out, eb...)
	} else {
		out[0] |= 3
		out = append(out, byte(len(eb)))
		out = append(out, eb...)
	}
	return append(out, m.Bytes()...)
}

// RealBase2 returns mantissa and exponent of a base 2, 8 or 16 value (binary
// encoding, X.690 8.5.7) as the value mantissa x 2^exponent, ok false for any
// other octets (zero, a special value or a base 10 value).
func RealBase2(b []byte) (mantissa *big.Int, exponent *big.Int, ok bool) {
	if len(b) < 2 || b[0]&0x80 == 0 {
		return nil, nil, false
	}
	f := b[0]
	p := 1
	var elen int
	switch f & 3 {
	case 0, 1, 2:
		elen = int(f&3) + 1
	default:
		if len(b) < 2 {
			return nil, nil, false
		}
		elen = int(b[1])
		p = 2
	}
	if elen == 0 || len(b) < p+elen+0 {
		return nil, nil, false
	}
	e := IntegerBig(b[p : p+elen])
	m := new(big.Int).SetBytes(b[p+elen:])
	if f&0x40 != 0 {
		m.Neg(m)
	}
	var lg uint
	switch (f >> 4) & 3 {
	case 0:
		lg = 1
	case 1:
		lg = 3
	case 2:
		lg = 4
	default:
		return nil, nil, false
	}
	e.Mul(e, big.NewInt(int64(lg)))
	e.Add(e, big.NewInt(int64((f>>2)&3))) // the binary scaling factor
	return m, e, true
}

// RealToFloat64 returns the value of the content octets b as a float64 (the
// nearest double: a value beyond the range is an infinity or zero, one with
// more digits than a double holds is rounded). Octets that are no REAL are
// ErrReal.
func RealToFloat64(b []byte) (float64, error) {
	if len(b) == 0 {
		return 0, nil
	}
	switch b[0] {
	case 0x40:
		return math.Inf(1), nil
	case 0x41:
		return math.Inf(-1), nil
	case 0x42:
		return math.NaN(), nil
	case 0x43:
		return math.Copysign(0, -1), nil
	}
	if b[0]&0x80 != 0 {
		m, e, ok := RealBase2(b)
		if !ok {
			return 0, ErrReal
		}
		if m.Sign() == 0 {
			return 0, nil
		}
		if !e.IsInt64() || e.Int64() > 1<<20 {
			return math.Inf(m.Sign()), nil
		}
		if e.Int64() < -(1 << 20) {
			return math.Copysign(0, float64(m.Sign())), nil
		}
		fl := new(big.Float).SetInt(m)
		fl.SetMantExp(fl, int(e.Int64()))
		v, _ := fl.Float64()
		return v, nil
	}
	if b[0]&0xC0 == 0 && b[0]&0x3F >= 1 && b[0]&0x3F <= 3 && len(b) > 1 {
		s := strings.ReplaceAll(strings.TrimSpace(string(b[1:])), ",", ".")
		v, err := strconv.ParseFloat(s, 64)
		if err != nil {
			if ne, ok := err.(*strconv.NumError); !ok || ne.Err != strconv.ErrRange {
				return 0, ErrReal
			}
		}
		return v, nil
	}
	return 0, ErrReal
}

// RealFromDecimal returns the content octets of the base 10 value written by
// the notation realnumber text (X.680 12.9, 21.8; digits, an optional point
// and fraction, an optional exponent, an optional leading minus sign) in the
// NR3 form of X.690 8.5.8 and 11.3.2: 1.5 is 03 "15.E-1". The digits are kept
// exactly, whatever their number. A zero is plus zero, or minus zero with the
// minus sign (these are no base 10 values, X.680 21.3 NOTE).
func RealFromDecimal(text string) ([]byte, error) {
	s := text
	neg := false
	if strings.HasPrefix(s, "-") {
		neg = true
		s = s[1:]
	}
	exp := new(big.Int)
	if i := strings.IndexAny(s, "eE"); i >= 0 {
		if _, ok := exp.SetString(strings.TrimPrefix(s[i+1:], "+"), 10); !ok {
			return nil, ErrReal
		}
		s = s[:i]
	}
	ip, fp := s, ""
	if i := strings.IndexAny(s, ".,"); i >= 0 {
		ip, fp = s[:i], s[i+1:]
	}
	if ip == "" && fp == "" {
		return nil, ErrReal
	}
	for _, c := range ip + fp {
		if c < '0' || c > '9' {
			return nil, ErrReal
		}
	}
	digits := strings.TrimLeft(ip+fp, "0")
	exp.Sub(exp, big.NewInt(int64(len(fp))))
	if digits == "" {
		if neg {
			return []byte{0x43}, nil
		}
		return []byte{}, nil
	}
	t := strings.TrimRight(digits, "0")
	exp.Add(exp, big.NewInt(int64(len(digits)-len(t))))
	out := []byte{0x03}
	if neg {
		out = append(out, '-')
	}
	out = append(out, t...)
	out = append(out, '.', 'E')
	if exp.Sign() == 0 {
		out = append(out, '+', '0')
	} else {
		out = append(out, exp.String()...)
	}
	return out, nil
}

// RealDecimal is RealFromDecimal for a text the generator wrote (the DEFAULT
// of a REAL member): it panics on a text that is no number.
func RealDecimal(text string) []byte {
	b, err := RealFromDecimal(text)
	if err != nil {
		panic("rt.RealDecimal: " + text)
	}
	return b
}

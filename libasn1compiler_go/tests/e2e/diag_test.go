package e2e

import (
	"errors"
	"strings"
	"sync"
	"testing"

	dg "asn1cgo.test/go/diagtypes"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Why a PER/APER decode failed (tests/e2e/diag.asn): the decode error carries
// rt.Error.Reason, CType and BitOffset next to rt.ErrDecode. Every bad input
// is written by hand from X.691: both PER variants put these small values
// into the same bits, so one byte string serves APER and UPER.
type diagCase struct {
	name   string
	dec    func(b []byte) error
	in     []byte
	reason rt.Reason
	ctype  string
}

func diagCases() []diagCase {
	type dec = func(b []byte) error
	wrap := func(f func(b []byte) error) dec { return f }
	var cs []diagCase
	for _, v := range []struct {
		kind string
		num  dec
		ch   dec
		en   dec
		seq  dec
		lst  dec
		in   dec
	}{
		{"aper",
			wrap(func(b []byte) error { _, e := dg.DecodeDgNumA(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeDgCh(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeDgEn(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeDgSeq(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeDgLst(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeDgIn(b); return e })},
		{"uper",
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgNumA(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgCh(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgEn(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgSeq(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgLst(b); return e }),
			wrap(func(b []byte) error { _, e := dg.DecodeUPERDgIn(b); return e })},
	} {
		cs = append(cs,
			// INTEGER (0..10) is 4 bits: 15 is out of range.
			diagCase{v.kind + "/int-range", v.num, []byte{0xf0}, rt.ReasonIntRange, "DgNumA"},
			// The same, as a member: the failing type is the INTEGER.
			diagCase{v.kind + "/int-range-member", v.in, []byte{0xf0}, rt.ReasonIntRange, "DgNum"},
			// SEQUENCE { id INTEGER (0..255), flag OPTIONAL } cut short.
			diagCase{v.kind + "/truncated", v.seq, []byte{0x80}, rt.ReasonTruncated, ""},
			// A CHOICE of 3 alternatives has a 2 bit index: 3 is invalid.
			diagCase{v.kind + "/choice-index", v.ch, []byte{0xc0}, rt.ReasonChoiceIndex, "DgCh"},
			// ENUMERATED { x, y, z } has a 2 bit index: 3 is invalid.
			diagCase{v.kind + "/enum-index", v.en, []byte{0xc0}, rt.ReasonEnumIndex, "DgEn"})
	}
	// SEQUENCE OF NULL with 201 elements: UPER refuses such a count of elements
	// that take no bits; the APER decoder has no such guard and accepts it.
	cs = append(cs, diagCase{"uper/length", func(b []byte) error { _, e := dg.DecodeUPERDgNulls(b); return e },
		[]byte{0x80, 0xc9}, rt.ReasonLength, "DgNulls"})
	return cs
}

func checkDiag(c diagCase, err error) string {
	var e *rt.Error
	if !errors.Is(err, rt.ErrDecode) || !errors.As(err, &e) {
		return "err = " + errString(err) + ", want rt.ErrDecode"
	}
	if errors.Is(err, rt.ErrConstraint) {
		return "a decoder failure must not match rt.ErrConstraint"
	}
	if e.Reason != c.reason {
		return "Reason = " + e.Reason.String() + ", want " + c.reason.String()
	}
	if c.ctype != "" && e.CType != c.ctype {
		return "CType = " + e.CType + ", want " + c.ctype
	}
	if e.BitOffset < 0 {
		return "BitOffset < 0"
	}
	oor := c.reason == rt.ReasonIntRange || c.reason == rt.ReasonLength
	if errors.Is(err, rt.ErrOutOfRange) != oor {
		return "ErrOutOfRange match is wrong"
	}
	if errors.Is(err, rt.ErrTruncated) != (c.reason == rt.ReasonTruncated) {
		return "ErrTruncated match is wrong"
	}
	if !strings.Contains(e.Error(), c.reason.String()) || !strings.Contains(e.Error(), "decode RC=") {
		return "message lacks the reason or the RC: " + e.Error()
	}
	return ""
}

func errString(err error) string {
	if err == nil {
		return "<nil>"
	}
	return err.Error()
}

func TestDecodeDiag(t *testing.T) {
	for _, c := range diagCases() {
		if msg := checkDiag(c, c.dec(c.in)); msg != "" {
			t.Errorf("%s: %s", c.name, msg)
		}
	}
}

// A successful decode, and a failure that is not a PER decode failure, carry
// no reason.
func TestDecodeDiagUnaffected(t *testing.T) {
	v, err := dg.DecodeDgNumA([]byte{0x50}) // 5
	if err != nil || int64(*v) != 5 {
		t.Fatalf("DecodeDgNum = %v, %v", v, err)
	}
	v, err = dg.DecodeUPERDgNumA([]byte{0x50})
	if err != nil || int64(*v) != 5 {
		t.Fatalf("DecodeUPERDgNum = %v, %v", v, err)
	}
	// Trailing bytes are ErrTrailing, not a decode failure with a reason.
	_, err = dg.DecodeDgNumA([]byte{0x50, 0x00})
	var e *rt.Error
	if !errors.Is(err, rt.ErrTrailing) || !errors.As(err, &e) || e.Reason != rt.ReasonNone || e.BitOffset != -1 {
		t.Errorf("trailing: err = %v", err)
	}
	// Encode errors have no reason either.
	bad := dg.DgIn{N: 11}
	_, err = bad.Encode()
	if !errors.Is(err, rt.ErrConstraint) || errors.Is(err, rt.ErrOutOfRange) ||
		!errors.As(err, &e) || e.Reason != rt.ReasonNone || e.BitOffset != -1 {
		t.Errorf("encode: err = %v", err)
	}
	// The message keeps its "decode RC=N: meaning" prefix and adds the reason.
	_, err = dg.DecodeDgNumA([]byte{0xf0})
	if err == nil || !strings.Contains(err.Error(), "decode RC=2: invalid encoding") ||
		!strings.Contains(err.Error(), ": value out of range (type DgNumA, bit ") {
		t.Errorf("message = %v", err)
	}
}

// A SEQUENCE OF / SET OF whose count of elements is above its SIZE upper
// bound fails to decode with ReasonLength (the 2 bit length code 3 of
// SIZE(1..3) stands for 4). A string above the bound still decodes, and the
// check made after the decode reports it as ErrConstraint, which is not a
// decode failure.
func TestDecodeDiagLengthAboveSize(t *testing.T) {
	// A 2 bit length of 3 is 4 octets for SIZE(1..3), then the 4 octets.
	b := []byte{0xc0, 0x00, 0x00, 0x00, 0x00}
	_, err := dg.DecodeUPERDgOctA(b)
	var e *rt.Error
	if !errors.Is(err, rt.ErrConstraint) || errors.Is(err, rt.ErrDecode) ||
		errors.Is(err, rt.ErrOutOfRange) || !errors.As(err, &e) || e.Reason != rt.ReasonNone {
		t.Errorf("OCTET STRING above its SIZE: err = %v, want only rt.ErrConstraint", err)
	}
	_, err = dg.DecodeDgOctA(b)
	if !errors.Is(err, rt.ErrConstraint) || errors.Is(err, rt.ErrDecode) {
		t.Errorf("OCTET STRING above its SIZE (APER): err = %v, want only rt.ErrConstraint", err)
	}
	// SEQUENCE (SIZE(1..3)) OF: 4 elements of 3 bits are refused at decode.
	for name, dec := range map[string]func([]byte) error{
		"UPER": func(b []byte) error { _, e := dg.DecodeUPERDgLst(b); return e },
		"APER": func(b []byte) error { _, e := dg.DecodeDgLst(b); return e },
	} {
		err = dec([]byte{0xc0, 0x00})
		if !errors.Is(err, rt.ErrDecode) || !errors.Is(err, rt.ErrOutOfRange) ||
			errors.Is(err, rt.ErrConstraint) || !errors.As(err, &e) || e.Reason != rt.ReasonLength {
			t.Errorf("SEQUENCE OF above its SIZE (%s): err = %v, want ErrDecode, ErrOutOfRange, ReasonLength", name, err)
		}
	}
	// 3 elements are within the bound.
	if l, err := dg.DecodeUPERDgLst([]byte{0x80, 0x00}); err != nil || len(*l) != 3 {
		t.Errorf("SEQUENCE OF within its SIZE: %v, %v; want 3 elements and no error", l, err)
	}
}

// diag is per call: parallel decodes of good and bad input never see each
// other's reason (run under -race by run-e2e.sh).
func TestDecodeDiagParallelUPER(t *testing.T) {
	cs := diagCases()
	var wg sync.WaitGroup
	errc := make(chan string, 64)
	for g := 0; g < 8; g++ {
		wg.Add(1)
		go func(g int) {
			defer wg.Done()
			for i := 0; i < 200; i++ {
				c := cs[(g+i)%len(cs)]
				if msg := checkDiag(c, c.dec(c.in)); msg != "" {
					select {
					case errc <- c.name + ": " + msg:
					default:
					}
					return
				}
				if v, err := dg.DecodeUPERDgNumA([]byte{0x50}); err != nil || int64(*v) != 5 {
					select {
					case errc <- "good decode failed: " + errString(err):
					default:
					}
					return
				}
			}
		}(g)
	}
	wg.Wait()
	close(errc)
	for m := range errc {
		t.Error(m)
	}
}

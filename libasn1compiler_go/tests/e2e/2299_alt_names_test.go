// KNOWN-ISSUES rows 813, 814: two types of an object set which give one Go
// name are two alternatives, the later one with _2, in the order of the
// objects, as in C. Each id has its own constraint. The aligned PER octets are
// those of the C code (check-2285, check-2286).
package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	c "asn1cgo.test/go/mod2299c"
	p "asn1cgo.test/go/mod2299p"
)

func ok2299[T interface{ Encode() ([]byte, error) }](t *testing.T, v T,
	want string, decode func([]byte) (T, error)) {
	t.Helper()
	out, err := v.Encode()
	if err != nil || hex.EncodeToString(out) != want {
		t.Fatalf("%+v encode: %x %v, want %s", v, out, err, want)
	}
	back, err := decode(out)
	if err != nil || !reflect.DeepEqual(back, v) {
		t.Fatalf("decode %s: %+v %v, want %+v", want, back, err, v)
	}
}

// the value is refused by Encode, and the octets by Decode
func no2299[T interface{ Encode() ([]byte, error) }](t *testing.T, v T,
	octets string, decode func([]byte) (T, error)) {
	t.Helper()
	if out, err := v.Encode(); err == nil {
		t.Fatalf("%+v encoded: %x", v, out)
	}
	if octets == "" {
		return
	}
	in, _ := hex.DecodeString(octets)
	if back, err := decode(in); err == nil {
		t.Fatalf("%s decoded: %+v", octets, back)
	}
}

func Test2299AltNamesPrimitive(t *testing.T) {
	ptr := func(v p.T2299p) *p.T2299p { return &v }
	d := p.DecodeT2299p
	ok2299(t, ptr(p.NewT2299pId1(3)), "01010160", d)
	ok2299(t, ptr(p.NewT2299pId2(5)), "010201a0", d)
	ok2299(t, ptr(p.NewT2299pId3(5)), "01030150", d)
	ok2299(t, ptr(p.NewT2299pId4(0)), "010401a0", d)
	ok2299(t, ptr(p.NewT2299pId5(0)), "01050100", d)
	ok2299(t, ptr(p.NewT2299pId6(3)), "01060160", d)
	no2299(t, ptr(p.NewT2299pId1(6)), "010101c0", d)
	no2299(t, ptr(p.NewT2299pId2(3)), "01020160", d)
	no2299(t, ptr(p.NewT2299pId4(5)), "010401c0", d)
	no2299(t, ptr(p.NewT2299pId5(3)), "01050160", d)
	no2299(t, ptr(p.NewT2299pId6(6)), "010601c0", d)
	// ids 1 and 6 have one type: one alternative
	if a, b := p.NewT2299pId1(3).Value.Present, p.NewT2299pId6(3).Value.Present; a != b {
		t.Fatalf("ids 1 and 6: alternatives %d and %d", a, b)
	}
	// an alternative of another id is refused
	v := p.NewT2299pId1(3)
	v.Id = 2
	no2299(t, &v, "", d)
}

func Test2299AltNamesConstructed(t *testing.T) {
	ptr := func(v c.T2299c) *c.T2299c { return &v }
	d := c.DecodeT2299c
	ok2299(t, ptr(c.NewT2299cId1(c.T2299cVSEQUENCEMINTEGER50{M: 0})), "010101a0", d)
	ok2299(t, ptr(c.NewT2299cId2(c.T2299cVSEQUENCEMINTEGER502{M: 0})), "01020100", d)
	ok2299(t, ptr(c.NewT2299cId3(c.T2299cVSEQUENCEMINTEGER05{M: 5})), "01030150", d)
	ok2299(t, ptr(c.NewT2299cId6(c.T2299cVSEQUENCEOFINTEGER50{0})), "01060201a0", d)
	ok2299(t, ptr(c.NewT2299cId7(c.T2299cVSEQUENCEOFINTEGER502{0})), "0107020100", d)
	no2299(t, ptr(c.NewT2299cId1(c.T2299cVSEQUENCEMINTEGER50{M: 5})), "", d)
	no2299(t, ptr(c.NewT2299cId2(c.T2299cVSEQUENCEMINTEGER502{M: 3})), "01020160", d)
	no2299(t, ptr(c.NewT2299cId6(c.T2299cVSEQUENCEOFINTEGER50{5})), "", d)
	no2299(t, ptr(c.NewT2299cId7(c.T2299cVSEQUENCEOFINTEGER502{3})), "", d)
}

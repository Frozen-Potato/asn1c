package e2e

import (
	"reflect"
	"testing"

	pl "asn1cgo.test/go/perlonglist"
)

// KNOWN-ISSUES row 527: the UPER and APER decoders accept a list of any
// length whose elements take bits of the stream (also over 16384 elements,
// where the count is fragmented, X.691 11.9.3.8). The memory of elements that
// take none is limited for the message (row 664).

func longRecs(n int) []pl.LRec {
	l := make([]pl.LRec, n)
	for i := range l {
		l[i] = pl.LRec{B: i%3 == 0, I: int64(i % 4)}
	}
	return l
}

func TestPerLongList(t *testing.T) {
	for _, n := range []int{200, 201, 1000, 16383, 16384, 16385, 40000} {
		a := pl.LSeq(longRecs(n))
		for name, c := range map[string]struct {
			enc func() ([]byte, error)
			dec func([]byte) (*pl.LSeq, error)
		}{
			"UPER": {a.EncodeUPER, pl.DecodeUPERLSeq},
			"APER": {a.Encode, pl.DecodeLSeq},
		} {
			b, err := c.enc()
			if err != nil {
				t.Fatalf("%s %d: encode: %v", name, n, err)
			}
			got, err := c.dec(b)
			if err != nil || !reflect.DeepEqual(*got, a) {
				t.Fatalf("%s %d: round trip failed (%v)", name, n, err)
			}
		}
		s := pl.LSet(longRecs(n))
		b, err := s.EncodeUPER()
		if err != nil {
			t.Fatalf("SET OF %d: encode: %v", n, err)
		}
		if got, err := pl.DecodeUPERLSet(b); err != nil || len(*got) != n {
			t.Fatalf("SET OF %d: UPER decode: %v", n, err)
		}
		z := pl.LSized(longRecs(n))
		b, err = z.EncodeUPER()
		if err != nil {
			t.Fatalf("SIZE %d: encode: %v", n, err)
		}
		if got, err := pl.DecodeUPERLSized(b); err != nil || len(*got) != n {
			t.Fatalf("SIZE %d: UPER decode: %v", n, err)
		}
	}
	for _, n := range []int{1, 200, 201, 1000, 40000, 200000} {
		z := make(pl.LNull, n)
		b, err := z.EncodeUPER()
		if err != nil {
			t.Fatalf("NULL list %d: encode: %v", n, err)
		}
		_, err = pl.DecodeUPERLNull(b)
		if (err == nil) != (n <= 40000) {
			t.Errorf("NULL list %d: UPER decode: %v", n, err)
		}
		b, err = z.Encode()
		if err != nil {
			t.Fatalf("NULL list %d: APER encode: %v", n, err)
		}
		_, err = pl.DecodeLNull(b)
		if (err == nil) != (n <= 40000) {
			t.Errorf("NULL list %d: APER decode: %v", n, err)
		}
	}
}

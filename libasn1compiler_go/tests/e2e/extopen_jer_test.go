// JER of an extension marker and extension additions in a SEQUENCE or SET
// with an open type (tests/e2e/extopen.asn); copied by tests/run-e2e.sh for
// its -gen-JER run.
package e2e

import (
	"bytes"
	"testing"

	eo "asn1cgo.test/go/extopen"
)

func TestJERExtOpen(t *testing.T) {
	nw := eo.NewENewId2(7)
	nw.Enum = i64(200)
	nw.Eflag = &eoTrue
	ad := eo.NewEAddId2(7)
	ad.Etail = &eoTrue
	// the value of each type survives EncodeJER -> DecodeJER (compared as APER)
	type rt struct {
		name string
		want string
		json func() ([]byte, error)
		aper func() ([]byte, error)
		back func(j []byte) ([]byte, error)
	}
	o := eo.NewEOldId2(7)
	nwv := nw
	adv := ad
	adAbsent := eo.EAdd{Eid: 2, Eprio: eo.EPrioIgnore}
	tests := []rt{
		{"old", `{"eid":2,"eprio":"ignore","eval":7}`, o.EncodeJER, o.Encode,
			func(j []byte) ([]byte, error) {
				v, err := eo.DecodeJEREOld(j)
				if err != nil {
					return nil, err
				}
				return v.Encode()
			}},
		{"new", `{"eid":2,"eprio":"ignore","eval":7,"enum":200,"eflag":true}`, nwv.EncodeJER, nwv.Encode,
			func(j []byte) ([]byte, error) {
				v, err := eo.DecodeJERENew(j)
				if err != nil {
					return nil, err
				}
				return v.Encode()
			}},
		{"add", `{"eid":2,"eprio":"ignore","eval":7,"etail":true}`, adv.EncodeJER, adv.Encode,
			func(j []byte) ([]byte, error) {
				v, err := eo.DecodeJEREAdd(j)
				if err != nil {
					return nil, err
				}
				return v.Encode()
			}},
		{"add-absent", `{"eid":2,"eprio":"ignore"}`, adAbsent.EncodeJER, adAbsent.Encode,
			func(j []byte) ([]byte, error) {
				v, err := eo.DecodeJEREAdd(j)
				if err != nil {
					return nil, err
				}
				return v.Encode()
			}},
	}
	for _, c := range tests {
		got, err := c.json()
		if err != nil {
			t.Fatalf("%s: EncodeJER: %v", c.name, err)
		}
		if string(got) != c.want {
			t.Fatalf("%s: EncodeJER = %s, want %s", c.name, got, c.want)
		}
		aper, err := c.aper()
		if err != nil {
			t.Fatal(err)
		}
		b, err := c.back([]byte(c.want))
		if err != nil || !bytes.Equal(b, aper) {
			t.Fatalf("%s: APER of DecodeJER = % x (%v), want % x", c.name, b, err, aper)
		}
	}
}

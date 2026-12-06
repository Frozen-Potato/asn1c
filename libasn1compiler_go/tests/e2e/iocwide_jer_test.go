// JER of the open types whose id is an inline wide INTEGER type
// (tests/e2e/iocwide.asn); copied by tests/run-e2e.sh for its -gen-JER run.
// Go EncodeJER must equal the C converter's JER of the same XER value, and
// DecodeJER<T> must give the value back.
package e2e

import (
	"bytes"
	"encoding/json"
	"reflect"
	"testing"

	iw "asn1cgo.test/go/iocwide"
)

func TestJERIocWideInline(t *testing.T) {
	bin := converter(t)
	m3 := iw.NewWM3Id9223372036854775807(iw.Vc{C: 7})
	m4 := iw.NewWM4Id4294967296(iw.Vb{B: 7})
	for _, c := range iwCases() {
		var js []byte
		var err error
		switch c.name {
		case "WM3-9223372036854775807":
			if js, err = m3.EncodeJER(); err == nil {
				var back *iw.WM3
				if back, err = iw.DecodeJERWM3(js); err == nil && !reflect.DeepEqual(*back, m3) {
					t.Errorf("%s: DecodeJER = %+v, want %+v", c.name, *back, m3)
				}
			}
		case "WM4-4294967296":
			if js, err = m4.EncodeJER(); err == nil {
				var back *iw.WM4
				if back, err = iw.DecodeJERWM4(js); err == nil && !reflect.DeepEqual(*back, m4) {
					t.Errorf("%s: DecodeJER = %+v, want %+v", c.name, *back, m4)
				}
			}
		default:
			continue
		}
		if err != nil {
			t.Errorf("%s: JER: %v", c.name, err)
			continue
		}
		ref, ok := siConv(t, bin, c, []byte(c.xer), "-ixer", "-ojer")
		if !ok {
			continue
		}
		// the converter pretty-prints; the key order and the values must agree
		var cref bytes.Buffer
		if err := json.Compact(&cref, bytes.TrimSpace(ref)); err != nil {
			t.Errorf("%s: C JER %s: %v", c.name, ref, err)
		} else if !bytes.Equal(cref.Bytes(), bytes.TrimSpace(js)) {
			t.Errorf("%s: Go JER %s != C JER of the XER value %s", c.name, js, cref.Bytes())
		}
	}
}

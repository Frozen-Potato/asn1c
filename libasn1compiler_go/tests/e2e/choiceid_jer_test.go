// JER of an open type whose id is an alternative of a CHOICE that a dotted
// path names (tests/e2e/choiceid.asn); copied by tests/run-e2e.sh for its -gen-JER run. Go
// EncodeJER must equal the C converter's JER of the same XER value, and
// DecodeJER<T> must give the value back.
package e2e

import (
	"bytes"
	"encoding/json"
	"reflect"
	"testing"
)

func TestJERChoiceId(t *testing.T) {
	bin := converter(t)
	for _, c := range allChoiceIdCases() {
		m := reflect.ValueOf(c.val).MethodByName("EncodeJER")
		if !m.IsValid() {
			t.Fatalf("%s: no EncodeJER", c.name)
		}
		r := m.Call(nil)
		if err, _ := r[1].Interface().(error); err != nil {
			t.Errorf("%s: EncodeJER: %v", c.name, err)
			continue
		}
		js := r[0].Bytes()
		dec := jerDec["choiceid."+c.pdu]
		if dec == nil {
			t.Fatalf("%s: no DecodeJER%s", c.name, c.pdu)
		}
		back, err := dec(js)
		if err != nil {
			t.Errorf("%s: DecodeJER(%s): %v", c.name, js, err)
		} else if !reflect.DeepEqual(back, c.val) {
			t.Errorf("%s: DecodeJER(%s) = %+v, want %+v", c.name, js, back, c.val)
		}
		ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-ojer")
		if !ok {
			continue
		}
		var cref bytes.Buffer
		if err := json.Compact(&cref, bytes.TrimSpace(ref)); err != nil {
			t.Errorf("%s: C JER %s: %v", c.name, ref, err)
		} else if !bytes.Equal(cref.Bytes(), bytes.TrimSpace(js)) {
			t.Errorf("%s: Go JER %s != C JER of the XER value %s", c.name, js, cref.Bytes())
		}
	}
}

// JER of an open type member not named value with constructed types written
// in the objects (tests/e2e/inlmem.asn); copied by tests/run-e2e.sh for its
// -gen-JER run. Go EncodeJER must equal the C converter's JER of the same XER
// value, and DecodeJER<T> must give the value back.
package e2e

import (
	"bytes"
	"encoding/json"
	"reflect"
	"testing"

	im "asn1cgo.test/go/inlmem"
)

func TestJERInlMem(t *testing.T) {
	bin := converter(t)
	for _, c := range inlMemCases() {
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
		dec := jerDec["inlmem."+c.pdu]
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

// The id decides the type of the open type: an id that does not match it does
// not decode, and a wrong id is not encoded.
func TestJERInlMemWrongId(t *testing.T) {
	a := im.ImO{Type: 5, Value: imValue[im.ImOValue](5)}
	js, err := a.EncodeJER()
	if err != nil {
		t.Fatal(err)
	}
	for _, id := range []string{"7", "3"} {
		bad := bytes.Replace(js, []byte(`"type":5`), []byte(`"type":`+id), 1)
		if bytes.Equal(bad, js) {
			t.Fatalf("no id in %s", js)
		}
		if v, err := im.DecodeJERImO(bad); err == nil {
			t.Errorf("DecodeJER(%s) = %+v", bad, v)
		}
	}
	w := im.ImOx{Type: 1, Value: imValue[im.ImOxValue](5)}
	if b, err := w.EncodeJER(); err == nil {
		t.Errorf("EncodeJER id 1 with a SEQUENCE: %s", b)
	}
}

// JER of an open type whose id is reached through the CHOICE alternative that
// holds it (tests/e2e/choiceat.asn); copied by tests/run-e2e.sh for its
// -gen-JER run. Go EncodeJER must equal the C converter's JER of the same XER
// value, and DecodeJER<T> must give the value back (JSON members come in any
// order, X.697 A.4: the id may follow the open type).
package e2e

import (
	"bytes"
	"encoding/json"
	"reflect"
	"testing"
)

func TestJERChoiceAt(t *testing.T) {
	bin := converter(t)
	for _, c := range choiceAtCases() {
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
		dec := jerDec["choiceat."+c.pdu]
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

// JSON members in any order inside the alternative: the id first and last gives
// the same value.
func TestJERChoiceAtOrder(t *testing.T) {
	for _, c := range choiceAtCases() {
		js := reflect.ValueOf(c.val).MethodByName("EncodeJER").Call(nil)[0].Bytes()
		var top map[string]json.RawMessage
		if err := json.Unmarshal(js, &top); err != nil {
			continue
		}
		alt, ok := top["a"]
		if !ok {
			continue
		}
		var o map[string]json.RawMessage
		if err := json.Unmarshal(alt, &o); err != nil || len(o) < 2 {
			continue
		}
		keys := make([]string, 0, len(o))
		for k := range o {
			keys = append(keys, k)
		}
		for i := 0; i < len(keys); i++ {
			for j := i + 1; j < len(keys); j++ {
				if keys[j] > keys[i] {
					keys[i], keys[j] = keys[j], keys[i]
				}
			}
		}
		var buf bytes.Buffer
		buf.WriteString(`{"a":{`)
		for i, k := range keys {
			if i > 0 {
				buf.WriteByte(',')
			}
			kb, _ := json.Marshal(k)
			buf.Write(kb)
			buf.WriteByte(':')
			buf.Write(o[k])
		}
		buf.WriteString("}}")
		back, err := jerDec["choiceat."+c.pdu](buf.Bytes())
		if err != nil {
			t.Errorf("%s: DecodeJER(%s): %v", c.name, buf.Bytes(), err)
		} else if !reflect.DeepEqual(back, c.val) {
			t.Errorf("%s: DecodeJER(%s) = %+v, want %+v", c.name, buf.Bytes(), back, c.val)
		}
	}
}

// JER of a list of open types selected by a component of an enclosing type
// (tests/e2e/openlist.asn); copied by tests/run-e2e.sh for its -gen-JER run.
// Go EncodeJER must equal the C converter's JER of the same XER value, and
// DecodeJER<T> must give the value back (JSON members come in any order,
// X.697 A.4: the id may follow the list).
package e2e

import (
	"bytes"
	"encoding/json"
	"reflect"
	"testing"

	ol "asn1cgo.test/go/openlist"
)

func TestJEROpenList(t *testing.T) {
	bin := converter(t)
	for _, c := range openListCases() {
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
		dec := jerDec["openlist."+c.pdu]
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

// JSON members in any order: the id first and last gives the same value.
func TestJEROpenListOrder(t *testing.T) {
	for _, c := range openListCases() {
		m := reflect.ValueOf(c.val).MethodByName("EncodeJER")
		r := m.Call(nil)
		js := r[0].Bytes()
		var o map[string]json.RawMessage
		if err := json.Unmarshal(js, &o); err != nil || len(o) < 2 {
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
		buf.WriteByte('{')
		for i, k := range keys {
			if i > 0 {
				buf.WriteByte(',')
			}
			kb, _ := json.Marshal(k)
			buf.Write(kb)
			buf.WriteByte(':')
			buf.Write(o[k])
		}
		buf.WriteByte('}')
		back, err := jerDec["openlist."+c.pdu](buf.Bytes())
		if err != nil {
			t.Errorf("%s: DecodeJER(%s): %v", c.name, buf.Bytes(), err)
		} else if !reflect.DeepEqual(back, c.val) {
			t.Errorf("%s: DecodeJER(%s) = %+v, want %+v", c.name, buf.Bytes(), back, c.val)
		}
	}
}

// JER: the id decides the type of every element of the list, wherever the id
// is; an id that does not match the elements, or the object set does not
// have, does not decode, and a wrong or absent id is not encoded.
func TestJEROpenListWrongId(t *testing.T) {
	a := ol.OlAfter{Type: 1, Values: olMk[ol.OlAfterValuesMember](1, 2)}
	js, err := a.EncodeJER()
	if err != nil {
		t.Fatal(err)
	}
	for _, id := range []string{"2", "9"} {
		bad := bytes.Replace(js, []byte(`"type":1`), []byte(`"type":`+id), 1)
		if bytes.Equal(bad, js) {
			t.Fatalf("no id in %s", js)
		}
		if v, err := ol.DecodeJEROlAfter(bad); err == nil {
			t.Errorf("DecodeJER(%s) = %+v", bad, v)
		}
	}
	w := ol.OlAfter{Type: 2, Values: olMk[ol.OlAfterValuesMember](1, 2)}
	if b, err := w.EncodeJER(); err == nil {
		t.Errorf("EncodeJER id 2 with BOOLEAN: %s", b)
	}
	mix := ol.OlAfter{Type: 1, Values: olMk[ol.OlAfterValuesMember](1, 1)}
	mix.Values = append(mix.Values, olMk[ol.OlAfterValuesMember](2, 1)...)
	if b, err := mix.EncodeJER(); err == nil {
		t.Errorf("EncodeJER of a mixed list: %s", b)
	}
	o := ol.OlOptId{Values: olMk[ol.OlOptIdValuesMember](1, 1)}
	if b, err := o.EncodeJER(); err == nil {
		t.Errorf("EncodeJER without the id: %s", b)
	}
}

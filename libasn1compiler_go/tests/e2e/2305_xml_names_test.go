package modulexmltagnames

import (
	"reflect"
	"strings"
	"testing"
)

// X.680 14.2: the XML name of a type whose name begins with "XML" has a LOW
// LINE before it. The wanted text is that of the C test check-2305.

func TestXMLTypeNames(t *testing.T) {
	n := func(v int64) XMLnum { return XMLnum(v) }
	in := &XMLtop{
		One:   XMLitem{A: 5},
		List:  XMLtopList{n(1)},
		Bound: XMLtopBound{n(2)},
		Named: XMLtopNamed{n(3)},
		Plain: XMLtopPlain{Xmlplain(4)},
		Id:    1,
		Value: XMLtopValue{Present: XMLtopValuePrXMLitem, XMLitem: &XMLitem{A: 6}},
	}
	b, err := xerXMLtop(in)
	if err != nil {
		t.Fatal(err)
	}
	want := "<_XMLtop><one><a>5</a></one><list><_XMLnum>1</_XMLnum></list>" +
		"<bound><_XMLnum>2</_XMLnum></bound><named><elem>3</elem></named>" +
		"<plain><Xmlplain>4</Xmlplain></plain><id>1</id>" +
		"<value><_XMLitem><a>6</a></_XMLitem></value></_XMLtop>"
	if got := strings.Join(strings.Fields(string(b)), ""); got != want {
		t.Fatalf("XER: got %s, want %s", got, want)
	}
	for _, c := range []struct {
		name string
		enc  func() ([]byte, error)
		dec  func([]byte) (*XMLtop, error)
	}{
		{"APER", in.Encode, DecodeXMLtop},
		{"UPER", in.EncodeUPER, DecodeUPERXMLtop},
		{"JER", in.EncodeJER, DecodeJERXMLtop},
	} {
		e, err := c.enc()
		if err != nil {
			t.Fatalf("%s: encode: %v", c.name, err)
		}
		got, err := c.dec(e)
		if err != nil || !reflect.DeepEqual(got, in) {
			t.Fatalf("%s: decode %X: got=%+v err=%v", c.name, e, got, err)
		}
	}
}

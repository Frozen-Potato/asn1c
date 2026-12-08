// An open type that is the element of a SET OF or SEQUENCE OF, selected by a
// component of an enclosing type (tests/e2e/openlist.asn, X.682 10.9, 10.10):
// the Go list is []<List>Member, each element the value union of the object
// set, the id an ordinary field of the SEQUENCE. Copied into the generated
// module by tests/run-e2e.sh together with groupopen_test.go (the goCase
// helpers), seqof_test.go (siCase helpers), bits_test.go (bsXML) and
// default_test.go (the C converter).
//
// Per case: Go's APER decode and UPER round trip give the value back, the C
// converter agrees (XER -> APER, APER re-encode, APER -> XER), so the Go
// encoding is the C encoding byte for byte and Go decodes what C encoded. A
// list that mixes alternatives or disagrees with the id is refused (the table
// constraint of the C encoder); an id that is absent while the list is not
// empty is refused with ErrIOCMismatch (X.682 10.18).
package e2e

import (
	"bytes"
	"errors"
	"strings"
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	ol "asn1cgo.test/go/openlist"
)

// olMk makes n elements of the alternative id.
func olMk[T any](id, n int) []T {
	var l []T
	for k := 0; k < n; k++ {
		var e T
		goUnion(&e, id)
		l = append(l, e)
	}
	return l
}

// olXer is the XER of n elements of the alternative id.
func olXer(id, n int) string {
	return strings.Repeat("<OPEN_TYPE>"+goAlt[id]+"</OPEN_TYPE>", n)
}

func openListCases() []goCase {
	var cs []goCase
	add := func(c goCase) { cs = append(cs, c) }
	for id := 1; id <= 3; id++ {
		n := func(base string) string { return base + goNum(id) }
		code := int64(id)
		tp := "<type>" + goNum(id) + "</type>"
		for _, k := range []int{1, 3} {
			kn := func(base string) string { return n(base) + "-" + goNum(k) }
			vals := "<values>" + olXer(id, k) + "</values>"

			add(goMk(kn("olattr-"), "OlAttr", "<OlAttr>"+tp+vals+"</OlAttr>",
				ol.OlAttr{Type: code, Values: olMk[ol.OlAttrValuesMember](id, k)},
				ol.DecodeOlAttr, ol.DecodeUPEROlAttr, (*ol.OlAttr).EncodeUPER))
			add(goMk(kn("olseq-"), "OlSeq", "<OlSeq><a><true/></a>"+tp+vals+"<z><false/></z></OlSeq>",
				ol.OlSeq{A: true, Type: code, Values: olMk[ol.OlSeqValuesMember](id, k)},
				ol.DecodeOlSeq, ol.DecodeUPEROlSeq, (*ol.OlSeq).EncodeUPER))
			add(goMk(kn("olafter-"), "OlAfter", "<OlAfter>"+vals+tp+"</OlAfter>",
				ol.OlAfter{Type: code, Values: olMk[ol.OlAfterValuesMember](id, k)},
				ol.DecodeOlAfter, ol.DecodeUPEROlAfter, (*ol.OlAfter).EncodeUPER))
			ov := ol.OlOptListValues(olMk[ol.OlOptListValuesMember](id, k))
			add(goMk(kn("oloptlist-"), "OlOptList", "<OlOptList>"+tp+vals+"</OlOptList>",
				ol.OlOptList{Type: code, Values: &ov},
				ol.DecodeOlOptList, ol.DecodeUPEROlOptList, (*ol.OlOptList).EncodeUPER))
			add(goMk(kn("oloptid-"), "OlOptId", "<OlOptId>"+tp+vals+"</OlOptId>",
				ol.OlOptId{Type: i64(code), Values: olMk[ol.OlOptIdValuesMember](id, k)},
				ol.DecodeOlOptId, ol.DecodeUPEROlOptId, (*ol.OlOptId).EncodeUPER))
			add(goMk(kn("olset-"), "OlSet", "<OlSet>"+vals+tp+"</OlSet>",
				ol.OlSet{Type: code, Values: olMk[ol.OlSetValuesMember](id, k)},
				ol.DecodeOlSet, ol.DecodeUPEROlSet, (*ol.OlSet).EncodeUPER))
			add(goMk(kn("olouter-"), "OlOuter", "<OlOuter>"+tp+"<inner>"+vals+"</inner></OlOuter>",
				ol.OlOuter{Type: code, Inner: ol.OlOuterInner{Values: olMk[ol.OlOuterInnerValuesMember](id, k)}},
				ol.DecodeOlOuter, ol.DecodeUPEROlOuter, (*ol.OlOuter).EncodeUPER))
			add(goMk(kn("olup-"), "OlUp", "<OlUp><inner>"+vals+"</inner>"+tp+"</OlUp>",
				ol.OlUp{Type: code, Inner: ol.OlUpInner{Values: olMk[ol.OlUpInnerValuesMember](id, k)}},
				ol.DecodeOlUp, ol.DecodeUPEROlUp, (*ol.OlUp).EncodeUPER))
			add(goMk(kn("olouteropt-"), "OlOuterOpt", "<OlOuterOpt>"+tp+"<inner>"+vals+"</inner></OlOuterOpt>",
				ol.OlOuterOpt{Type: i64(code), Inner: ol.OlOuterOptInner{Values: olMk[ol.OlOuterOptInnerValuesMember](id, k)}},
				ol.DecodeOlOuterOpt, ol.DecodeUPEROlOuterOpt, (*ol.OlOuterOpt).EncodeUPER))
			add(goMk(kn("oldot-"), "OlDot", "<OlDot><n>"+tp+"</n><inner>"+vals+"</inner></OlDot>",
				ol.OlDot{N: &ol.OlDotN{Type: code}, Inner: ol.OlDotInner{Values: olMk[ol.OlDotInnerValuesMember](id, k)}},
				ol.DecodeOlDot, ol.DecodeUPEROlDot, (*ol.OlDot).EncodeUPER))
			add(goMk(kn("olgroup-"), "OlGroup", "<OlGroup>"+tp+vals+"<x><true/></x></OlGroup>",
				ol.OlGroup{Type: code, Ext1: &ol.OlGroupExt1{Values: olMk[ol.OlGroupExt1ValuesMember](id, k), X: true}},
				ol.DecodeOlGroup, ol.DecodeUPEROlGroup, (*ol.OlGroup).EncodeUPER))
		}

		// the list is empty: no id is needed, any id is legal
		add(goMk(n("oloptid-empty-"), "OlOptId", "<OlOptId>"+tp+"<values></values></OlOptId>",
			ol.OlOptId{Type: i64(code)}, ol.DecodeOlOptId, ol.DecodeUPEROlOptId, (*ol.OlOptId).EncodeUPER))
		add(goMk(n("oloptlist-absent-"), "OlOptList", "<OlOptList>"+tp+"</OlOptList>",
			ol.OlOptList{Type: code}, ol.DecodeOlOptList, ol.DecodeUPEROlOptList, (*ol.OlOptList).EncodeUPER))
		add(goMk(n("olseq-empty-"), "OlSeq", "<OlSeq><a><true/></a>"+tp+"<values></values><z><false/></z></OlSeq>",
			ol.OlSeq{A: true, Type: code}, ol.DecodeOlSeq, ol.DecodeUPEROlSeq, (*ol.OlSeq).EncodeUPER))

		// a list in an element of a list, the id in the outermost type
		var nl ol.OlNested
		nx := "<OlNested>" + tp + "<items>"
		for r := 0; r < 2; r++ {
			nl.Items = append(nl.Items, ol.OlNestedItemsMember{
				Values: olMk[ol.OlNestedItemsMemberValuesMember](id, 2)})
			nx += "<SEQUENCE><values>" + olXer(id, 2) + "</values></SEQUENCE>"
		}
		nl.Type = i64(code)
		add(goMk(n("olnested-"), "OlNested", nx+"</items></OlNested>",
			nl, ol.DecodeOlNested, ol.DecodeUPEROlNested, (*ol.OlNested).EncodeUPER))
	}
	// the id absent, every list empty
	add(goMk("olnested-noid", "OlNested", "<OlNested><items><SEQUENCE><values></values></SEQUENCE></items></OlNested>",
		ol.OlNested{Items: ol.OlNestedItems{{}}}, ol.DecodeOlNested, ol.DecodeUPEROlNested, (*ol.OlNested).EncodeUPER))
	add(goMk("oloptid-noid", "OlOptId", "<OlOptId><values></values></OlOptId>",
		ol.OlOptId{}, ol.DecodeOlOptId, ol.DecodeUPEROlOptId, (*ol.OlOptId).EncodeUPER))
	add(goMk("oldot-noid", "OlDot", "<OlDot><inner><values></values></inner></OlDot>",
		ol.OlDot{}, ol.DecodeOlDot, ol.DecodeUPEROlDot, (*ol.OlDot).EncodeUPER))
	add(goMk("olouteropt-noid", "OlOuterOpt", "<OlOuterOpt><inner><values></values></inner></OlOuterOpt>",
		ol.OlOuterOpt{}, ol.DecodeOlOuterOpt, ol.DecodeUPEROlOuterOpt, (*ol.OlOuterOpt).EncodeUPER))

	// each element of a list of attributes has its own id
	var l ol.OlList
	lx := "<OlList>"
	for id := 1; id <= 3; id++ {
		l = append(l, ol.OlListMember{Type: int64(id), Values: olMk[ol.OlListMemberValuesMember](id, id)})
		lx += "<SEQUENCE><type>" + goNum(id) + "</type><values>" + olXer(id, id) + "</values></SEQUENCE>"
	}
	add(goMk("ollist", "OlList", lx+"</OlList>", l, ol.DecodeOlList, ol.DecodeUPEROlList, (*ol.OlList).EncodeUPER))
	return cs
}

func TestOpenListRoundTrip(t *testing.T) {
	for _, c := range openListCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if err := c.dec(aper); err != nil {
			t.Errorf("%s: decode % x: %v", c.name, aper, err)
		}
		u, err := c.uper()
		if err != nil {
			t.Errorf("%s: EncodeUPER: %v", c.name, err)
			continue
		}
		if err := c.rt(u); err != nil {
			t.Errorf("%s: DecodeUPER % x: %v", c.name, u, err)
		}
	}
}

func TestOpenListCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range openListCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c.siCase, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if re, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, aper)
		}
		if xer, ok := siConv(t, bin, c.siCase, aper, "-iaper", "-oxer"); ok && bsXML(xer) != c.xer {
			t.Errorf("%s: C XER = %s, want %s", c.name, bsXML(xer), c.xer)
		}
	}
}

// A list that mixes alternatives, or one that disagrees with the id, is
// refused (the table constraint of the C encoder, ErrConstraint); a list with
// an element that selects nothing is refused.
func TestOpenListChecks(t *testing.T) {
	mixed := func(ids ...int) []ol.OlAttrValuesMember {
		var l []ol.OlAttrValuesMember
		for _, id := range ids {
			var e ol.OlAttrValuesMember
			goUnion(&e, id)
			l = append(l, e)
		}
		return l
	}
	bad := map[string]func() ([]byte, error){
		"olattr id 1 with INTEGER": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 1, Values: mixed(2)}).Encode()
		},
		"olattr id 9": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 9, Values: mixed(1)}).Encode()
		},
		"olattr mixed list, first element agrees": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 1, Values: mixed(1, 2)}).Encode()
		},
		"olattr mixed list, last element agrees": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 2, Values: mixed(1, 1, 2)}).Encode()
		},
		"olattr element selects nothing": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 1, Values: []ol.OlAttrValuesMember{{}}}).Encode()
		},
		"olattr empty list (SIZE (1..MAX))": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 1}).Encode()
		},
		"olseq id 3 with BOOLEAN": func() ([]byte, error) {
			v := ol.OlSeq{Type: 3}
			v.Values = olMk[ol.OlSeqValuesMember](1, 2)
			return v.Encode()
		},
		"olafter id 2 with UTF8String": func() ([]byte, error) {
			return (&ol.OlAfter{Type: 2, Values: olMk[ol.OlAfterValuesMember](3, 1)}).Encode()
		},
		"olset id 1 with INTEGER": func() ([]byte, error) {
			return (&ol.OlSet{Type: 1, Values: olMk[ol.OlSetValuesMember](2, 1)}).Encode()
		},
		"olouter id 2 with BOOLEAN": func() ([]byte, error) {
			v := ol.OlOuter{Type: 2}
			v.Inner.Values = olMk[ol.OlOuterInnerValuesMember](1, 1)
			return v.Encode()
		},
		"olup id 2 with BOOLEAN": func() ([]byte, error) {
			v := ol.OlUp{Type: 2}
			v.Inner.Values = olMk[ol.OlUpInnerValuesMember](1, 2)
			return v.Encode()
		},
		"oloptlist id 3 with BOOLEAN": func() ([]byte, error) {
			l := ol.OlOptListValues(olMk[ol.OlOptListValuesMember](1, 1))
			return (&ol.OlOptList{Type: 3, Values: &l}).Encode()
		},
		"oloptid id 2 with BOOLEAN": func() ([]byte, error) {
			return (&ol.OlOptId{Type: i64(2), Values: olMk[ol.OlOptIdValuesMember](1, 1)}).Encode()
		},
		"oldot id 2 with BOOLEAN": func() ([]byte, error) {
			v := ol.OlDot{N: &ol.OlDotN{Type: 2}}
			v.Inner.Values = olMk[ol.OlDotInnerValuesMember](1, 1)
			return v.Encode()
		},
		"olgroup id 1 with INTEGER": func() ([]byte, error) {
			v := ol.OlGroup{Type: 1, Ext1: &ol.OlGroupExt1{Values: olMk[ol.OlGroupExt1ValuesMember](2, 1)}}
			return v.Encode()
		},
		"ollist second attribute wrong": func() ([]byte, error) {
			return (&ol.OlList{
				{Type: 1, Values: olMk[ol.OlListMemberValuesMember](1, 1)},
				{Type: 1, Values: olMk[ol.OlListMemberValuesMember](2, 1)},
			}).Encode()
		},
		"olnested second row wrong": func() ([]byte, error) {
			return (&ol.OlNested{Type: i64(1), Items: ol.OlNestedItems{
				{Values: olMk[ol.OlNestedItemsMemberValuesMember](1, 1)},
				{Values: olMk[ol.OlNestedItemsMemberValuesMember](3, 1)},
			}}).Encode()
		},
	}
	for name, f := range bad {
		_, err := f()
		if err == nil {
			t.Errorf("%s encoded", name)
		}
	}
	// the table constraint, not the IOC cross check, refuses these
	for name, f := range map[string]func() ([]byte, error){
		"id with the wrong alternative": bad["olattr id 1 with INTEGER"],
		"mixed list":                    bad["olattr mixed list, first element agrees"],
		"nested rows":                   bad["olnested second row wrong"],
	} {
		if _, err := f(); !errors.Is(err, rt.ErrConstraint) {
			t.Errorf("%s: %v, want ErrConstraint", name, err)
		}
	}
}

// An id that is absent while the list is not empty is refused with
// ErrIOCMismatch (X.682 10.18), before the C encoder runs; an empty list is
// legal without it.
func TestOpenListAbsentId(t *testing.T) {
	absent := map[string]func() ([]byte, error){
		"oloptid": func() ([]byte, error) {
			return (&ol.OlOptId{Values: olMk[ol.OlOptIdValuesMember](1, 1)}).Encode()
		},
		"oloptid, three elements": func() ([]byte, error) {
			return (&ol.OlOptId{Values: olMk[ol.OlOptIdValuesMember](2, 3)}).Encode()
		},
		"olouteropt": func() ([]byte, error) {
			v := ol.OlOuterOpt{}
			v.Inner.Values = olMk[ol.OlOuterOptInnerValuesMember](1, 1)
			return v.Encode()
		},
		"oldot, n absent": func() ([]byte, error) {
			v := ol.OlDot{}
			v.Inner.Values = olMk[ol.OlDotInnerValuesMember](1, 2)
			return v.Encode()
		},
		"olnested, the second row": func() ([]byte, error) {
			return (&ol.OlNested{Items: ol.OlNestedItems{
				{},
				{Values: olMk[ol.OlNestedItemsMemberValuesMember](1, 1)},
			}}).Encode()
		},
	}
	for name, f := range absent {
		if _, err := f(); !errors.Is(err, rt.ErrIOCMismatch) {
			t.Errorf("%s: %v, want ErrIOCMismatch", name, err)
		}
	}
	ok := map[string]func() ([]byte, error){
		"oloptid empty list":    func() ([]byte, error) { return (&ol.OlOptId{}).Encode() },
		"olouteropt empty list": func() ([]byte, error) { return (&ol.OlOuterOpt{}).Encode() },
		"olnested empty lists":  func() ([]byte, error) { return (&ol.OlNested{Items: ol.OlNestedItems{{}, {}}}).Encode() },
		"oloptlist absent":      func() ([]byte, error) { return (&ol.OlOptList{Type: 9 - 8}).Encode() },
		"olseq empty any id":    func() ([]byte, error) { return (&ol.OlSeq{Type: 3}).Encode() },
		"olattr id 3, one value": func() ([]byte, error) {
			return (&ol.OlAttr{Type: 3, Values: olMk[ol.OlAttrValuesMember](3, 1)}).Encode()
		},
	}
	for name, f := range ok {
		if _, err := f(); err != nil {
			t.Errorf("%s: %v", name, err)
		}
	}
}

// An id the object set does not have, in an APER encoding that C decodes (the
// id comes before the list): the decoders refuse it, they do not accept the
// elements as an empty open type.
func TestOpenListDecodeUnknownId(t *testing.T) {
	for id := 1; id <= 3; id++ {
		v := ol.OlAttr{Type: int64(id), Values: olMk[ol.OlAttrValuesMember](id, 2)}
		b, err := v.Encode()
		if err != nil {
			t.Fatal(err)
		}
		// APER: the id is the first field (a 16-bit constrained INTEGER)
		bad := append([]byte(nil), b...)
		bad[0], bad[1] = 0, 9
		if got, err := ol.DecodeOlAttr(bad); err == nil {
			t.Errorf("id %d changed to 9: decoded % x: %+v", id, bad, got)
		}
	}
}

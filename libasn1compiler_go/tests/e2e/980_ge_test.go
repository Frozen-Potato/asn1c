package e2e

import (
	"testing"

	d "asn1cgo.test/go/deep983"
	df "asn1cgo.test/go/default984"
	"reflect"
	i "asn1cgo.test/go/inline980"
	k "asn1cgo.test/go/keys981"
	p "asn1cgo.test/go/inst982"
)

// Value fields written in the class (row 472): the table has a cell for each.
func TestClassInlineValues(t *testing.T) {
	yes, seven := true, int64(7)
	crossRun(t, []homeCase{
		homeMk("980/Plain1", "Plain980", &i.Plain980{Id: 1, Value: i.Plain980Value{Present: i.Plain980ValuePrBOOLEAN, BOOLEAN: &yes}}, i.DecodePlain980, i.DecodeUPERPlain980),
		homeMk("980/Plain2", "Plain980", &i.Plain980{Id: 2, Value: i.Plain980Value{Present: i.Plain980ValuePrINTEGER, INTEGER: &seven}}, i.DecodePlain980, i.DecodeUPERPlain980),
		homeMk("980/Key1", "Key980", &i.Key980{K: i.Key980K{A: 1}, Value: i.Key980Value{Present: i.Key980ValuePrBOOLEAN, BOOLEAN: &yes}}, i.DecodeKey980, i.DecodeUPERKey980),
		homeMk("980/Key2", "Key980", &i.Key980{K: i.Key980K{A: 2}, Value: i.Key980Value{Present: i.Key980ValuePrINTEGER, INTEGER: &seven}}, i.DecodeKey980, i.DecodeUPERKey980),
	})
}

// A key of a field of another class with the type written in that class
// (row 469): ENUMERATED with values, INTEGER with named numbers.
func TestInlineKeys(t *testing.T) {
	yes, seven := true, int64(7)
	oct := []byte{1, 2}
	crossRun(t, []homeCase{
		homeMk("981/Int-bb", "Int981", &k.Int981{Id: 2, Value: k.Int981Value{Present: k.Int981ValuePrBOOLEAN, BOOLEAN: &yes}}, k.DecodeInt981, k.DecodeUPERInt981),
		homeMk("981/Int-aa", "Int981", &k.Int981{Id: 1, Value: k.Int981Value{Present: k.Int981ValuePrINTEGER, INTEGER: &seven}}, k.DecodeInt981, k.DecodeUPERInt981),
		homeMk("981/Enm-blue", "Enm981", &k.Enm981{Id: 1, Value: k.Enm981Value{Present: k.Enm981ValuePrBOOLEAN, BOOLEAN: &yes}}, k.DecodeEnm981, k.DecodeUPEREnm981),
		homeMk("981/Enm-green", "Enm981", &k.Enm981{Id: 2, Value: k.Enm981Value{Present: k.Enm981ValuePrINTEGER, INTEGER: &seven}}, k.DecodeEnm981, k.DecodeUPEREnm981),
		homeMk("981/Enm-red", "Enm981", &k.Enm981{Id: 0, Value: k.Enm981Value{Present: k.Enm981ValuePrOCTETSTRING, OCTETSTRING: &oct}}, k.DecodeEnm981, k.DecodeUPEREnm981),
		homeMk("981/Chn", "Chn981", &k.Chn981{Id: 2, Value: k.Chn981Value{Present: k.Chn981ValuePrBOOLEAN, BOOLEAN: &yes}}, k.DecodeChn981, k.DecodeUPERChn981),
		homeMk("981/Dir-two", "Dir981", &k.Dir981{Id: 1, Value: k.Dir981Value{Present: k.Dir981ValuePrBOOLEAN, BOOLEAN: &yes}}, k.DecodeDir981, k.DecodeUPERDir981),
		homeMk("981/Dir-one", "Dir981", &k.Dir981{Id: 0, Value: k.Dir981Value{Present: k.Dir981ValuePrINTEGER, INTEGER: &seven}}, k.DecodeDir981, k.DecodeUPERDir981),
	})
	// the constructors take the enumerand of the object as the key
	if c := k.NewEnm981Id1(true); c.Id != 1 || c.Value.Present != k.Enm981ValuePrBOOLEAN {
		t.Errorf("NewEnm981Id1: %+v", c)
	}
	if c := k.NewInt981Id2(true); c.Id != 2 || c.Value.Present != k.Int981ValuePrBOOLEAN {
		t.Errorf("NewInt981Id2: %+v", c)
	}
}

// Instances of one template with different actuals in one object set (row 470).
func TestTemplateInstances(t *testing.T) {
	yes := true
	// the constructors take the instance of the object of the id
	if c := p.NewTop982Id2(p.Pair982P1{P: 1, Q: 2}); c.Id != 2 || c.Value.Present != p.Top982ValuePrPair9822 {
		t.Errorf("NewTop982Id2: %+v", c)
	}
	if c := p.NewTop982Id8(p.Pair982P4{}); c.Id != 8 || c.Value.Present != p.Top982ValuePrPair9825 {
		t.Errorf("NewTop982Id8: %+v", c)
	}
	crossRun(t, []homeCase{
		homeMk("982/Top1", "Top982", &p.Top982{Id: 1, Value: p.Top982Value{Present: p.Top982ValuePrPair982, Pair982: &p.Pair982P0{P: true, Q: false}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top2", "Top982", &p.Top982{Id: 2, Value: p.Top982Value{Present: p.Top982ValuePrPair9822, Pair9822: &p.Pair982P1{P: 3, Q: -4}}}, p.DecodeTop982, p.DecodeUPERTop982),
		// the same instance as id 1: one alternative
		homeMk("982/Top3", "Top982", &p.Top982{Id: 3, Value: p.Top982Value{Present: p.Top982ValuePrPair982, Pair982: &p.Pair982P0{P: false, Q: true}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top4", "Top982", &p.Top982{Id: 4, Value: p.Top982Value{Present: p.Top982ValuePrPair9823, Pair9823: &p.Pair982P2{P: []byte{1}, Q: []byte{2, 3}}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top5", "Top982", &p.Top982{Id: 5, Value: p.Top982Value{Present: p.Top982ValuePrWrap982, Wrap982: &p.Wrap982P0{W: p.Pair982P0{P: yes, Q: yes}}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top6", "Top982", &p.Top982{Id: 6, Value: p.Top982Value{Present: p.Top982ValuePrWrap9822, Wrap9822: &p.Wrap982P1{W: p.Pair982P1{P: 1, Q: 2}}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top7", "Top982", &p.Top982{Id: 7, Value: p.Top982Value{Present: p.Top982ValuePrPair9824, Pair9824: &p.Pair982P3{P: p.Pair982P0{P: yes}, Q: p.Pair982P0{Q: yes}}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/Top8", "Top982", &p.Top982{Id: 8, Value: p.Top982Value{Present: p.Top982ValuePrPair9825, Pair9825: &p.Pair982P4{P: p.Pair982P1{P: 5, Q: 6}, Q: p.Pair982P1{P: 7, Q: 8}}}}, p.DecodeTop982, p.DecodeUPERTop982),
		homeMk("982/BothA1", "Both982", &p.Both982{Present: p.Both982PrA, A: &p.Both982A{Id: 1, Value: p.Both982AValue{Present: p.Both982AValuePrPair982, Pair982: &p.Pair982P1{P: 9, Q: 10}}}}, p.DecodeBoth982, p.DecodeUPERBoth982),
		homeMk("982/BothA2", "Both982", &p.Both982{Present: p.Both982PrA, A: &p.Both982A{Id: 2, Value: p.Both982AValue{Present: p.Both982AValuePrPair9822, Pair9822: &p.Pair982P0{P: yes}}}}, p.DecodeBoth982, p.DecodeUPERBoth982),
		homeMk("982/BothB", "Both982", &p.Both982{Present: p.Both982PrB, B: &p.Both982B{Id: 1, Value: p.Both982BValue{Present: p.Both982BValuePrPair982, Pair982: &p.Pair982P5{P: 1.5, Q: 2.5}}}}, p.DecodeBoth982, p.DecodeUPERBoth982),
	})
}

// Lists nested deeper than four levels with no open type below them (row 473).
func TestDeepLists(t *testing.T) {
	a_5 := d.L5983LMemberMemberMemberMemberMember{A: 3}
	a_4 := d.L5983LMemberMemberMemberMember{a_5}
	a_3 := d.L5983LMemberMemberMember{a_4}
	a_2 := d.L5983LMemberMember{a_3}
	a_1 := d.L5983LMember{a_2}
	a_0 := d.L5983L{a_1}
	l5 := d.L5983{L: a_0}
	b_11 := d.L12983LMemberMemberMemberMemberMemberMemberMemberMemberMemberMemberMember{1, 2, 3}
	b_10 := d.L12983LMemberMemberMemberMemberMemberMemberMemberMemberMemberMember{b_11}
	b_9 := d.L12983LMemberMemberMemberMemberMemberMemberMemberMemberMember{b_10}
	b_8 := d.L12983LMemberMemberMemberMemberMemberMemberMemberMember{b_9}
	b_7 := d.L12983LMemberMemberMemberMemberMemberMemberMember{b_8}
	b_6 := d.L12983LMemberMemberMemberMemberMemberMember{b_7}
	b_5 := d.L12983LMemberMemberMemberMemberMember{b_6}
	b_4 := d.L12983LMemberMemberMemberMember{b_5}
	b_3 := d.L12983LMemberMemberMember{b_4}
	b_2 := d.L12983LMemberMember{b_3}
	b_1 := d.L12983LMember{b_2}
	b_0 := d.L12983L{b_1}
	l12 := d.L12983{L: b_0}
	c_5 := d.S6983LMemberMemberMemberMemberMember{false, true}
	c_4 := d.S6983LMemberMemberMemberMember{c_5}
	c_3 := d.S6983LMemberMemberMember{c_4}
	c_2 := d.S6983LMemberMember{c_3}
	c_1 := d.S6983LMember{c_2}
	c_0 := d.S6983L{c_1}
	s6 := d.S6983{L: c_0}
	crossRun(t, []homeCase{
		homeMk("983/L5", "L5-983", &l5, d.DecodeL5983, d.DecodeUPERL5983),
		homeMk("983/L12", "L12-983", &l12, d.DecodeL12983, d.DecodeUPERL12983),
		homeMk("983/S6", "S6-983", &s6, d.DecodeS6983, d.DecodeUPERS6983),
	})
}

// An omitted fixed-type value field with a DEFAULT has the default as its
// value (row 471): the table constraint admits it and refuses other values.
func TestDefaultFieldTable(t *testing.T) {
	good := func(i int64) df.T984 {
		return df.T984{I: i, R: 4, E: 1, C: df.Col984Green, B: true, S: "hi",
			O: []uint64{1, 2, 3}, Re: 1.5, Q: df.T984Q{A: 5}, N: df.Seq984{A: 6}}
	}
	for _, i := range []int64{4, 7} {
		v := good(i)
		b, err := v.Encode()
		if err != nil {
			t.Fatalf("i=%d: encode: %v", i, err)
		}
		got, err := df.DecodeT984(b)
		if err != nil || !reflect.DeepEqual(*got, v) {
			t.Errorf("i=%d: decoded %+v, %v", i, got, err)
		}
	}
	v := good(5)
	if _, err := v.Encode(); err == nil {
		t.Errorf("i=5 is no value of the object set: encode succeeded")
	}
}

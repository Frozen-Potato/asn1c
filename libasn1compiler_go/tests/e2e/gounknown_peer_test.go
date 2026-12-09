package e2e

import (
	"bytes"
	"testing"

	gu "asn1cgo.test/go/gounknown"
)

// The test vectors of gounknown_test.go, encoded by the newer version of
// the module (tests/e2e/gounknown-peer.asn, compiled without
// -fopen-type-unknown): copied into that generated module by
// tests/run-e2e.sh together with gounknown_vectors_test.go.
func guPeerValues() map[string]func() ([]byte, []byte, []byte, error) {
	enc := func(a, u, j func() ([]byte, error)) func() ([]byte, []byte, []byte, error) {
		return func() ([]byte, []byte, []byte, error) {
			ab, err := a()
			if err != nil {
				return nil, nil, nil, err
			}
			ub, err := u()
			if err != nil {
				return nil, nil, nil, err
			}
			jb, err := j()
			return ab, ub, jb, err
		}
	}
	yes := true
	same := &gu.UGSame{A: true, Ext1: &gu.UGSameExt1{Gid: 4, Gprio: gu.UPrioNotify,
		Value: gu.UGSameExt1Value{Present: gu.UGSameExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
	root := &gu.UGRoot{Rid: 4, Ext1: &gu.UGRootExt1{
		Value: gu.UGRootExt1Value{Present: gu.UGRootExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
	back := &gu.UGBack{Value: gu.UGBackValue{Present: gu.UGBackValuePrBOOLEAN, BOOLEAN: &yes},
		Ext1: &gu.UGBackExt1{Bid: 4}}
	iseq := &gu.UISeq{A: true, Inner: gu.NewUISeqInnerId4(true)}
	dot := &gu.UDot{A: true, N: gu.UDotN{Did: 4},
		Value: gu.UDotValue{Present: gu.UDotValuePrBOOLEAN, BOOLEAN: &yes}}
	no := false
	list := &gu.UList{Lid: 4, Lvals: gu.UListLvals{
		{Present: gu.UListLvalsMemberPrBOOLEAN, BOOLEAN: &yes},
		{Present: gu.UListLvalsMemberPrBOOLEAN, BOOLEAN: &no}}}
	choice := &gu.UChoice{Cid: 4, Cval: gu.UChoiceCval{Present: gu.UChoiceCvalPrV,
		V: &gu.UChoiceCvalV{Present: gu.UChoiceCvalVPrBOOLEAN, BOOLEAN: &yes}}}
	return map[string]func() ([]byte, []byte, []byte, error){
		"choice": enc(choice.Encode, choice.EncodeUPER, choice.EncodeJER),
		"list": enc(list.Encode, list.EncodeUPER, list.EncodeJER),
		"same": enc(same.Encode, same.EncodeUPER, same.EncodeJER),
		"root": enc(root.Encode, root.EncodeUPER, root.EncodeJER),
		"back": enc(back.Encode, back.EncodeUPER, back.EncodeJER),
		"iseq": enc(iseq.Encode, iseq.EncodeUPER, iseq.EncodeJER),
		"dot":  enc(dot.Encode, dot.EncodeUPER, dot.EncodeJER),
	}
}

func TestGroupOpenUnknownPeerVectors(t *testing.T) {
	for name, f := range guPeerValues() {
		a, u, j, err := f()
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		v, ok := guVectors[name]
		if !ok {
			t.Errorf("%s: no vector; APER %x UPER %x JER %s", name, a, u, j)
			continue
		}
		if !bytes.Equal(a, v.aper) || !bytes.Equal(u, v.uper) || !bytes.Equal(j, v.jer) {
			t.Errorf("%s: encodes as APER %x UPER %x JER %s", name, a, u, j)
		}
	}
}

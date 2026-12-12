package e2e

import (
	"testing"

	ci "asn1cgo.test/go/classinl"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// A member typed by a class field whose type is a constructed type written
// in the class (tests/e2e/classinl.asn, KNOWN-ISSUES row 267): the member is
// that type written inline, alone and as the id of a table. Every value is
// encoded by Go, decoded back by Go and re-encoded bit-exact by the C
// converter (pmCheck); an id of no row and a value of another row than the
// id's are refused as for a named id.
var (
	citr, cifa, cin7, cihi = true, false, int64(7), "hi"
	ciOne, ciAb            = int64(1), "ab"
)

func TestClassInlSeq(t *testing.T) {
	bv := ci.XciSeqValue{Present: ci.XciSeqValuePrBOOLEAN, BOOLEAN: &citr}
	iv := ci.XciSeqValue{Present: ci.XciSeqValuePrINTEGER09, INTEGER09: &cin7}
	sv := ci.XciSeqValue{Present: ci.XciSeqValuePrUTF8String, UTF8String: &cihi}
	pmCheck(t, "row 0", &ci.XciSeq{Id: ci.XciSeqId{A: 1, B: true}, Value: bv}, nil, ci.DecodeXciSeq, "XciSeq")
	pmCheck(t, "row 1", &ci.XciSeq{Id: ci.XciSeqId{A: 2, B: false}, Value: iv}, nil, ci.DecodeXciSeq, "XciSeq")
	pmCheck(t, "row 2", &ci.XciSeq{Id: ci.XciSeqId{A: 3, B: true}, Value: sv}, nil, ci.DecodeXciSeq, "XciSeq")
	_, err := (&ci.XciSeq{Id: ci.XciSeqId{A: 4, B: true}, Value: bv}).Encode()
	wantErr(t, "unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciSeq{Id: ci.XciSeqId{A: 1, B: false}, Value: bv}).Encode()
	wantErr(t, "unknown id, b differs", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciSeq{Id: ci.XciSeqId{A: 1, B: true}, Value: iv}).Encode()
	wantErr(t, "mismatch", err, rt.ErrIOCMismatch)
	_, err = (&ci.XciSeq{Id: ci.XciSeqId{A: 1, B: true}}).Encode()
	wantErr(t, "no alternative", err, rt.ErrChoiceNothing)
	// the id of the wire that is in no row is refused by the C decoder
	b, err := (&ci.XciSeq{Id: ci.XciSeqId{A: 1, B: true}, Value: bv}).Encode()
	if err != nil {
		t.Fatal(err)
	}
	b[0] ^= 0x60
	if _, err = ci.DecodeXciSeq(b); err == nil {
		t.Errorf("decode of an id of no row: no error")
	}
	// an extensible object set
	xb := ci.XciSeqxValue{Present: ci.XciSeqxValuePrBOOLEAN, BOOLEAN: &cifa}
	pmCheck(t, "x row 0", &ci.XciSeqx{Id: ci.XciSeqxId{A: 1, B: true}, Value: xb}, nil, ci.DecodeXciSeqx, "XciSeqx")
	// OPTIONAL open type: present and absent
	pmCheck(t, "opt present", &ci.XciSeqOpt{Id: ci.XciSeqOptId{A: 3, B: true}, Value: &ci.XciSeqOptValue{Present: ci.XciSeqOptValuePrUTF8String, UTF8String: &cihi}}, nil, ci.DecodeXciSeqOpt, "XciSeqOpt")
	pmCheck(t, "opt absent", &ci.XciSeqOpt{Id: ci.XciSeqOptId{A: 2, B: false}}, nil, ci.DecodeXciSeqOpt, "XciSeqOpt")
	_, err = (&ci.XciSeqOpt{Id: ci.XciSeqOptId{A: 9, B: false}}).Encode()
	wantErr(t, "opt absent, unknown id", err, rt.ErrIOCUnknown)
	pmCheck(t, "set", &ci.XciSet{Id: ci.XciSetId{A: 2, B: false}, Value: ci.XciSetValue{Present: ci.XciSetValuePrINTEGER09, INTEGER09: &cin7}}, nil, ci.DecodeXciSet, "XciSet")
	_, err = (&ci.XciSet{Id: ci.XciSetId{A: 2, B: true}, Value: ci.XciSetValue{Present: ci.XciSetValuePrINTEGER09, INTEGER09: &cin7}}).Encode()
	wantErr(t, "set unknown id", err, rt.ErrIOCUnknown)
	balanced(t, "classinl-seq")
}

func TestClassInlFree(t *testing.T) {
	// no table: the member is the inline type
	pmCheck(t, "free", &ci.XciFree{X: ci.XciFreeX{A: 5, B: true}, Y: true}, nil, ci.DecodeXciFree, "XciFree")
	pmCheck(t, "free opt present", &ci.XciFreeOpt{X: &ci.XciFreeOptX{A: 9, B: false}, Y: true}, nil, ci.DecodeXciFreeOpt, "XciFreeOpt")
	pmCheck(t, "free opt absent", &ci.XciFreeOpt{Y: false}, nil, ci.DecodeXciFreeOpt, "XciFreeOpt")
	pmCheck(t, "free set", &ci.XciFreeSet{Y: true, X: ci.XciFreeSetX{A: 0, B: true}}, nil, ci.DecodeXciFreeSet, "XciFreeSet")
	_, err := (&ci.XciFree{X: ci.XciFreeX{A: 10}}).Encode()
	wantErr(t, "free constraint", err, rt.ErrConstraint)
	balanced(t, "classinl-free")
}

func TestClassInlKinds(t *testing.T) {
	bv := ci.XciSeqTValue{Present: ci.XciSeqTValuePrBOOLEAN, BOOLEAN: &citr}
	iv := ci.XciSeqTValue{Present: ci.XciSeqTValuePrINTEGER09, INTEGER09: &cin7}
	pmCheck(t, "T row 0", &ci.XciSeqT{Id: ci.XciSeqTId{X: 1, Y: true}, Value: bv}, nil, ci.DecodeXciSeqT, "XciSeqT")
	pmCheck(t, "T row 1", &ci.XciSeqT{Id: ci.XciSeqTId{X: 2, Y: false}, Value: iv}, nil, ci.DecodeXciSeqT, "XciSeqT")
	_, err := (&ci.XciSeqT{Id: ci.XciSeqTId{X: 2, Y: true}, Value: iv}).Encode()
	wantErr(t, "T unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciSeqT{Id: ci.XciSeqTId{X: 1, Y: true}, Value: iv}).Encode()
	wantErr(t, "T mismatch", err, rt.ErrIOCMismatch)

	cb := ci.XciSeqCValue{Present: ci.XciSeqCValuePrBOOLEAN, BOOLEAN: &citr}
	cv := ci.XciSeqCValue{Present: ci.XciSeqCValuePrINTEGER09, INTEGER09: &cin7}
	pmCheck(t, "C row 0", &ci.XciSeqC{Id: ci.XciSeqCId{Present: ci.XciSeqCIdPrN, N: &ciOne}, Value: cb}, nil, ci.DecodeXciSeqC, "XciSeqC")
	pmCheck(t, "C row 1", &ci.XciSeqC{Id: ci.XciSeqCId{Present: ci.XciSeqCIdPrS, S: &ciAb}, Value: cv}, nil, ci.DecodeXciSeqC, "XciSeqC")
	n5 := int64(5)
	_, err = (&ci.XciSeqC{Id: ci.XciSeqCId{Present: ci.XciSeqCIdPrN, N: &n5}, Value: cb}).Encode()
	wantErr(t, "C unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciSeqC{Id: ci.XciSeqCId{Present: ci.XciSeqCIdPrN, N: &ciOne}, Value: cv}).Encode()
	wantErr(t, "C mismatch", err, rt.ErrIOCMismatch)

	lb := ci.XciSeqLValue{Present: ci.XciSeqLValuePrBOOLEAN, BOOLEAN: &citr}
	lv := ci.XciSeqLValue{Present: ci.XciSeqLValuePrINTEGER09, INTEGER09: &cin7}
	pmCheck(t, "L row 0", &ci.XciSeqL{Id: ci.XciSeqLId{1, 2}, Value: lb}, nil, ci.DecodeXciSeqL, "XciSeqL")
	pmCheck(t, "L row 1", &ci.XciSeqL{Id: nil, Value: lv}, nil, ci.DecodeXciSeqL, "XciSeqL")
	_, err = (&ci.XciSeqL{Id: ci.XciSeqLId{2, 1}, Value: lb}).Encode()
	wantErr(t, "L unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciSeqL{Id: ci.XciSeqLId{1, 2}, Value: lv}).Encode()
	wantErr(t, "L mismatch", err, rt.ErrIOCMismatch)

	nb := ci.XciSeqNValue{Present: ci.XciSeqNValuePrBOOLEAN, BOOLEAN: &citr}
	nv := ci.XciSeqNValue{Present: ci.XciSeqNValuePrINTEGER09, INTEGER09: &cin7}
	pmCheck(t, "N row 0", &ci.XciSeqN{Id: ci.XciSeqNId{P: ci.XciSeqNIdP{A: 1}, C: ci.XciSeqNIdC{Present: ci.XciSeqNIdCPrN}}, Value: nb}, nil, ci.DecodeXciSeqN, "XciSeqN")
	pmCheck(t, "N row 1", &ci.XciSeqN{Id: ci.XciSeqNId{P: ci.XciSeqNIdP{A: 2}, C: ci.XciSeqNIdC{Present: ci.XciSeqNIdCPrB, B: &citr}}, Value: nv}, nil, ci.DecodeXciSeqN, "XciSeqN")
	_, err = (&ci.XciSeqN{Id: ci.XciSeqNId{P: ci.XciSeqNIdP{A: 1}, C: ci.XciSeqNIdC{Present: ci.XciSeqNIdCPrB, B: &citr}}, Value: nb}).Encode()
	wantErr(t, "N unknown id", err, rt.ErrIOCUnknown)
	balanced(t, "classinl-kinds")
}

func TestClassInlShapes(t *testing.T) {
	iv := ci.XciOuterInnValue{Present: ci.XciOuterInnValuePrINTEGER09, INTEGER09: &cin7}
	pmCheck(t, "outer", &ci.XciOuter{Inn: ci.XciOuterInn{Id: ci.XciOuterInnId{A: 2, B: false}, Value: iv}, Z: true}, nil, ci.DecodeXciOuter, "XciOuter")
	_, err := (&ci.XciOuter{Inn: ci.XciOuterInn{Id: ci.XciOuterInnId{A: 2, B: true}, Value: iv}}).Encode()
	wantErr(t, "outer unknown id", err, rt.ErrIOCUnknown)
	pmCheck(t, "choice x", &ci.XciCh{Present: ci.XciChPrX, X: &ci.XciChX{A: 4, B: true}}, nil, ci.DecodeXciCh, "XciCh")
	pmCheck(t, "choice y", &ci.XciCh{Present: ci.XciChPrY, Y: &citr}, nil, ci.DecodeXciCh, "XciCh")
	pmCheck(t, "choice id", &ci.XciCh2{Present: ci.XciCh2PrId, Id: &ci.XciCh2Id{A: 1, B: true}}, nil, ci.DecodeXciCh2, "XciCh2")
	pmCheck(t, "sof", &ci.XciSof{{X: ci.XciSofMemberX{A: 1, B: true}, Y: true}, {X: ci.XciSofMemberX{A: 8, B: false}}}, nil, ci.DecodeXciSof, "XciSof")
	pmCheck(t, "instance", &ci.XciIns{X: ci.XciPmP0X{A: 6, B: true}, Y: 5}, nil, ci.DecodeXciIns, "XciIns")
	balanced(t, "classinl-shapes")
}

func TestClassInlElements(t *testing.T) {
	bv := ci.XciL3Member{Id: ci.XciL3MemberId{A: 1, B: true}, Value: ci.XciL3MemberValue{Present: ci.XciL3MemberValuePrBOOLEAN, BOOLEAN: &citr}}
	iv := ci.XciL3Member{Id: ci.XciL3MemberId{A: 2, B: false}, Value: ci.XciL3MemberValue{Present: ci.XciL3MemberValuePrINTEGER09, INTEGER09: &cin7}}
	pmCheck(t, "seqof", &ci.XciL3{bv, iv}, nil, ci.DecodeXciL3, "XciL3")
	bad := ci.XciL3Member{Id: ci.XciL3MemberId{A: 2, B: true}, Value: iv.Value}
	_, err := (&ci.XciL3{bv, bad}).Encode()
	wantErr(t, "seqof unknown id", err, rt.ErrIOCUnknown)
	_, err = (&ci.XciL3{bv, {Id: iv.Id, Value: bv.Value}}).Encode()
	wantErr(t, "seqof mismatch", err, rt.ErrIOCMismatch)
	mv := ci.XciM3Member{Id: ci.XciM3MemberId{A: 2, B: false}, Value: ci.XciM3MemberValue{Present: ci.XciM3MemberValuePrINTEGER09, INTEGER09: &cin7}}
	pmCheck(t, "setof", &ci.XciM3{mv}, nil, ci.DecodeXciM3, "XciM3")
	cv := ci.XciChLLMember{Id: ci.XciChLLMemberId{A: 2, B: false}, Value: ci.XciChLLMemberValue{Present: ci.XciChLLMemberValuePrINTEGER09, INTEGER09: &cin7}}
	l := ci.XciChLL{cv}
	pmCheck(t, "choice alt", &ci.XciChL{Present: ci.XciChLPrL, L: &l}, nil, ci.DecodeXciChL, "XciChL")
	sv := ci.XciSqLMember{Id: ci.XciSqLMemberId{A: 1, B: true}, Value: ci.XciSqLMemberValue{Present: ci.XciSqLMemberValuePrBOOLEAN, BOOLEAN: &citr}}
	pmCheck(t, "member seqof", &ci.XciSq{Z: true, L: ci.XciSqL{sv}}, nil, ci.DecodeXciSq, "XciSq")
	nm := ci.XciNnMemberMember{Id: ci.XciNnMemberMemberId{A: 1, B: true}, Value: ci.XciNnMemberMemberValue{Present: ci.XciNnMemberMemberValuePrBOOLEAN, BOOLEAN: &citr}}
	pmCheck(t, "seqof of seqof", &ci.XciNn{{nm}, {nm, nm}}, nil, ci.DecodeXciNn, "XciNn")
	balanced(t, "classinl-elements")
}

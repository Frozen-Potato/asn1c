// A value whose open type (or value field) is present while the id it refers
// to is absent does not satisfy the component relation constraint (X.682
// 10.18): the OPTIONAL id that is not present, the extension addition group
// with the id that is not present. The Go encoders refuse it (the same
// refusal as an id that does not select the value); a value without the
// open type, or with the id present, is encoded. The C converter does the
// same in the C check (tests-c-compiler check-256). See absentid.asn.
package e2e

import (
	"testing"

	ai "asn1cgo.test/go/absentid"
)

func abExpect(t *testing.T, what string, enc func() ([]byte, error), ok bool) {
	t.Helper()
	_, err := enc()
	if ok && err != nil {
		t.Errorf("%s: refused: %v", what, err)
	}
	if !ok && err == nil {
		t.Errorf("%s: encoded", what)
	}
}

func TestAbsentID(t *testing.T) {
	// Sq: the id is OPTIONAL and a value field stands for the open type
	{
		reject, ignore := ai.AiCritReject, ai.AiCritIgnore
		id1 := int64(1)
		abExpect(t, "SqFld empty", (&ai.SqFld{}).Encode, true)
		abExpect(t, "SqFld id 1 reject", (&ai.SqFld{Id: &id1, Crit: &reject}).Encode, true)
		abExpect(t, "SqFld id absent, crit present", (&ai.SqFld{Crit: &reject}).Encode, false)
		abExpect(t, "SqFld id 1 ignore (wrong)", (&ai.SqFld{Id: &id1, Crit: &ignore}).Encode, false)
	}
	// the id in an extension addition group, the open type in the root
	{
		yes := true
		v := ai.SqGId{Value: &ai.SqGIdValue{Present: ai.SqGIdValuePrBOOLEAN, BOOLEAN: &yes}}
		abExpect(t, "SqGId group absent", v.Encode, false)
		v.Ext1 = &ai.SqGIdExt1{Gid: 1}
		abExpect(t, "SqGId id 1", v.Encode, true)
		abExpect(t, "SqGId nothing", (&ai.SqGId{}).Encode, true)
	}
	// the id OPTIONAL in the root, the open type in a group
	{
		yes := true
		id1 := int64(1)
		v := ai.SqGVal{Ext1: &ai.SqGValExt1{Value: ai.SqGValExt1Value{Present: ai.SqGValExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "SqGVal id absent", v.Encode, false)
		v.Id = &id1
		abExpect(t, "SqGVal id 1", v.Encode, true)
		abExpect(t, "SqGVal group absent", (&ai.SqGVal{}).Encode, true)
	}
	// the id in one group, the open type in the next
	{
		yes := true
		v := ai.SqGTwo{Ext2: &ai.SqGTwoExt2{Value: ai.SqGTwoExt2Value{Present: ai.SqGTwoExt2ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "SqGTwo id group absent", v.Encode, false)
		v.Ext1 = &ai.SqGTwoExt1{Tid: 1}
		abExpect(t, "SqGTwo id 1", v.Encode, true)
		abExpect(t, "SqGTwo no group", (&ai.SqGTwo{}).Encode, true)
	}
	// the open type in a group, its id an OPTIONAL addition after it
	{
		yes := true
		id1 := int64(1)
		v := ai.SqGLater{Ext1: &ai.SqGLaterExt1{Value: ai.SqGLaterExt1Value{Present: ai.SqGLaterExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "SqGLater id absent", v.Encode, false)
		v.Lid = &id1
		abExpect(t, "SqGLater id 1", v.Encode, true)
		abExpect(t, "SqGLater no group", (&ai.SqGLater{}).Encode, true)
	}

	// St: the id is OPTIONAL and a value field stands for the open type
	{
		reject, ignore := ai.AiCritReject, ai.AiCritIgnore
		id1 := int64(1)
		abExpect(t, "StFld empty", (&ai.StFld{}).Encode, true)
		abExpect(t, "StFld id 1 reject", (&ai.StFld{Id: &id1, Crit: &reject}).Encode, true)
		abExpect(t, "StFld id absent, crit present", (&ai.StFld{Crit: &reject}).Encode, false)
		abExpect(t, "StFld id 1 ignore (wrong)", (&ai.StFld{Id: &id1, Crit: &ignore}).Encode, false)
	}
	// the id in an extension addition group, the open type in the root
	{
		yes := true
		v := ai.StGId{Value: &ai.StGIdValue{Present: ai.StGIdValuePrBOOLEAN, BOOLEAN: &yes}}
		abExpect(t, "StGId group absent", v.Encode, false)
		v.Ext1 = &ai.StGIdExt1{Gid: 1}
		abExpect(t, "StGId id 1", v.Encode, true)
		abExpect(t, "StGId nothing", (&ai.StGId{}).Encode, true)
	}
	// the id OPTIONAL in the root, the open type in a group
	{
		yes := true
		id1 := int64(1)
		v := ai.StGVal{Ext1: &ai.StGValExt1{Value: ai.StGValExt1Value{Present: ai.StGValExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "StGVal id absent", v.Encode, false)
		v.Id = &id1
		abExpect(t, "StGVal id 1", v.Encode, true)
		abExpect(t, "StGVal group absent", (&ai.StGVal{}).Encode, true)
	}
	// the id in one group, the open type in the next
	{
		yes := true
		v := ai.StGTwo{Ext2: &ai.StGTwoExt2{Value: ai.StGTwoExt2Value{Present: ai.StGTwoExt2ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "StGTwo id group absent", v.Encode, false)
		v.Ext1 = &ai.StGTwoExt1{Tid: 1}
		abExpect(t, "StGTwo id 1", v.Encode, true)
		abExpect(t, "StGTwo no group", (&ai.StGTwo{}).Encode, true)
	}
	// the open type in a group, its id an OPTIONAL addition after it
	{
		yes := true
		id1 := int64(1)
		v := ai.StGLater{Ext1: &ai.StGLaterExt1{Value: ai.StGLaterExt1Value{Present: ai.StGLaterExt1ValuePrBOOLEAN, BOOLEAN: &yes}}}
		abExpect(t, "StGLater id absent", v.Encode, false)
		v.Lid = &id1
		abExpect(t, "StGLater id 1", v.Encode, true)
		abExpect(t, "StGLater no group", (&ai.StGLater{}).Encode, true)
	}
	// the id behind an OPTIONAL member on a dotted path
	{
		yes := true
		v := ai.SqDotOpt{Value: &ai.SqDotOptValue{Present: ai.SqDotOptValuePrBOOLEAN, BOOLEAN: &yes}}
		abExpect(t, "SqDotOpt n absent", v.Encode, false)
		v.N = &ai.SqDotOptN{Id: 1}
		abExpect(t, "SqDotOpt n.id 1", v.Encode, true)
		abExpect(t, "SqDotOpt nothing", (&ai.SqDotOpt{}).Encode, true)
	}
	// the id in a CHOICE alternative that is not the chosen one
	{
		yes := true
		v := ai.SqChs{Value: &ai.SqChsValue{Present: ai.SqChsValuePrBOOLEAN, BOOLEAN: &yes}}
		v.Sel = ai.SqChsSel{Present: ai.SqChsSelPrY, Y: &yes}
		abExpect(t, "SqChs sel y, val present", v.Encode, false)
		abExpect(t, "SqChs sel y, val absent", (&ai.SqChs{Sel: v.Sel}).Encode, true)
		v.Sel = ai.SqChsSel{Present: ai.SqChsSelPrX, X: &ai.SqChsSelX{Id: 1}}
		abExpect(t, "SqChs sel x id 1", v.Encode, true)
	}
	// the id behind an OPTIONAL member on a dotted path
	{
		yes := true
		v := ai.StDotOpt{Value: &ai.StDotOptValue{Present: ai.StDotOptValuePrBOOLEAN, BOOLEAN: &yes}}
		abExpect(t, "StDotOpt n absent", v.Encode, false)
		v.N = &ai.StDotOptN{Id: 1}
		abExpect(t, "StDotOpt n.id 1", v.Encode, true)
		abExpect(t, "StDotOpt nothing", (&ai.StDotOpt{}).Encode, true)
	}
	// the id in a CHOICE alternative that is not the chosen one
	{
		yes := true
		v := ai.StChs{Value: &ai.StChsValue{Present: ai.StChsValuePrBOOLEAN, BOOLEAN: &yes}}
		v.Sel = ai.StChsSel{Present: ai.StChsSelPrY, Y: &yes}
		abExpect(t, "StChs sel y, val present", v.Encode, false)
		abExpect(t, "StChs sel y, val absent", (&ai.StChs{Sel: v.Sel}).Encode, true)
		v.Sel = ai.StChsSel{Present: ai.StChsSelPrX, X: &ai.StChsSelX{Id: 1}}
		abExpect(t, "StChs sel x id 1", v.Encode, true)
	}
}

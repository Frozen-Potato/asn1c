package e2e

import (
	"testing"

	m "asn1cgo.test/go/m1060"
)

// Row 486: table selectors with DEFAULT key / criticality in the extension root.
// Each kind round-trips against C with both the default value (omitted on the
// wire, PER presence bit 0) and another value (PER presence bit 1).
func Test1060DefaultSelector(t *testing.T) {
	// ENUMERATED id: default (q -> BOOLEAN true) and non-default (p -> INTEGER 42).
	pmCheck(t, "enum-default-q-bool",
		&m.Prm1060{Id: m.Color1060Q, Value: m.NewPrm1060Q(true).Value},
		nil, m.DecodePrm1060, "Prm1060")
	pmCheck(t, "enum-other-p-int",
		&m.Prm1060{Id: m.Color1060P, Value: m.NewPrm1060P(42).Value},
		nil, m.DecodePrm1060, "Prm1060")

	// INTEGER id (id_tptr branch): default (2 -> INTEGER 7) and non-default (1 -> BOOLEAN true).
	intVal := int64(7)
	boolVal := true
	pmCheck(t, "int-default-2-int",
		&m.Prm1060Int{Id: 2, Value: m.Prm1060IntValue{Present: m.Prm1060IntValuePrINTEGER, INTEGER: &intVal}},
		nil, m.DecodePrm1060Int, "Prm1060Int")
	pmCheck(t, "int-other-1-bool",
		&m.Prm1060Int{Id: 1, Value: m.Prm1060IntValue{Present: m.Prm1060IntValuePrBOOLEAN, BOOLEAN: &boolVal}},
		nil, m.DecodePrm1060Int, "Prm1060Int")

	// OBJECT IDENTIFIER id: default ({1 2 4} -> INTEGER 9) and non-default ({1 2 3} -> BOOLEAN false).
	intVal2 := int64(9)
	boolVal2 := false
	pmCheck(t, "oid-default-124-int",
		&m.Prm1060Oid{Id: []uint64{1, 2, 4}, Value: m.Prm1060OidValue{Present: m.Prm1060OidValuePrINTEGER, INTEGER: &intVal2}},
		nil, m.DecodePrm1060Oid, "Prm1060Oid")
	pmCheck(t, "oid-other-123-bool",
		&m.Prm1060Oid{Id: []uint64{1, 2, 3}, Value: m.Prm1060OidValue{Present: m.Prm1060OidValuePrBOOLEAN, BOOLEAN: &boolVal2}},
		nil, m.DecodePrm1060Oid, "Prm1060Oid")

	// DEFAULT id + DEFAULT criticality: both default (id=2, crit=reject) and both other (id=1, crit=ignore).
	pmCheck(t, "crit-both-default",
		&m.Prm1060Crit{Id: 2, Criticality: m.Crit1060Reject, Value: m.Prm1060CritValue{Present: m.Prm1060CritValuePrINTEGER, INTEGER: &intVal}},
		nil, m.DecodePrm1060Crit, "Prm1060Crit")
	pmCheck(t, "crit-both-other",
		&m.Prm1060Crit{Id: 1, Criticality: m.Crit1060Ignore, Value: m.Prm1060CritValue{Present: m.Prm1060CritValuePrBOOLEAN, BOOLEAN: &boolVal}},
		nil, m.DecodePrm1060Crit, "Prm1060Crit")

	// INTEGER id held in an INTEGER_t in C (unsigned 64-bit range).
	pmCheck(t, "u64-default-5-int",
		&m.Prm1060U64{Id: 5, Value: m.Prm1060U64Value{Present: m.Prm1060U64ValuePrINTEGER, INTEGER: &intVal}},
		nil, m.DecodePrm1060U64, "Prm1060U64")
	pmCheck(t, "u64-other-1-bool",
		&m.Prm1060U64{Id: 1, Value: m.Prm1060U64Value{Present: m.Prm1060U64ValuePrBOOLEAN, BOOLEAN: &boolVal}},
		nil, m.DecodePrm1060U64, "Prm1060U64")

	// Character string id.
	pmCheck(t, "str-default-b-int",
		&m.Prm1060Str{Id: "b", Value: m.Prm1060StrValue{Present: m.Prm1060StrValuePrINTEGER, INTEGER: &intVal}},
		nil, m.DecodePrm1060Str, "Prm1060Str")
	pmCheck(t, "str-other-a-bool",
		&m.Prm1060Str{Id: "a", Value: m.Prm1060StrValue{Present: m.Prm1060StrValuePrBOOLEAN, BOOLEAN: &boolVal}},
		nil, m.DecodePrm1060Str, "Prm1060Str")

	balanced(t, "1060-dflt-sel")
}

package e2e

import (
	"math"
	"testing"

	ri "asn1cgo.test/go/realid"
	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// Tables whose id has a REAL member (tests/e2e/realid.asn, KNOWN-ISSUES row
// 271): plus zero and minus zero are two values (X.680 21.3 NOTE), so each
// selects its own row, as in the C table.
func TestRealIdZero(t *testing.T) {
	nz := math.Copysign(0, -1)
	tr := true
	n3 := int64(3)
	null := func(p ri.RiTRValuePr) ri.RiTRValue { return ri.RiTRValue{Present: p} }

	// RiTR: { a 1, r 0 } is BOOLEAN, { a 1, r -0 } is NULL, { a 1, r 1.5 } INTEGER
	pmCheck(t, "TR +0", &ri.RiTR{Id: ri.RiRl{A: 1, R: 0}, Value: ri.RiTRValue{Present: ri.RiTRValuePrBOOLEAN, BOOLEAN: &tr}}, nil, ri.DecodeRiTR, "RiTR")
	b, err := (&ri.RiTR{Id: ri.RiRl{A: 1, R: nz}, Value: null(ri.RiTRValuePrNULL)}).Encode()
	if err != nil {
		t.Fatalf("TR -0 NULL: %v", err)
	}
	back, err := ri.DecodeRiTR(b)
	if err != nil || !math.Signbit(back.Id.R) || back.Value.Present != ri.RiTRValuePrNULL {
		t.Fatalf("TR -0 NULL: decoded %+v, %v", back, err)
	}
	pmCheck(t, "TR 1.5", &ri.RiTR{Id: ri.RiRl{A: 1, R: 1.5}, Value: ri.RiTRValue{Present: ri.RiTRValuePrINTEGER09, INTEGER09: &n3}}, nil, ri.DecodeRiTR, "RiTR")
	_, err = (&ri.RiTR{Id: ri.RiRl{A: 1, R: nz}, Value: ri.RiTRValue{Present: ri.RiTRValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "TR -0 with the +0 row's type", err, rt.ErrIOCMismatch)
	_, err = (&ri.RiTR{Id: ri.RiRl{A: 1, R: 0}, Value: null(ri.RiTRValuePrNULL)}).Encode()
	wantErr(t, "TR +0 with the -0 row's type", err, rt.ErrIOCMismatch)

	// RiTC: a CHOICE id
	zero := 0.0
	mzero := nz
	cb, err := (&ri.RiTC{Id: ri.RiRc{Present: ri.RiRcPrR, R: &mzero}, Value: ri.RiTCValue{Present: ri.RiTCValuePrNULL}}).Encode()
	if err != nil {
		t.Fatalf("TC -0 NULL: %v", err)
	}
	cback, err := ri.DecodeRiTC(cb)
	if err != nil || cback.Id.R == nil || !math.Signbit(*cback.Id.R) {
		t.Fatalf("TC -0: decoded %+v, %v", cback, err)
	}
	pmCheck(t, "TC +0", &ri.RiTC{Id: ri.RiRc{Present: ri.RiRcPrR, R: &zero}, Value: ri.RiTCValue{Present: ri.RiTCValuePrBOOLEAN, BOOLEAN: &tr}}, nil, ri.DecodeRiTC, "RiTC")
	_, err = (&ri.RiTC{Id: ri.RiRc{Present: ri.RiRcPrR, R: &mzero}, Value: ri.RiTCValue{Present: ri.RiTCValuePrBOOLEAN, BOOLEAN: &tr}}).Encode()
	wantErr(t, "TC -0 with the +0 row's type", err, rt.ErrIOCMismatch)

	// RiTS: a SEQUENCE OF id; { 0, -0 } is the third row
	_, err = (&ri.RiTS{Id: ri.RiRs{nz, 2}, Value: ri.RiTSValue{Present: ri.RiTSValuePrNULL}}).Encode()
	if err != nil {
		t.Fatalf("TS { -0, 2 } NULL: %v", err)
	}
	_, err = (&ri.RiTS{Id: ri.RiRs{0, 2}, Value: ri.RiTSValue{Present: ri.RiTSValuePrNULL}}).Encode()
	wantErr(t, "TS { 0, 2 } with the { -0, 2 } row's type", err, rt.ErrIOCMismatch)
	_, err = (&ri.RiTS{Id: ri.RiRs{0, nz}, Value: ri.RiTSValue{Present: ri.RiTSValuePrINTEGER09, INTEGER09: &n3}}).Encode()
	if err != nil {
		t.Fatalf("TS { 0, -0 } INTEGER: %v", err)
	}
	_, err = (&ri.RiTS{Id: ri.RiRs{nz, nz}, Value: ri.RiTSValue{Present: ri.RiTSValuePrNULL}}).Encode()
	wantErr(t, "TS { -0, -0 } is no row", err, rt.ErrIOCUnknown)
	balanced(t, "realid")
}

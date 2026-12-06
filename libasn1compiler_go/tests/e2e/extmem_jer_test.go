// JER of the members besides the id, the criticality and the open type
// (tests/e2e/extmem.asn); copied by tests/run-e2e.sh for its -gen-JER run.
package e2e

import (
	"reflect"
	"testing"

	xm "asn1cgo.test/go/extmem"
)

func TestJERExtMem(t *testing.T) {
	inner := xm.XInner{A: 200, B: true}
	after := xm.NewXAfterId2(7)
	after.Flag, after.Num, after.Blob, after.Inner = true, 998, []byte{0x0a, 0x02}, inner
	opt := xm.NewXOptId2(7)
	opt.Opt, opt.Optin, opt.Dflt, opt.Flag = i64(77), &inner, 6, true
	optAbsent := xm.NewXOptId2(7)
	optAbsent.Flag = true
	set := xm.NewXSetId3("hi")
	set.Flag, set.Num, set.Opt = true, 513, &[]byte{0xde, 0xad}
	ov := xm.NewXOptValId2(7)
	ov.Flag, ov.Inner = true, inner
	ova := xm.XOptVal{Flag: true, Xid: 3, Xprio: xm.XPrioNotify, Inner: inner, Opt: i64(30)}

	check := func(name string, enc func() ([]byte, error), want string, dec func([]byte) (any, error), v any) {
		t.Helper()
		got, err := enc()
		if err != nil {
			t.Fatalf("%s: EncodeJER: %v", name, err)
		}
		if string(got) != want {
			t.Fatalf("%s: EncodeJER = %s, want %s", name, got, want)
		}
		back, err := dec(got)
		if err != nil {
			t.Fatalf("%s: DecodeJER(%s): %v", name, got, err)
		}
		if !reflect.DeepEqual(back, v) {
			t.Fatalf("%s: DecodeJER = %+v, want %+v", name, back, v)
		}
	}
	check("after", after.EncodeJER,
		`{"xid":2,"xprio":"ignore","xval":7,"flag":true,"num":998,"blob":"0A02","inner":{"a":200,"b":true}}`,
		func(b []byte) (any, error) { return xm.DecodeJERXAfter(b) }, &after)
	check("opt", opt.EncodeJER,
		`{"xid":2,"xprio":"ignore","xval":7,"opt":77,"optin":{"a":200,"b":true},"dflt":6,"flag":true}`,
		func(b []byte) (any, error) { return xm.DecodeJERXOpt(b) }, &opt)
	check("opt-absent", optAbsent.EncodeJER,
		`{"xid":2,"xprio":"ignore","xval":7,"flag":true}`,
		func(b []byte) (any, error) { return xm.DecodeJERXOpt(b) }, &optAbsent)
	check("set", set.EncodeJER,
		`{"flag":true,"xid":3,"xprio":"notify","xval":"hi","num":513,"opt":"DEAD"}`,
		func(b []byte) (any, error) { return xm.DecodeJERXSet(b) }, &set)
	check("optval", ov.EncodeJER,
		`{"flag":true,"xid":2,"xprio":"ignore","xval":7,"inner":{"a":200,"b":true}}`,
		func(b []byte) (any, error) { return xm.DecodeJERXOptVal(b) }, &ov)
	check("optval-absent", ova.EncodeJER,
		`{"flag":true,"xid":3,"xprio":"notify","inner":{"a":200,"b":true},"opt":30}`,
		func(b []byte) (any, error) { return xm.DecodeJERXOptVal(b) }, &ova)
}

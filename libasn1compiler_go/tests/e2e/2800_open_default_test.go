package e2e

import (
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"strings"
	"testing"

	dm "asn1cgo.test/go/moduleopendefault"
	od "asn1cgo.test/go/moduleopentypedefault"
)

// A DEFAULT of an open type (X.680 25.12, X.681 14.8). nil and the DEFAULT
// are the same value where the identifier selects its type: a decoder fills it
// in there and canonical PER leaves it out (X.691 19.5).

// odMember finds the open type member: the field Value, in v or in a struct
// of v.
func odMember(v reflect.Value) (reflect.Value, bool) {
	if v.Kind() == reflect.Pointer {
		if v.IsNil() {
			return v, false
		}
		v = v.Elem()
	}
	if v.Kind() != reflect.Struct {
		return v, false
	}
	if f := v.FieldByName("Value"); f.IsValid() {
		return f, true
	}
	for i := 0; i < v.NumField(); i++ {
		if f, ok := odMember(v.Field(i)); ok {
			return f, true
		}
	}
	return v, false
}

type odVec struct {
	present         bool
	uper, aper, jer string // as the C codec writes them (check-2790)
}

func odCheck[T any](t *testing.T, name string, vecs []odVec,
	aperEnc, uperEnc, jerEnc func(*T) ([]byte, error),
	aperDec, uperDec, jerDec func([]byte) (*T, error)) {
	t.Helper()
	same := func(what string, v *T, x odVec) {
		t.Helper()
		for _, c := range []struct {
			syntax, want string
			enc          func(*T) ([]byte, error)
		}{{"aper", x.aper, aperEnc}, {"uper", x.uper, uperEnc}, {"jer", x.jer, jerEnc}} {
			got, err := c.enc(v)
			s := string(got)
			if c.syntax != "jer" {
				s = hex.EncodeToString(got)
			}
			if err != nil || s != c.want {
				t.Errorf("%s %s, %s, %s: got %s err=%v, want %s", name, x.jer, what, c.syntax, s, err, c.want)
			}
		}
	}
	for _, x := range vecs {
		a, _ := hex.DecodeString(x.aper)
		u, _ := hex.DecodeString(x.uper)
		for _, c := range []struct {
			syntax string
			in     []byte
			dec    func([]byte) (*T, error)
		}{{"aper", a, aperDec}, {"uper", u, uperDec}, {"jer", []byte(x.jer), jerDec}} {
			v, err := c.dec(c.in)
			if err != nil {
				t.Errorf("%s %s, %s: decode: %v", name, x.jer, c.syntax, err)
				continue
			}
			m, ok := odMember(reflect.ValueOf(v))
			if got := ok && !m.IsNil(); got != x.present {
				t.Errorf("%s %s, %s: member present %v", name, x.jer, c.syntax, got)
			}
			same("as decoded", v, x)
			// left out of JER with the member there: it is the DEFAULT
			if x.present && !strings.Contains(x.jer, `"a"`) {
				m.SetZero()
				same("member nil", v, x)
			}
		}
	}
}

// (id 9 is left out: without -fopen-type-unknown Go refuses an identifier which
// the object set does not have, as for an OPTIONAL member.)
func TestOpenDefaultVectors(t *testing.T) {
	// T
	odCheck(t, "T", []odVec{
		{true, "008080", "000101", `{"id":1}`},
		{true, "008080", "000101", `{"id":1}`},
		{true, "808080e000", "80010101c0", `{"id":1,"a":6}`},
		{false, "008100", "000102", `{"id":2}`},
		{true, "8081009000", "8001020120", `{"id":2,"a":12}`},
		{true, "008180", "000103", `{"id":3}`},
		{true, "808181008300", "800103020106", `{"id":3,"a":6}`},
		{false, "008200", "000104", `{"id":4}`},
		{true, "808200c000", "8001040180", `{"id":4,"a":true}`},
		{false, "008280", "000105", `{"id":5}`},
	}, (*od.T).Encode, (*od.T).EncodeUPER, (*od.T).EncodeJER,
		od.DecodeT, od.DecodeUPERT, od.DecodeJERT)
	// U
	odCheck(t, "U", []odVec{
		{true, "008280", "000105", `{"id":5}`},
		{true, "008280", "000105", `{"id":5}`},
		{true, "808281c040c000", "8001050480010300", `{"id":5,"a":{"x":3,"y":false}}`},
		{false, "008180", "000103", `{"id":3}`},
	}, (*od.U).Encode, (*od.U).EncodeUPER, (*od.U).EncodeJER,
		od.DecodeU, od.DecodeUPERU, od.DecodeJERU)
	// V
	odCheck(t, "V", []odVec{
		{true, "008080", "000101", `{"id":1}`},
		{true, "008080", "000101", `{"id":1}`},
		{true, "80e0008080", "8001c00101", `{"a":6,"id":1}`},
		{false, "008200", "000104", `{"id":4}`},
	}, (*od.V).Encode, (*od.V).EncodeUPER, (*od.V).EncodeJER,
		od.DecodeV, od.DecodeUPERV, od.DecodeJERV)
	// W
	odCheck(t, "W", []odVec{
		{false, "008080", "000101", `{"id":1}`},
		{true, "80808080d000", "8001010101a0", `{"id":1,"b":true}`},
		{true, "80808081f01c0000", "8001010103e001c0", `{"id":1,"b":true,"a":6}`},
		{false, "80820080d000", "8001040101a0", `{"id":4,"b":true}`},
	}, (*od.W).Encode, (*od.W).EncodeUPER, (*od.W).EncodeJER,
		od.DecodeW, od.DecodeUPERW, od.DecodeJERW)
	// X
	odCheck(t, "X", []odVec{
		{true, "010100", "010100", `{"id":1,"in":{}}`},
		{true, "010180e000", "01018001c0", `{"id":1,"in":{"a":6}}`},
		{false, "010400", "010400", `{"id":4,"in":{}}`},
	}, (*od.X).Encode, (*od.X).EncodeUPER, (*od.X).EncodeJER,
		od.DecodeX, od.DecodeUPERX, od.DecodeJERX)
	// Y
	odCheck(t, "Y", []odVec{
		{true, "008080", "000101", `{"id":1}`},
		{true, "80e0008080", "8001c00101", `{"a":6,"id":1}`},
		{false, "008200", "000104", `{"id":4}`},
	}, (*od.Y).Encode, (*od.Y).EncodeUPER, (*od.Y).EncodeJER,
		od.DecodeY, od.DecodeUPERY, od.DecodeJERY)
}

// odC checks Go against the C converter, which reads the JER text.
func odC[T any](t *testing.T, pdu, jer string, v *T,
	aperEnc, uperEnc func(*T) ([]byte, error)) {
	t.Helper()
	conv := os.Getenv("ASN1CGO_C_CONVERTER")
	if conv == "" {
		t.Fatal("ASN1CGO_C_CONVERTER is not set")
	}
	f := filepath.Join(t.TempDir(), "in.json")
	if err := os.WriteFile(f, []byte(jer), 0o600); err != nil {
		t.Fatal(err)
	}
	for _, c := range []struct {
		syntax string
		enc    func(*T) ([]byte, error)
	}{{"aper", aperEnc}, {"per", uperEnc}} {
		want, err := exec.Command(conv, "-p", pdu, "-ijer", "-o"+c.syntax, f).Output()
		if err != nil || len(want) == 0 {
			t.Errorf("%s %s %s: C converter: %v", pdu, jer, c.syntax, err)
			continue
		}
		got, err := c.enc(v)
		if err != nil || !reflect.DeepEqual(got, want) {
			t.Errorf("%s %s %s: Go writes %x err=%v, C %x", pdu, jer, c.syntax, got, err, want)
		}
	}
}

// odType: jer has the member absent and an identifier of the type of the
// DEFAULT, other one of another type. def is the Default func.
func odType[T, U any](t *testing.T, pdu, jer, other string, value int64, def func() *U,
	aperEnc, uperEnc, jerEnc func(*T) ([]byte, error),
	aperDec, uperDec, jerDec func([]byte) (*T, error)) {
	t.Helper()
	v, err := jerDec([]byte(jer))
	if err != nil {
		t.Errorf("%s %s: %v", pdu, jer, err)
		return
	}
	m, ok := odMember(reflect.ValueOf(v))
	if !ok || m.IsNil() {
		t.Errorf("%s %s: the DEFAULT is not filled in", pdu, jer)
		return
	}
	d := def()
	if n := reflect.ValueOf(d).Elem().FieldByName("INTEGER"); n.IsNil() || n.Elem().Int() != value {
		t.Errorf("%s: Default func gives %+v", pdu, d)
	}
	if !reflect.DeepEqual(m.Interface(), any(d)) {
		t.Errorf("%s %s: filled with %+v, Default func gives %+v", pdu, jer, m.Interface(), d)
	}
	odC(t, pdu, jer, v, aperEnc, uperEnc)
	filled := reflect.ValueOf(m.Interface())
	for _, set := range []reflect.Value{reflect.Zero(m.Type()), reflect.ValueOf(d), filled} {
		m.Set(set)
		odC(t, pdu, jer, v, aperEnc, uperEnc)
		if got, err := jerEnc(v); err != nil || strings.Contains(string(got), `"a"`) {
			t.Errorf("%s %s: JER %s err=%v", pdu, jer, got, err)
		}
		for _, c := range []struct {
			enc func(*T) ([]byte, error)
			dec func([]byte) (*T, error)
		}{{aperEnc, aperDec}, {uperEnc, uperDec}} {
			b, err := c.enc(v)
			if err != nil {
				t.Errorf("%s %s: encode: %v", pdu, jer, err)
				continue
			}
			w, err := c.dec(b)
			if err != nil {
				t.Errorf("%s %s: decode %x: %v", pdu, jer, b, err)
				continue
			}
			if n, ok := odMember(reflect.ValueOf(w)); !ok || !reflect.DeepEqual(n.Interface(), any(d)) {
				t.Errorf("%s %s: %x decodes without the DEFAULT", pdu, jer, b)
			}
		}
	}
	// an identifier of another type: nil stays nil
	w, err := jerDec([]byte(other))
	if err != nil {
		t.Errorf("%s %s: %v", pdu, other, err)
		return
	}
	if n, ok := odMember(reflect.ValueOf(w)); ok && !n.IsNil() {
		t.Errorf("%s %s: member filled with %+v", pdu, other, n.Interface())
	}
	odC(t, pdu, other, w, aperEnc, uperEnc)
	for _, c := range []struct {
		enc func(*T) ([]byte, error)
		dec func([]byte) (*T, error)
	}{{aperEnc, aperDec}, {uperEnc, uperDec}} {
		b, err := c.enc(w)
		if err != nil {
			t.Errorf("%s %s: encode: %v", pdu, other, err)
			continue
		}
		if x, err := c.dec(b); err != nil || !reflect.DeepEqual(x, w) {
			t.Errorf("%s %s: %x decodes as %+v err=%v", pdu, other, b, x, err)
		}
	}
}

func TestOpenDefaultTypes(t *testing.T) {
	odType(t, "Ta", `{"id":1,"z":true}`, `{"id":2,"z":true}`, 5, dm.TaValueDefault,
		(*dm.Ta).Encode, (*dm.Ta).EncodeUPER, (*dm.Ta).EncodeJER,
		dm.DecodeTa, dm.DecodeUPERTa, dm.DecodeJERTa)
	odType(t, "Tb", `{"id":1,"z":true}`, `{"id":2,"z":true}`, 7, dm.TbValueDefault,
		(*dm.Tb).Encode, (*dm.Tb).EncodeUPER, (*dm.Tb).EncodeJER,
		dm.DecodeTb, dm.DecodeUPERTb, dm.DecodeJERTb)
	odType(t, "Tc", `{"id":1,"z":true}`, `{"id":2,"z":true}`, 5, dm.TcValueDefault,
		(*dm.Tc).Encode, (*dm.Tc).EncodeUPER, (*dm.Tc).EncodeJER,
		dm.DecodeTc, dm.DecodeUPERTc, dm.DecodeJERTc)
	odType(t, "Td", `{"id":1,"in":{"k":null},"z":true}`, `{"id":2,"in":{"k":null},"z":true}`, 5, dm.TdInValueDefault,
		(*dm.Td).Encode, (*dm.Td).EncodeUPER, (*dm.Td).EncodeJER,
		dm.DecodeTd, dm.DecodeUPERTd, dm.DecodeJERTd)
	odType(t, "Te", `{"in":{"k":null},"id":1,"z":true}`, `{"in":{"k":null},"id":2,"z":true}`, 5, dm.TeInValueDefault,
		(*dm.Te).Encode, (*dm.Te).EncodeUPER, (*dm.Te).EncodeJER,
		dm.DecodeTe, dm.DecodeUPERTe, dm.DecodeJERTe)
	odType(t, "Th", `{"id":1,"z":true}`, `{"id":2,"z":true}`, 5, dm.ThValueDefault,
		(*dm.Th).Encode, (*dm.Th).EncodeUPER, (*dm.Th).EncodeJER,
		dm.DecodeTh, dm.DecodeUPERTh, dm.DecodeJERTh)
	odType(t, "Pa", `{"id":1,"z":true}`, `{"id":2,"z":true}`, 9, dm.SValueDefault,
		(*dm.Pa).Encode, (*dm.Pa).EncodeUPER, (*dm.Pa).EncodeJER,
		dm.DecodePa, dm.DecodeUPERPa, dm.DecodeJERPa)
	odType(t, "Fx", `{"id":1}`, `{"id":2}`, 5, dm.FxValueDefault,
		(*dm.Fx).Encode, (*dm.Fx).EncodeUPER, (*dm.Fx).EncodeJER,
		dm.DecodeFx, dm.DecodeUPERFx, dm.DecodeJERFx)
	odType(t, "Fx-flat", `{"id":1}`, `{"id":2}`, 6, dm.FxFlatValueDefault,
		(*dm.FxFlat).Encode, (*dm.FxFlat).EncodeUPER, (*dm.FxFlat).EncodeJER,
		dm.DecodeFxFlat, dm.DecodeUPERFxFlat, dm.DecodeJERFxFlat)
}

// A [[ ]] group: absent as a whole, and the member absent in a group present.
func TestOpenDefaultGroup(t *testing.T) {
	for _, jer := range []string{`{"id":1,"z":true}`, `{"id":1,"z":true,"k":null}`, `{"id":2,"z":true,"k":null}`} {
		v, err := dm.DecodeJERTf([]byte(jer))
		if err != nil {
			t.Fatalf("%s: %v", jer, err)
		}
		odC(t, "Tf", jer, v, (*dm.Tf).Encode, (*dm.Tf).EncodeUPER)
		if strings.Contains(jer, `"id":1,"z":true,"k"`) {
			if v.Ext1 == nil || v.Ext1.Value == nil || !reflect.DeepEqual(v.Ext1.Value, dm.TfExt1ValueDefault()) {
				t.Errorf("%s: %+v", jer, v.Ext1)
				continue
			}
			v.Ext1.Value = nil
			odC(t, "Tf", jer, v, (*dm.Tf).Encode, (*dm.Tf).EncodeUPER)
		}
	}
}

// A constructed DEFAULT: Sq : {x 3}, y its own DEFAULT.
func TestOpenDefaultSequence(t *testing.T) {
	jer := `{"id":3,"z":true}`
	v, err := dm.DecodeJERTg([]byte(jer))
	if err != nil {
		t.Fatal(err)
	}
	d := dm.TgValueDefault()
	if !reflect.DeepEqual(v.Value, d) || d.Sq == nil || d.Sq.X != 3 || !d.Sq.Y {
		t.Errorf("filled %+v, Default func %+v", v.Value, d)
	}
	for _, m := range []*dm.TgValue{nil, d} {
		v.Value = m
		odC(t, "Tg", jer, v, (*dm.Tg).Encode, (*dm.Tg).EncodeUPER)
	}
}

// No component relation: the bytes do not tell their type, nil stays nil.
func TestOpenDefaultRaw(t *testing.T) {
	v, err := dm.DecodeJERRaw([]byte(`{"z":true}`))
	if err == nil && v.I != nil {
		t.Errorf("filled with %+v", v.I)
	}
	v = &dm.Raw{Z: true}
	for _, c := range []struct {
		enc func(*dm.Raw) ([]byte, error)
		dec func([]byte) (*dm.Raw, error)
	}{{(*dm.Raw).Encode, dm.DecodeRaw}, {(*dm.Raw).EncodeUPER, dm.DecodeUPERRaw}} {
		b, err := c.enc(v)
		if err != nil {
			t.Fatal(err)
		}
		if w, err := c.dec(b); err != nil || w.I != nil || !w.Z {
			t.Errorf("%x: %+v err=%v", b, w, err)
		}
	}
}

// A Default func of another member of an inline SEQUENCE with an open type.
func TestOpenDefaultBeside(t *testing.T) {
	jer := `{"id":1,"in":{"a":6}}`
	v, err := dm.DecodeJERTi([]byte(jer))
	if err != nil {
		t.Fatal(err)
	}
	if d := dm.TiInDDefault(); d.X != 4 || !d.Y || !reflect.DeepEqual(v.In.D, d) {
		t.Errorf("filled %+v, Default func %+v", v.In.D, d)
	}
	odC(t, "Ti", jer, v, (*dm.Ti).Encode, (*dm.Ti).EncodeUPER)
}

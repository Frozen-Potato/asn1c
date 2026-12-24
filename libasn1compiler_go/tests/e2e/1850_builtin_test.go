package e2e

// EXTERNAL, EMBEDDED PDV, CHARACTER STRING and INSTANCE OF (1850_builtin.asn).
// The bytes are those of the C tests check-1611, check-1690, check-1740 and
// check-1790; the C converter checks every codec, and the random C converter
// writes values which Go must decode and encode to the same bytes.

import (
	"bytes"
	"encoding/hex"
	"os"
	"os/exec"
	"path/filepath"
	"reflect"
	"sync"
	"testing"

	ab "asn1cgo.test/go/asn1builtin"
	bt "asn1cgo.test/go/bt1850"
	lib "asn1cgo.test/go/bt1850lib"
)

type btPDU interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

func btRun(t *testing.T, bin string, args ...string) ([]byte, error) {
	t.Helper()
	var errb bytes.Buffer
	cmd := exec.Command(bin, args...)
	cmd.Stderr = &errb
	out, err := cmd.Output()
	if err != nil {
		t.Logf("converter %v: %v %s", args, err, errb.Bytes())
	}
	return out, err
}

func btFile(t *testing.T, data []byte) string {
	t.Helper()
	f := filepath.Join(t.TempDir(), "in")
	if err := os.WriteFile(f, data, 0o600); err != nil {
		t.Fatal(err)
	}
	return f
}

func btConv(t *testing.T, pdu string, data []byte, args ...string) []byte {
	t.Helper()
	a := append(append([]string{}, args...), "-p", pdu, btFile(t, data))
	out, err := btRun(t, os.Getenv("ASN1CGO_C_CONVERTER"), a...)
	if err != nil {
		t.Fatalf("converter %v failed: %v", a, err)
	}
	return out
}

func btNoWS(b []byte) []byte { return bytes.Join(bytes.Fields(b), nil) }

// btCheckC compares Go and C for every codec of the C converter.
func btCheckC(t *testing.T, pdu string, aper, uper, jer []byte) {
	t.Helper()
	if os.Getenv("ASN1CGO_C_CONVERTER") == "" {
		return
	}
	if re := btConv(t, pdu, aper, "-iaper", "-oaper"); !bytes.Equal(re, aper) {
		t.Errorf("%s: C re-encoded APER %x != %x", pdu, re, aper)
	}
	if cu := btConv(t, pdu, aper, "-iaper", "-oper"); !bytes.Equal(cu, uper) {
		t.Errorf("%s: C UPER %x != Go %x", pdu, cu, uper)
	}
	if jer != nil {
		if cj := btConv(t, pdu, aper, "-iaper", "-ojer"); !bytes.Equal(btNoWS(cj), btNoWS(jer)) {
			t.Errorf("%s: C JER %s != Go %s", pdu, cj, jer)
		}
	}
	codecs := []struct{ out, in string }{
		{"der", "ber"}, {"oer", "oer"}, {"per", "per"}, {"xer", "xer"}, {"jer", "jer"},
	}
	// XER and JER cannot write single-ASN1-type, and its bytes are those of
	// one codec, not a BER value.
	if jer == nil {
		codecs = codecs[1:3]
	}
	for _, k := range codecs {
		mid := btConv(t, pdu, aper, "-iaper", "-o"+k.out)
		back := btConv(t, pdu, mid, "-i"+k.in, "-oaper")
		if !bytes.Equal(back, aper) {
			t.Errorf("%s: %s round-trip APER %x != %x", pdu, k.out, back, aper)
		}
	}
}

// btTrip encodes in every codec, decodes back and compares with the value.
// noJER: the value holds a single-ASN1-type, which JER cannot write.
func btTrip(t *testing.T, in btPDU, pdu string,
	dec, decU, decJ func([]byte) (btPDU, error), noJER ...bool) (aper, uper, jer []byte) {
	t.Helper()
	var err error
	if aper, err = in.Encode(); err != nil {
		t.Fatalf("%s: APER: %v", pdu, err)
	}
	if uper, err = in.EncodeUPER(); err != nil {
		t.Fatalf("%s: UPER: %v", pdu, err)
	}
	type codec struct {
		name string
		dec  func([]byte) (btPDU, error)
		data []byte
	}
	codecs := []codec{{"APER", dec, aper}, {"UPER", decU, uper}}
	if len(noJER) > 0 && noJER[0] {
		if j, err := in.EncodeJER(); err == nil {
			t.Fatalf("%s: single-ASN1-type written in JER: %s", pdu, j)
		}
	} else {
		if jer, err = in.EncodeJER(); err != nil {
			t.Fatalf("%s: JER: %v", pdu, err)
		}
		codecs = append(codecs, codec{"JER", decJ, jer})
	}
	for _, k := range codecs {
		got, err := k.dec(k.data)
		if err != nil || !reflect.DeepEqual(got, in) {
			t.Fatalf("%s: %s round trip: got=%+v err=%v want=%+v (%x)", pdu, k.name, got, err, in, k.data)
		}
	}
	return aper, uper, jer
}

type btType struct {
	name            string
	dec, decU, decJ func([]byte) (btPDU, error)
}

func btDec[T btPDU](f func([]byte) (T, error)) func([]byte) (btPDU, error) {
	return func(b []byte) (btPDU, error) {
		v, err := f(b)
		if err != nil {
			return nil, err
		}
		return v, nil
	}
}

var btTypes = []btType{
	{"T1611", btDec(bt.DecodeT1611), btDec(bt.DecodeUPERT1611), btDec(bt.DecodeJERT1611)},
	{"Tagged", btDec(bt.DecodeTagged), btDec(bt.DecodeUPERTagged), btDec(bt.DecodeJERTagged)},
	{"Pdv", btDec(bt.DecodePdv), btDec(bt.DecodeUPERPdv), btDec(bt.DecodeJERPdv)},
	{"Str", btDec(bt.DecodeStr), btDec(bt.DecodeUPERStr), btDec(bt.DecodeJERStr)},
	{"T", btDec(bt.DecodeT), btDec(bt.DecodeUPERT), btDec(bt.DecodeJERT)},
	{"FixPdv", btDec(bt.DecodeFixPdv), btDec(bt.DecodeUPERFixPdv), btDec(bt.DecodeJERFixPdv)},
	{"FixStr", btDec(bt.DecodeFixStr), btDec(bt.DecodeUPERFixStr), btDec(bt.DecodeJERFixStr)},
	{"Restricted", btDec(bt.DecodeRestricted), btDec(bt.DecodeUPERRestricted), btDec(bt.DecodeJERRestricted)},
	{"Positions", btDec(bt.DecodePositions), btDec(bt.DecodeUPERPositions), btDec(bt.DecodeJERPositions)},
	{"Remote", btDec(lib.DecodeRemote), btDec(lib.DecodeUPERRemote), btDec(lib.DecodeJERRemote)},
	{"Alias", btDec(lib.DecodeAlias), btDec(lib.DecodeUPERAlias), btDec(lib.DecodeJERAlias)},
}

func btFind(name string) btType {
	for _, k := range btTypes {
		if k.name == name {
			return k
		}
	}
	panic(name)
}

// btVector checks the fixed bytes, then the round trips and C.
func btVector(t *testing.T, pdu string, in btPDU, uper, aper, jer string, noJER ...bool) {
	t.Helper()
	k := btFind(pdu)
	a, u, j := btTrip(t, in, pdu, k.dec, k.decU, k.decJ, noJER...)
	if hex.EncodeToString(a) != aper || hex.EncodeToString(u) != uper {
		t.Errorf("%s: APER %x want %s, UPER %x want %s", pdu, a, aper, u, uper)
	}
	if jer != "" && string(btNoWS(j)) != jer {
		t.Errorf("%s: JER %s want %s", pdu, btNoWS(j), jer)
	}
	btCheckC(t, pdu, a, u, j)
}

func btOid(a ...uint64) *[]uint64 { return &a }
func btOctets(s string) *[]byte   { b := []byte(s); return &b }
func btStr(s string) *string      { return &s }

var btArbitrary = ab.BitString{Bytes: []byte{0xa0}, BitsUnused: 5}

func btExternal(n int) ab.External {
	var e ab.External
	switch n {
	case 0:
		e.DirectReference = btOid(1, 2, 3)
		e.Encoding.Present = ab.ExternalEncodingPrSingleASN1Type
		e.Encoding.SingleASN1Type = btOctets("\x01\x05")
	case 1:
		e.IndirectReference = btOctets("\x05")
		e.Encoding.Present = ab.ExternalEncodingPrOctetAligned
		e.Encoding.OctetAligned = btOctets("ab")
	default:
		e.DirectReference = btOid(1, 2, 3)
		e.IndirectReference = btOctets("\x05")
		e.DataValueDescriptor = btStr("d")
		e.Encoding.Present = ab.ExternalEncodingPrArbitrary
		a := btArbitrary
		e.Encoding.Arbitrary = &a
	}
	return e
}

func btPdvID(alt int) ab.EmbeddedPDVIdentification {
	id := ab.EmbeddedPDVIdentification{Present: ab.EmbeddedPDVIdentificationPr(alt)}
	switch alt {
	case 1:
		id.Syntaxes = &ab.EmbeddedPDVIdentificationSyntaxes{
			Abstract: []uint64{1, 2, 3}, Transfer: []uint64{2, 1, 1}}
	case 2:
		id.Syntax = btOid(1, 2, 3)
	case 3:
		id.PresentationContextId = btOctets("\x05")
	case 4:
		id.ContextNegotiation = &ab.EmbeddedPDVIdentificationContextNegotiation{
			PresentationContextId: []byte{5}, TransferSyntax: []uint64{2, 1, 1}}
	case 5:
		id.TransferSyntax = btOid(2, 1, 1)
	}
	return id
}

func btStrID(alt int) ab.CharacterStringIdentification {
	id := ab.CharacterStringIdentification{Present: ab.CharacterStringIdentificationPr(alt)}
	switch alt {
	case 1:
		id.Syntaxes = &ab.CharacterStringIdentificationSyntaxes{
			Abstract: []uint64{1, 2, 3}, Transfer: []uint64{2, 1, 1}}
	case 2:
		id.Syntax = btOid(1, 2, 3)
	case 3:
		id.PresentationContextId = btOctets("\x05")
	case 4:
		id.ContextNegotiation = &ab.CharacterStringIdentificationContextNegotiation{
			PresentationContextId: []byte{5}, TransferSyntax: []uint64{2, 1, 1}}
	case 5:
		id.TransferSyntax = btOid(2, 1, 1)
	}
	return id
}

// btBytes gives nil for "", as the decoder does.
func btBytes(s string) []byte {
	if s == "" {
		return nil
	}
	return []byte(s)
}

func btPdv(alt int, s string) ab.EmbeddedPDV {
	return ab.EmbeddedPDV{Identification: btPdvID(alt), DataValue: btBytes(s)}
}

func btCStr(alt int, s string) ab.CharacterString {
	return ab.CharacterString{Identification: btStrID(alt), StringValue: btBytes(s)}
}

func TestBuiltinExternalVectors(t *testing.T) {
	want := []struct{ uper, aper, jer string }{
		{"80454060100828", "80022a0300020105", ""},
		{"4020a8130b10", "40010540026162",
			`{"indirect-reference":5,"encoding":{"octet-aligned":"6162"}}`},
		{"e045406020a02c901d", "e0022a03010501648003a0", ""},
	}
	for n, w := range want {
		e := bt.T1611(btExternal(n))
		btVector(t, "T1611", &e, w.uper, w.aper, w.jer, n == 0)
		// The tag is not part of PER and JER
		g := bt.Tagged(btExternal(n))
		btVector(t, "Tagged", &g, w.uper, w.aper, w.jer, n == 0)
	}
	// JER input of a single-ASN1-type is refused, as in C
	j := []byte(`{"direct-reference":"1.2.3","encoding":{"single-ASN1-type":"020105"}}`)
	if g, err := bt.DecodeJERT1611(j); err == nil {
		t.Errorf("JER single-ASN1-type decoded as %+v", g)
	}
}

func TestBuiltinPdvVectors(t *testing.T) {
	want := []struct{ uper, aper, jer string }{
		{"004540604a20204c2c40", "00022a03025101026162",
			`{"syntaxes":{"abstract":"1.2.3","transfer":"2.1.1"}}`},
		{"204540604c2c40", "20022a03026162", `{"syntax":"1.2.3"}`},
		{"4020a04c2c40", "400105026162", `{"presentation-context-id":5}`},
		{"6020a04a20204c2c40", "600105025101026162",
			`{"context-negotiation":{"presentation-context-id":5,"transfer-syntax":"2.1.1"}}`},
		{"804a20204c2c40", "80025101026162", `{"transfer-syntax":"2.1.1"}`},
		{"a04c2c40", "a0026162", `{"fixed":null}`},
	}
	for n, w := range want {
		p := bt.Pdv(btPdv(n+1, "ab"))
		btVector(t, "Pdv", &p, w.uper, w.aper,
			`{"identification":`+w.jer+`,"data-value":"6162"}`)
		s := bt.Str(btCStr(n+1, "ab"))
		btVector(t, "Str", &s, w.uper, w.aper,
			`{"identification":`+w.jer+`,"string-value":"6162"}`)
	}
	for _, size := range []int{0, 1, 127, 128, 16383, 16384, 16385, 70000} {
		p := bt.Pdv(btPdv(6, string(bytes.Repeat([]byte{0x5a}, size))))
		k := btFind("Pdv")
		a, u, j := btTrip(t, &p, "Pdv", k.dec, k.decU, k.decJ)
		if size < 1000 {
			btCheckC(t, "Pdv", a, u, j)
		}
	}
}

// The predefined form: PER sends the value alone, and the decoder fills the
// identification.
func TestBuiltinPredefined(t *testing.T) {
	p := bt.FixPdv(btPdv(6, "ab"))
	btVector(t, "FixPdv", &p, "026162", "026162", "")
	s := bt.FixStr(btCStr(1, "cd"))
	btVector(t, "FixStr", &s, "026364", "026364", "")

	for alt := 1; alt <= 5; alt++ {
		bad := bt.FixPdv(btPdv(alt, "ab"))
		if b, err := bad.Encode(); err == nil {
			t.Errorf("FixPdv with identification %d encoded as %x", alt, b)
		}
		if b, err := bad.EncodeUPER(); err == nil {
			t.Errorf("FixPdv with identification %d encoded as UPER %x", alt, b)
		}
	}
	bad := bt.FixStr(btCStr(6, "cd"))
	if b, err := bad.Encode(); err == nil {
		t.Errorf("FixStr with identification fixed encoded as %x", b)
	}
	other := btCStr(1, "cd")
	other.Identification.Syntaxes.Abstract = []uint64{1, 2, 9}
	bad = bt.FixStr(other)
	if b, err := bad.Encode(); err == nil {
		t.Errorf("FixStr with other syntaxes encoded as %x", b)
	}
}

// btSetInt sets an INTEGER from -128 to 127: int64, or []byte with
// -fwide-types.
func btSetInt(p any, n int64) {
	v := reflect.ValueOf(p).Elem()
	if v.Kind() == reflect.Pointer {
		v.Set(reflect.New(v.Type().Elem()))
		v = v.Elem()
	}
	if v.Kind() == reflect.Slice {
		v.SetBytes([]byte{byte(n)})
	} else {
		v.SetInt(n)
	}
}

func btValue(alt bt.TValuePr) (bt.T, []uint64) {
	var v bt.TValue
	var id []uint64
	v.Present = alt
	switch alt {
	case bt.TValuePrINTEGER:
		id = []uint64{1, 2, 3}
		btSetInt(&v.INTEGER, 5)
	case bt.TValuePrInner:
		id = []uint64{1, 2, 4}
		y := true
		v.Inner = &bt.Inner{B: &y}
		btSetInt(&v.Inner.A, -1)
	case bt.TValuePrNULL:
		id = []uint64{1, 2, 5}
	case bt.TValuePrOCTETSTRING:
		id = []uint64{1, 2, 6}
		v.OCTETSTRING = btOctets("xy")
	case bt.TValuePrEXTERNAL:
		id = []uint64{1, 2, 10}
		e := btExternal(2)
		v.EXTERNAL = &e
	case bt.TValuePrRemote:
		id = []uint64{1, 2, 11}
		s := btCStr(3, "r")
		v.Remote = &s
	}
	return bt.T{TypeId: id, Value: v}, id
}

func TestBuiltinInstanceOf(t *testing.T) {
	v, _ := btValue(bt.TValuePrINTEGER)
	btVector(t, "T", &v, "022a03020105", "022a03020105",
		`{"type-id":"1.2.3","value":5}`)
	v, _ = btValue(bt.TValuePrInner)
	btVector(t, "T", &v, "022a040380ffc0", "022a04048001ff80", "")
	for _, alt := range []bt.TValuePr{bt.TValuePrNULL, bt.TValuePrOCTETSTRING,
		bt.TValuePrEXTERNAL, bt.TValuePrRemote} {
		v, _ = btValue(alt)
		k := btFind("T")
		a, u, j := btTrip(t, &v, "T", k.dec, k.decU, k.decJ)
		btCheckC(t, "T", a, u, j)
	}
	// The value must be the one of the type-id
	v, _ = btValue(bt.TValuePrINTEGER)
	v.TypeId = []uint64{1, 2, 4}
	if b, err := v.Encode(); err == nil {
		t.Errorf("T with the value of another type-id encoded as %x", b)
	}
}

func btPositions(n int) *bt.Positions {
	y := true
	c := bt.PositionsC{Present: bt.PositionsCPr(1 + n%5)}
	switch c.Present {
	case bt.PositionsCPrX:
		e := btExternal(1)
		c.X = &e
	case bt.PositionsCPrY:
		c.Y = &y
	case bt.PositionsCPrP:
		p := btPdv(4, "c")
		c.P = &p
	case bt.PositionsCPrS:
		s := btCStr(2, "c")
		c.S = &s
	case bt.PositionsCPrI:
		v, _ := btValue(bt.TValuePrEXTERNAL)
		c.I = &v
	}
	return &bt.Positions{
		A: btExternal(1 + n%2),
		L: bt.PositionsL{btExternal(1), btExternal(2)},
		S: bt.PositionsS{btPdv(1, "s")},
		C: c,
		Q: lib.PP0{V: btCStr(1+n%6, "q"), L: lib.PP0L{btCStr(6, "")}},
		R: btCStr(5, "remote"),
	}
}

func btPositionsAll(n int) *bt.Positions {
	p := btPositions(n)
	b := btExternal(2)
	p.B = &b
	pp := btPdv(2, "p")
	p.P = &pp
	v, _ := btValue(bt.TValuePrInner)
	p.I = &bt.PositionsI{TypeId: v.TypeId, Value: bt.PositionsIValue{
		Present: bt.PositionsIValuePr(v.Value.Present), Inner: v.Value.Inner}}
	f := btPdv(6, "f")
	p.F = &f
	g := btCStr(1, "g")
	p.G = &g
	h := btPdv(3, "h")
	p.H = &h
	x := btExternal(1)
	p.X = &x
	z := btCStr(4, "z")
	p.Ext1 = &bt.PositionsExt1{Y: btPdv(5, "y"), Z: &z}
	return p
}

func TestBuiltinPositions(t *testing.T) {
	k := btFind("Positions")
	for n := 0; n < 6; n++ {
		for _, in := range []*bt.Positions{btPositions(n), btPositionsAll(n)} {
			a, u, j := btTrip(t, in, "Positions", k.dec, k.decU, k.decJ)
			btCheckC(t, "Positions", a, u, j)
		}
	}
}

func TestBuiltinSingleType(t *testing.T) {
	in := btPositionsAll(1)
	in.A = btExternal(0)
	in.L = bt.PositionsL{btExternal(0)}
	k := btFind("Positions")
	a, u, _ := btTrip(t, in, "Positions", k.dec, k.decU, k.decJ, true)
	btCheckC(t, "Positions", a, u, nil)
}

func TestBuiltinConstraints(t *testing.T) {
	// EXTERNAL needs a reference (X.691 29.4)
	e := btExternal(1)
	e.IndirectReference = nil
	v := bt.T1611(e)
	if b, err := v.Encode(); err == nil {
		t.Errorf("T1611 without a reference encoded as %x", b)
	}
	if b, err := v.EncodeUPER(); err == nil {
		t.Errorf("T1611 without a reference encoded as UPER %x", b)
	}
	if b, err := v.EncodeJER(); err == nil {
		t.Errorf("T1611 without a reference encoded as JER %s", b)
	}
	for _, data := range [][]byte{{0x00, 0x40, 0x02, 0x61, 0x62}} {
		if g, err := bt.DecodeT1611(data); err == nil {
			t.Errorf("T1611 %x decoded as %+v", data, g)
		}
	}
	if g, err := bt.DecodeJERT1611([]byte(`{"encoding":{"octet-aligned":"6162"}}`)); err == nil {
		t.Errorf("JER without a reference decoded as %+v", g)
	}
	// No alternative
	var none bt.Pdv
	none.DataValue = []byte("a")
	if b, err := none.Encode(); err == nil {
		t.Errorf("Pdv without identification encoded as %x", b)
	}
}

// Truncated and damaged input gives an error or a value, never a crash.
func TestBuiltinMalformed(t *testing.T) {
	for _, k := range btTypes {
		for _, d := range []func([]byte) (btPDU, error){k.dec, k.decU, k.decJ} {
			_, _ = d(nil)
			_, _ = d([]byte{})
			_, _ = d(bytes.Repeat([]byte{0xff}, 40))
			_, _ = d(bytes.Repeat([]byte{0x00}, 40))
		}
	}
	in := btPositionsAll(4)
	k := btFind("Positions")
	a, u, j := btTrip(t, in, "Positions", k.dec, k.decU, k.decJ)
	for _, c := range []struct {
		d    func([]byte) (btPDU, error)
		data []byte
	}{{k.dec, a}, {k.decU, u}, {k.decJ, j}} {
		errs := 0
		for i := 0; i < len(c.data); i++ {
			if _, err := c.d(c.data[:i]); err != nil {
				errs++
			}
			bad := append([]byte(nil), c.data...)
			bad[i] ^= 0xff
			_, _ = c.d(bad)
		}
		if errs == 0 {
			t.Errorf("no truncated input was refused")
		}
	}
}

func TestBuiltinConcurrent(t *testing.T) {
	var wg sync.WaitGroup
	for g := 0; g < 8; g++ {
		wg.Add(1)
		go func(g int) {
			defer wg.Done()
			for i := 0; i < 20; i++ {
				in := btPositionsAll(g + i)
				a, err := in.Encode()
				if err != nil {
					t.Error(err)
					return
				}
				got, err := bt.DecodePositions(a)
				if err != nil || !reflect.DeepEqual(got, in) {
					t.Errorf("concurrent: %v", err)
					return
				}
			}
		}(g)
	}
	wg.Wait()
}

// 200 values of every type, written by asn_random_fill in C.
func TestBuiltinRandomOracle(t *testing.T) {
	rbin := os.Getenv("ASN1CGO_C_RCONVERTER")
	if rbin == "" || os.Getenv("ASN1CGO_C_CONVERTER") == "" {
		t.Skip("no random C converter")
	}
	const want = 200
	for _, k := range btTypes {
		made, tries, noJER := 0, 0, 0
		alts := map[int]int{}
		for ; made < want && tries < 20*want; tries++ {
			aper, err := exec.Command(rbin, "-p", k.name, "-R", "64", "-oaper").Output()
			if err != nil {
				continue // C could not make or encode a value
			}
			v, err := k.dec(aper)
			if err != nil {
				t.Fatalf("%s: APER %x: %v", k.name, aper, err)
			}
			switch x := v.(type) {
			case *bt.T1611:
				alts[int(x.Encoding.Present)]++
			case *bt.Pdv:
				alts[int(x.Identification.Present)]++
			case *bt.Str:
				alts[int(x.Identification.Present)]++
			case *bt.T:
				alts[int(x.Value.Present)]++
			}
			a, err := v.Encode()
			if err != nil || !bytes.Equal(a, aper) {
				t.Fatalf("%s: APER %x encoded again as %x %v", k.name, aper, a, err)
			}
			uper := btConv(t, k.name, aper, "-iaper", "-oper")
			vu, err := k.decU(uper)
			if err != nil {
				t.Fatalf("%s: UPER %x: %v", k.name, uper, err)
			}
			if u, err := vu.EncodeUPER(); err != nil || !bytes.Equal(u, uper) {
				t.Fatalf("%s: UPER %x encoded again as %x %v", k.name, uper, u, err)
			}
			jer, jerr := btRun(t, os.Getenv("ASN1CGO_C_CONVERTER"),
				"-iaper", "-ojer", "-p", k.name, btFile(t, aper))
			if jerr != nil {
				if j, err := v.EncodeJER(); err == nil {
					t.Fatalf("%s: C cannot write JER of %x, Go writes %s", k.name, aper, j)
				}
				noJER++
				made++
				continue
			}
			vj, err := k.decJ(jer)
			if err != nil {
				t.Fatalf("%s: JER %s: %v", k.name, jer, err)
			}
			if j, err := vj.EncodeJER(); err != nil || !bytes.Equal(btNoWS(j), btNoWS(jer)) {
				t.Fatalf("%s: JER %s encoded again as %s %v", k.name, jer, j, err)
			}
			made++
		}
		t.Logf("%s: %d values in %d tries, %d without JER, alternatives %v", k.name, made, tries, noJER, alts)
		if made < want {
			t.Errorf("%s: only %d values in %d tries", k.name, made, tries)
		}
	}
}

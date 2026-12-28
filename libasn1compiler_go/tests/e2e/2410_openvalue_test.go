package moduleopenvalue

import (
	"encoding/hex"
	"reflect"
	"testing"

	"github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"
)

// An open type whose type nothing selects (X.681 14.2, X.682 10.6 a) is kept
// as its encoding. The octets (APER, UPER, JER) are those which the C encoders
// write for the same values.
var openWant = map[string][3]string{
	"t": {"0180", "0180", "7b2276223a747275657d"},
	"to0": {"20", "20", "7b2261223a747275657d"},
	"to1": {"e00201050380020180058001800107", "e04020a070201800580c00083800", "7b2261223a747275652c2276223a352c2277223a747275652c2278223a747275652c2279223a377d"},
	"ts0": {"400180", "406000", "7b2261223a747275652c2276223a747275657d"},
	"ts1": {"c00180050101026162", "c06001404040985880", "7b2261223a747275652c2276223a747275652c2277223a7b2261223a312c2262223a2236313632227d7d"},
	"tl": {"02018002010501050101026162", "02018002010501050101026162", "7b226c223a5b747275652c355d2c2273223a5b7b2261223a312c2262223a2236313632227d5d7d"},
	"tcv": {"40020105", "40804140", "7b2276223a357d"},
	"tcw": {"80050101026162", "81404040985880", "7b2277223a7b2261223a312c2262223a2236313632227d7d"},
	"tp": {"8001010180", "808080c000", "7b226964223a312c2276223a747275657d"},
	"ti": {"01020201050180", "01020201050180", "7b226964223a322c2276223a352c2278223a747275657d"},
	"tv": {"050101026162", "050101026162", "7b2276223a7b2261223a312c2262223a2236313632227d7d"},
	"te0": {"40", "40", "7b227a223a747275657d"},
	"te1": {"8002010580", "810082c0", "7b2276223a352c227a223a747275657d"},
	"pm": {"020105", "020105", "7b2276223a357d"},
	"pl": {"020180020105", "020180020105", "5b747275652c355d"},
	"pi": {"80018080", "80c040", "7b2276223a747275652c227a223a747275657d"},
	"val": {"050101026162", "050101026162", "7b2261223a312c2262223a2236313632227d"},
}

type openPDU[T any] interface {
	*T
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
	EncodeJER() ([]byte, error)
}

func openCheck[T any, P openPDU[T]](t *testing.T, name string, rule int, in P,
	aper, uper, jer func([]byte) (*T, error)) {
	t.Helper()
	enc := []func() ([]byte, error){in.Encode, in.EncodeUPER, in.EncodeJER}
	dec := []func([]byte) (*T, error){aper, uper, jer}
	want, err := hex.DecodeString(openWant[name][rule])
	if err != nil || len(want) == 0 {
		t.Fatal(name, err)
	}
	got, err := enc[rule]()
	if err != nil || !reflect.DeepEqual(got, want) {
		t.Errorf("%s %d: encode: %x, %v", name, rule, got, err)
	}
	back, err := dec[rule](want)
	if err != nil || !reflect.DeepEqual(back, (*T)(in)) {
		t.Errorf("%s %d: decode: %+v, %v", name, rule, back, err)
	}
	// nothing converts the value: the encoders of other rules fail
	for other := range enc {
		if other != rule && name != "to0" && name != "ts0" && name != "te0" {
			if b, err := enc[other](); err == nil {
				t.Errorf("%s %d: encoded by %d: %x", name, rule, other, b)
			}
		}
	}
}

func TestOpenValue(t *testing.T) {
	codecs := []rt.Codec{rt.CodecAPER, rt.CodecUPER, rt.CodecJER}
	booleans := []string{"\x80", "\x80", "true"}
	integers := []string{"\x01\x05", "\x01\x05", "5"}
	bigs := []string{"\x01\x01\x02ab", "\x01\x01\x02ab",
		`{"a":1,"b":"6162"}`}
	yes, seven, one := true, int64(7), int64(1)
	five := int64(5)

	for rule, codec := range codecs {
		boo := rt.OpenTypeRaw{Codec: codec, Bytes: []byte(booleans[rule])}
		num := rt.OpenTypeRaw{Codec: codec, Bytes: []byte(integers[rule])}
		big := Val{Codec: codec, Bytes: []byte(bigs[rule])}

		openCheck(t, "t", rule, &T{boo}, DecodeT, DecodeUPERT, DecodeJERT)
		openCheck(t, "to0", rule, &TO{A: yes}, DecodeTO, DecodeUPERTO, DecodeJERTO)
		openCheck(t, "to1", rule,
			&TO{A: yes, V: &num, W: &boo, Ext1: &TOExt1{X: boo, Y: &seven}},
			DecodeTO, DecodeUPERTO, DecodeJERTO)
		openCheck(t, "ts0", rule, &TS{A: yes, V: boo}, DecodeTS, DecodeUPERTS, DecodeJERTS)
		openCheck(t, "ts1", rule, &TS{A: yes, V: boo, W: &big}, DecodeTS, DecodeUPERTS, DecodeJERTS)
		openCheck(t, "tl", rule, &TL{L: TLL{boo, num}, S: TLS{big}}, DecodeTL, DecodeUPERTL, DecodeJERTL)
		openCheck(t, "tcv", rule, &TC{Present: TCPrV, V: &num}, DecodeTC, DecodeUPERTC, DecodeJERTC)
		openCheck(t, "tcw", rule, &TC{Present: TCPrW, W: &big}, DecodeTC, DecodeUPERTC, DecodeJERTC)
		openCheck(t, "tp", rule, &TP{Id: &one, V: boo}, DecodeTP, DecodeUPERTP, DecodeJERTP)
		openCheck(t, "ti", rule,
			&TI{Id: 2, Value: TIValue{Present: TIValuePrINTEGER, INTEGER: &five}, X: boo},
			DecodeTI, DecodeUPERTI, DecodeJERTI)
		openCheck(t, "tv", rule, &TV{big}, DecodeTV, DecodeUPERTV, DecodeJERTV)
		openCheck(t, "te0", rule, &TE{Z: yes}, DecodeTE, DecodeUPERTE, DecodeJERTE)
		openCheck(t, "te1", rule, &TE{V: &num, Z: yes}, DecodeTE, DecodeUPERTE, DecodeJERTE)
		openCheck(t, "pm", rule, &PM{num}, DecodePM, DecodeUPERPM, DecodeJERPM)
		openCheck(t, "pl", rule, &PL{PD(boo), PD(num)}, DecodePL, DecodeUPERPL, DecodeJERPL)
		openCheck(t, "pi", rule, &PI{V: &boo, Z: yes}, DecodePI, DecodeUPERPI, DecodeJERPI)
		openCheck(t, "val", rule, &big, DecodeVal, DecodeUPERVal, DecodeJERVal)
	}

	// a value which was not filled
	for _, v := range []*T{{}, {rt.OpenTypeRaw{Codec: rt.CodecNone, Bytes: []byte{1}}}} {
		if b, err := v.Encode(); err == nil {
			t.Errorf("encoded: %x", b)
		}
		if b, err := v.EncodeUPER(); err == nil {
			t.Errorf("encoded: %x", b)
		}
	}
}

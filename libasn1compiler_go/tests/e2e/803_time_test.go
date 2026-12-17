package e2e

import (
	"fmt"
	"reflect"
	"testing"

	tm "asn1cgo.test/go/timerows"
)

// TIME in UPER and APER: the bytes are those that asn1tools gives for helper types
// written from X.691 clause 32 (see the round report).

func timeRow[T comparable](t *testing.T, value T, uper, aper string, eu, ea func() ([]byte, error), du, da func([]byte) (*T, error)) {
	t.Helper()
	for i, w := range []struct {
		wire string
		enc  func() ([]byte, error)
		dec  func([]byte) (*T, error)
	}{{uper, eu, du}, {aper, ea, da}} {
		buf, err := w.enc()
		if err != nil || fmt.Sprintf("%x", buf) != w.wire {
			t.Fatalf("%v (%d): got %x (%v), want %s", value, i, buf, err, w.wire)
		}
		got, err := w.dec(buf)
		if err != nil || *got != value {
			t.Fatalf("%v (%d): decoded %v (%v)", value, i, got, err)
		}
	}
}

func TestTimeRows(t *testing.T) {
	{
		v := tm.TrDatesVector{Value: "1985-04-12"}
		timeRow(t, v, "bb0d60", "80ec3580", v.EncodeUPER, v.Encode, tm.DecodeUPERTrDatesVector, tm.DecodeTrDatesVector)
	}
	{
		v := tm.TrCenturyVector{Value: "-05C"}
		timeRow(t, v, "01fb", "01fb", v.EncodeUPER, v.Encode, tm.DecodeUPERTrCenturyVector, tm.DecodeTrCenturyVector)
	}
	{
		v := tm.TrClockVector{Value: "15:27:46"}
		timeRow(t, v, "7b7700", "7b7700", v.EncodeUPER, v.Encode, tm.DecodeUPERTrClockVector, tm.DecodeTrClockVector)
	}
	{
		v := tm.TrZonedVector{Value: "10:15:30.001-12"}
		timeRow(t, v, "51ef001700", "51ef00000170", v.EncodeUPER, v.Encode, tm.DecodeUPERTrZonedVector, tm.DecodeTrZonedVector)
	}
	{
		v := tm.TrStampVector{Value: "1985-04-12T10:15:30"}
		timeRow(t, v, "bb0d6a3de0", "80ec35a8f780", v.EncodeUPER, v.Encode, tm.DecodeUPERTrStampVector, tm.DecodeTrStampVector)
	}
	{
		v := tm.TrSpanVector{Value: "P1Y6M"}
		timeRow(t, v, "c004c0", "c004c0", v.EncodeUPER, v.Encode, tm.DecodeUPERTrSpanVector, tm.DecodeTrSpanVector)
	}
	{
		v := tm.TrEveryVector{Value: "R5/1985-04-12/1985-04-20"}
		timeRow(t, v, "8082dd86bbb0e6", "80010580ec35c0ec3980", v.EncodeUPER, v.Encode, tm.DecodeUPERTrEveryVector, tm.DecodeTrEveryVector)
	}
	{
		v := tm.TrAnythingVector{Value: "15:27:46+15"}
		timeRow(t, v, "59eddc78", "59eddc78", v.EncodeUPER, v.Encode, tm.DecodeUPERTrAnythingVector, tm.DecodeTrAnythingVector)
	}
	{
		v := tm.TrAnythingVector{Value: "R5/P1Y6M"}
		timeRow(t, v, "ba020b800980", "ba0105c004c0", v.EncodeUPER, v.Encode, tm.DecodeUPERTrAnythingVector, tm.DecodeTrAnythingVector)
	}
}

func TestTimeMessage(t *testing.T) {
	v := tm.NewTrMessage()
	v.When = "1985-04-12T10:15:30"
	every := tm.TrEvery("R5/1985-04-12/1985-04-20")
	zone := tm.TrZoned("10:15:30.001-12")
	for _, withExt := range []bool{false, true} {
		v.Every, v.Zone = nil, nil
		if withExt {
			v.Every, v.Zone = &every, &zone
		}
		for _, aligned := range []bool{false, true} {
			encode, decode := v.EncodeUPER, tm.DecodeUPERTrMessage
			if aligned {
				encode, decode = v.Encode, tm.DecodeTrMessage
			}
			v.Note = tm.TrMessageNoteDefault
			short, err := encode()
			if err != nil {
				t.Fatal(err)
			}
			v.Note = "15:27:46+00"
			long, err := encode()
			if err != nil || reflect.DeepEqual(short, long) {
				t.Fatalf("a different value was encoded as the DEFAULT: %x %x (%v)", short, long, err)
			}
			got, err := decode(long)
			if err != nil || !reflect.DeepEqual(got, v) {
				t.Fatalf("%#v (%v)", got, err)
			}
			v.Note = tm.TrMessageNoteDefault
			got, err = decode(short)
			if err != nil || !reflect.DeepEqual(got, v) {
				t.Fatalf("DEFAULT: %#v (%v)", got, err)
			}
		}
	}
	if _, err := (&tm.TrDatesVector{Value: "1985-04"}).Encode(); err == nil {
		t.Fatal("a value outside the settings was encoded")
	}
	if _, err := (&tm.TrDatesVector{Value: "1985-02-31"}).Encode(); err == nil {
		t.Fatal("an invalid date was encoded")
	}
	if _, err := tm.DecodeTrDatesVector([]byte{0x80, 0xec, 0x1f, 0}); err == nil {
		t.Fatal("accepted February 31 from APER")
	}
	if _, err := tm.DecodeUPERTrAnythingVector([]byte{0x5c, 0x04, 0xff, 0xff, 0xff, 0xff}); err == nil {
		t.Fatal("accepted a number-of-digits of 2 to the 32nd")
	}
	ev := tm.TrTagged{Id: "15:27:46+01"}
	n := int64(7)
	ev.Value = tm.TrTaggedValue{Present: tm.TrTaggedValuePrINTEGER, INTEGER: &n}
	wire, err := ev.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	back, err := tm.DecodeUPERTrTagged(wire)
	if err != nil || !reflect.DeepEqual(back, &ev) {
		t.Fatalf("TIME object-set key: %#v (%v)", back, err)
	}
}

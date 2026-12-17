package e2e

import (
	"bytes"
	"testing"

	dtt "asn1cgo.test/go/definedtimetypes"
	dt "asn1cgo.test/go/definedtimeuse"
)

// The types of DefinedTimeTypes (X.680 Annex B) give the bytes of a TIME
// written with the same SETTINGS in UPER and APER, and decode back (JER:
// 804_defined_time_jer_test.go).

type dtCodec struct {
	name string
	enc  func() ([]byte, error)
	encL func() ([]byte, error)
}

func dtSame(t *testing.T, what string, cs []dtCodec) {
	t.Helper()
	for _, c := range cs {
		a, err := c.enc()
		if err != nil {
			t.Fatalf("%s %s: %v", what, c.name, err)
		}
		b, err := c.encL()
		if err != nil {
			t.Fatalf("%s %s (local): %v", what, c.name, err)
		}
		if !bytes.Equal(a, b) {
			t.Fatalf("%s %s: Annex B type %x, local type %x", what, c.name, a, b)
		}
	}
}

func TestDefinedTimeTypes(t *testing.T) {
	for _, v := range []string{"10:15Z", "00:00Z", "23:59Z"} {
		a := dt.DtMinutes{Value: dtt.MINUTESUTC(v)}
		l := dt.DtMinutesLocal{Value: v}
		dtSame(t, v, []dtCodec{{"UPER", a.EncodeUPER, l.EncodeUPER}, {"APER", a.Encode, l.Encode}})
		b, _ := a.EncodeUPER()
		got, err := dt.DecodeUPERDtMinutes(b)
		if err != nil || *got != a {
			t.Fatalf("%s: decoded %v (%v)", v, got, err)
		}
	}
	if b, err := (&dt.DtMinutes{Value: "10:15:00Z"}).EncodeUPER(); err == nil {
		t.Fatalf("10:15:00Z is no MINUTES-UTC value, encoded %x", b)
	}
	// MINUTES-UTC is one row of X.691 Table 2: hours (5 bits), minutes (6 bits).
	if b, _ := (&dt.DtMinutes{Value: "10:15Z"}).EncodeUPER(); !bytes.Equal(b, []byte{0x51, 0xe0}) {
		t.Fatalf("10:15Z: UPER %x, want 51e0", b)
	}
	for _, v := range []string{"-0044", "+12345"} {
		a := dt.DtYear{Value: dtt.ANYYEAR(v)}
		l := dt.DtYearLocal{Value: v}
		dtSame(t, v, []dtCodec{{"UPER", a.EncodeUPER, l.EncodeUPER}, {"APER", a.Encode, l.Encode}})
		b, _ := a.Encode()
		got, err := dt.DecodeDtYear(b)
		if err != nil || *got != a {
			t.Fatalf("%s: decoded %v (%v)", v, got, err)
		}
	}
	for _, v := range []string{"1985-04-12", "1581-12-31"} {
		a := dt.DtDay{Value: dtt.YEARMONTHDAY(v)}
		l := dt.DtDayLocal{Value: v}
		dtSame(t, v, []dtCodec{{"UPER", a.EncodeUPER, l.EncodeUPER}, {"APER", a.Encode, l.Encode}})
		b, _ := a.Encode()
		got, err := dt.DecodeDtDay(b)
		if err != nil || *got != a {
			t.Fatalf("%s: decoded %v (%v)", v, got, err)
		}
	}
	{
		v := "10:15:30.001"
		a := dt.DtFraction{Value: dtt.SECONDSANDFRACTION(v)}
		l := dt.DtFractionLocal{Value: v}
		dtSame(t, v, []dtCodec{{"UPER", a.EncodeUPER, l.EncodeUPER}, {"APER", a.Encode, l.Encode}})
	}
	{
		v := "R5/P1D"
		a := dt.DtRecurring{Value: dtt.RECDURATIONINTERVAL(v)}
		l := dt.DtRecurringLocal{Value: v}
		dtSame(t, v, []dtCodec{{"UPER", a.EncodeUPER, l.EncodeUPER}, {"APER", a.Encode, l.Encode}})
	}
}

func TestDefinedTimeTypesMessage(t *testing.T) {
	day := dtt.YEARMONTHDAY("1985-04-12")
	m := dt.NewDtMessage()
	m.At = "10:15Z"
	m.Day = &day
	if m.Year != "-0044" {
		t.Fatalf("DEFAULT of year: %q", m.Year)
	}
	for _, c := range []struct {
		name string
		enc  func() ([]byte, error)
		dec  func([]byte) (*dt.DtMessage, error)
	}{{"UPER", m.EncodeUPER, dt.DecodeUPERDtMessage}, {"APER", m.Encode, dt.DecodeDtMessage}} {
		b, err := c.enc()
		if err != nil {
			t.Fatalf("%s: %v", c.name, err)
		}
		got, err := c.dec(b)
		if err != nil || got.At != m.At || got.Day == nil || *got.Day != day || got.Year != m.Year {
			t.Fatalf("%s: decoded %+v (%v)", c.name, got, err)
		}
	}
	u := dt.DtUsesYear{Y: 1985}
	b, err := u.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	if got, err := dt.DecodeUPERDtUsesYear(b); err != nil || *got != u {
		t.Fatalf("YEAR of this module: %v (%v)", got, err)
	}
}

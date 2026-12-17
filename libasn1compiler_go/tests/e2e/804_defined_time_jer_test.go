package e2e

import (
	"bytes"
	"testing"

	dtt "asn1cgo.test/go/definedtimetypes"
	dt "asn1cgo.test/go/definedtimeuse"
)

// JER of the types of DefinedTimeTypes (X.680 Annex B): the text of a TIME
// written with the same SETTINGS.
func TestDefinedTimeTypesJER(t *testing.T) {
	type pair struct{ a, l func() ([]byte, error) }
	min, minL := dt.DtMinutes{Value: "10:15Z"}, dt.DtMinutesLocal{Value: "10:15Z"}
	yr, yrL := dt.DtYear{Value: "-0044"}, dt.DtYearLocal{Value: "-0044"}
	day, dayL := dt.DtDay{Value: "1581-12-31"}, dt.DtDayLocal{Value: "1581-12-31"}
	fr, frL := dt.DtFraction{Value: "10:15:30.001"}, dt.DtFractionLocal{Value: "10:15:30.001"}
	rec, recL := dt.DtRecurring{Value: "R5/P1D"}, dt.DtRecurringLocal{Value: "R5/P1D"}
	for i, p := range []pair{{min.EncodeJER, minL.EncodeJER}, {yr.EncodeJER, yrL.EncodeJER},
		{day.EncodeJER, dayL.EncodeJER}, {fr.EncodeJER, frL.EncodeJER}, {rec.EncodeJER, recL.EncodeJER}} {
		a, err := p.a()
		if err != nil {
			t.Fatalf("%d: %v", i, err)
		}
		b, err := p.l()
		if err != nil || !bytes.Equal(a, b) {
			t.Fatalf("%d: Annex B type %s, local type %s (%v)", i, a, b, err)
		}
	}
	b, _ := day.EncodeJER()
	if got, err := dt.DecodeJERDtDay(b); err != nil || *got != day {
		t.Fatalf("DtDay: decoded %v (%v)", got, err)
	}
	d := dtt.YEARMONTHDAY("1985-04-12")
	m := dt.NewDtMessage()
	m.At, m.Day = "10:15Z", &d
	b, err := m.EncodeJER()
	if err != nil {
		t.Fatal(err)
	}
	got, err := dt.DecodeJERDtMessage(b)
	if err != nil || got.At != m.At || got.Day == nil || *got.Day != d || got.Year != m.Year {
		t.Fatalf("DtMessage %s: decoded %+v (%v)", b, got, err)
	}
}

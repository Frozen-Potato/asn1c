package e2e

import (
	"fmt"
	"reflect"
	"testing"

	tm "asn1cgo.test/go/timewire"
)

func timeVector[T comparable](t *testing.T, value T, wire string, encode func() ([]byte, error), decode func([]byte) (*T, error)) {
	t.Helper()
	buf, err := encode()
	if err != nil || fmt.Sprintf("%x", buf) != wire {
		t.Fatalf("%v: got %x (%v), want %s", value, buf, err, wire)
	}
	got, err := decode(buf)
	if err != nil || *got != value {
		t.Fatalf("%v: decoded %v (%v)", value, got, err)
	}
	t.Logf("%v %x", value, buf)
}

func TestUsefulTimeVectors(t *testing.T) {
	for _, row := range []struct {
		value tm.Calendar
		u, a  string
	}{
		{"1985-04-12", "bb0d60", "80ec3580"},
		{"2010-01-01", "1400", "1400"},
		{"2300-01-01", "c0823f0000", "c00208fc0000"},
	} {
		v := tm.DateVector{Value: row.value}
		timeVector(t, v, row.u, v.EncodeUPER, tm.DecodeUPERDateVector)
		timeVector(t, v, row.a, v.Encode, tm.DecodeDateVector)
	}
	clock := tm.ClockVector{Value: "15:27:46"}
	timeVector(t, clock, "7b7700", clock.EncodeUPER, tm.DecodeUPERClockVector)
	timeVector(t, clock, "7b7700", clock.Encode, tm.DecodeClockVector)
	stamp := tm.StampVector{Value: "1985-04-12T10:15:30"}
	timeVector(t, stamp, "bb0d6a3de0", stamp.EncodeUPER, tm.DecodeUPERStampVector)
	timeVector(t, stamp, "80ec35a8f780", stamp.Encode, tm.DecodeStampVector)
	for _, row := range []struct {
		value tm.Interval
		u, a  string
	}{
		{"P1Y6M", "c004c0", "c004c0"},
		{"PT72H", "0880a400", "08800148"},
		{"PT1.5S", "03020028", "0302000005"},
	} {
		v := tm.DurationVector{Value: row.value}
		timeVector(t, v, row.u, v.EncodeUPER, tm.DecodeUPERDurationVector)
		timeVector(t, v, row.a, v.Encode, tm.DecodeDurationVector)
	}
}

func TestUsefulTimePayload(t *testing.T) {
	clock := tm.ClockFace("23:59:60")
	stamp := tm.Timestamp("1985-04-12T24:00:00")
	v := tm.NewPayload()
	v.Start, v.Clock, v.Stamp = "1985-04-12", &clock, &stamp

	for _, aligned := range []bool{false, true} {
		encode := v.EncodeUPER
		decode := tm.DecodeUPERPayload
		if aligned {
			encode, decode = v.Encode, tm.DecodePayload
		}
		v.Elapsed = tm.PayloadElapsedDefault
		omitted, err := encode()
		if err != nil {
			t.Fatal(err)
		}
		v.Elapsed = "PT0H1,50S"
		same, err := encode()
		if err != nil || string(same) != string(omitted) {
			t.Fatalf("equivalent DEFAULT: %x, want %x (%v)", same, omitted, err)
		}
		got, err := decode(omitted)
		v.Elapsed = tm.PayloadElapsedDefault
		if err != nil || !reflect.DeepEqual(got, v) {
			t.Fatalf("omitted DEFAULT: %#v (%v)", got, err)
		}
		v.Elapsed = "PT1234567890123456789012345678901234567890.1234567890123456789012345678901234567890S"
		present, err := encode()
		if err != nil {
			t.Fatal(err)
		}
		got, err = decode(present)
		if err != nil || !reflect.DeepEqual(got, v) {
			t.Fatalf("present DEFAULT member: %#v (%v)", got, err)
		}
	}

	integer := int64(17)
	ev := tm.TimeEvent{
		Id: "1985-04-12",
		Value: tm.TimeEventValue{
			Present: tm.TimeEventValuePrINTEGER,
			INTEGER: &integer,
		},
	}
	wire, err := ev.Encode()
	if err != nil {
		t.Fatal(err)
	}
	event, err := tm.DecodeTimeEvent(wire)
	if err != nil || !reflect.DeepEqual(event, &ev) {
		t.Fatalf("DATE object-set key: %#v (%v)", event, err)
	}
	if _, err := tm.DecodeDateVector([]byte{0x80, 0xec, 0x1f, 0}); err == nil {
		t.Fatal("accepted February 31 from APER")
	}
	if _, err := (&tm.DateVector{Value: "1985-02-31"}).Encode(); err == nil {
		t.Fatal("encoded an invalid DATE")
	}
}

package e2e

import (
	"testing"

	rt "github.com/Frozen-Potato/asn1c/libasn1compiler_go/rt/go/rt"

	ue "asn1cgo.test/go/moduleunknownenumeration"
)

// Copied into the generated module by tests/run-e2e.sh
// (run_unknown_enumeration).

// Row 1094: a value of a newer version does not refuse the message.
func TestUnknownEnumeration(t *testing.T) {
	in := &ue.NewMsg{E: 9, N: 7}
	check := func(name string, m *ue.OldMsg, err error, want ue.OldKind) {
		t.Helper()
		if err != nil {
			t.Fatalf("%s: %v", name, err)
		}
		if m.E != want || m.N != 7 {
			t.Errorf("%s: got %d, %d", name, m.E, m.N)
		}
	}
	b, err := in.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	m, err := ue.DecodeUPEROldMsg(b)
	check("UPER", m, err, rt.EnumeratedUnknown)
	if b, err := m.EncodeUPER(); err == nil {
		t.Errorf("UPER took the unknown value: %x", b)
	}
	if b, err := m.Encode(); err == nil {
		t.Errorf("APER took the unknown value: %x", b)
	}
	if b, err = in.EncodeJER(); err != nil {
		t.Fatal(err)
	}
	m, err = ue.DecodeJEROldMsg(b)
	check("JER", m, err, rt.EnumeratedUnknown)
	if b, err = in.Encode(); err != nil {
		t.Fatal(err)
	}
	m, err = ue.DecodeOldMsg(b)
	check("APER", m, err, rt.EnumeratedUnknown)
}

// Rows 1091, 1093: an extension value is signed (X.691 13.1).
func TestNegativeExtensionValue(t *testing.T) {
	b := []byte{0x80, 0xff, 0x80}
	if v, err := ue.DecodeUPERPlain(b); err == nil {
		t.Errorf("Plain: -1 read as %d", *v)
	}
	v, err := ue.DecodeUPERListed(b)
	if err != nil || *v != -1 {
		t.Fatalf("Listed: %v, %v", v, err)
	}
	if c, err := v.EncodeUPER(); err != nil || string(c) != string(b) {
		t.Errorf("Listed: %x, %v", c, err)
	}
}

// Row 1102: a value matches its PATTERN.
func TestPattern(t *testing.T) {
	for s, valid := range map[string]bool{"2026-01": true, "2026-1x": false, "x2026-01": false} {
		b, err := (&ue.Pat{P: s}).Encode()
		if (err == nil) != valid {
			t.Errorf("%q: %x, %v", s, b, err)
		}
	}
}

package modulescopednames

import (
	"bytes"
	"testing"
)

// A value set or value name means what it means in the module which has it.
// The octets are those of the C encoder (check-2442).
func TestScopedNames(t *testing.T) {
	round := func(what string, in []byte, decode func([]byte) ([]byte, error)) {
		if out, err := decode(in); err != nil || !bytes.Equal(out, in) {
			t.Errorf("%s %x: %x, %v", what, in, out, err)
		}
	}
	a := func(in []byte) ([]byte, error) {
		v, err := DecodeUPERA(in)
		if err != nil {
			return nil, err
		}
		return v.EncodeUPER()
	}
	round("A", []byte{0x01, 0x06, 0x01, 0x64}, a)       // 150
	round("A", []byte{0x01, 0x07, 0x02, 0x48, 0x00}, a) // 1, 150, 150
	round("A", []byte{0x01, 0x04, 0x02, 0x49, 0x00}, a) // 1, 150, 300
	round("B", []byte{0x46, 0xe4}, func(in []byte) ([]byte, error) {
		v, err := DecodeUPERB(in)
		if err != nil {
			return nil, err
		}
		return v.EncodeUPER()
	})

	// D ::= INTEGER (T), T of 100..200
	for _, c := range []struct {
		v  D
		ok bool
	}{{100, true}, {150, true}, {1, false}} {
		out, err := c.v.EncodeUPER()
		if (err == nil) != c.ok {
			t.Errorf("D %d: %x, %v", c.v, out, err)
		}
	}
	d := D(150)
	if out, err := d.EncodeUPER(); err != nil || !bytes.Equal(out, []byte{0x64}) {
		t.Errorf("D 150: %x, %v", out, err)
	}
	e := E(7)
	if out, err := e.EncodeUPER(); err != nil || !bytes.Equal(out, []byte{0x00}) {
		t.Errorf("E 7: %x, %v", out, err)
	}

	// object sets written in place in table constraints
	for _, c := range []struct {
		v  F
		ok bool
	}{
		{F{I: 31, J: 31, K: 33, L: 31}, true},
		{F{I: 32, J: 31, K: 34, L: 99}, true},
		{F{I: 33, J: 31, K: 33, L: 31}, false},
		{F{I: 31, J: 32, K: 33, L: 31}, false},
		{F{I: 31, J: 31, K: 31, L: 31}, false},
	} {
		out, err := c.v.EncodeUPER()
		if (err == nil) != c.ok {
			t.Errorf("F %+v: %x, %v", c.v, out, err)
		}
	}
}

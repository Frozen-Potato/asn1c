// KNOWN-ISSUES row 815: WITH COMPONENTS of a type taken from a class field
// is checked by Encode and Decode as on a type reference (X.680 51.8); values
// of the subtype, extension additions and values of an extensible constraint
// stay accepted. The table is that of check-2297 (C).
package e2e

import (
	"testing"

	m "asn1cgo.test/go/mod2296v"
)

func Test2296DefinedInner(t *testing.T) {
	yes, three := true, int64(3)
	values := []m.Rec2296{{X: 7}, {X: 8}, {X: 25}, {X: 7, Y: &yes},
		{X: 7, Z: &three}, {X: 8, Z: &three}}
	for i, v := range values {
		all := m.RS2296(v) // accepts every value of the table
		aper, err := all.Encode()
		if err != nil {
			t.Fatal(err)
		}
		uper, err := all.EncodeUPER()
		if err != nil {
			t.Fatal(err)
		}
		check := func(name string, ok bool, enc func() ([]byte, error),
			dec func() error, want []byte) {
			t.Helper()
			out, err := enc()
			if (err == nil) != ok || ok && string(out) != string(want) {
				t.Errorf("%s value %d encode: %x %v", name, i, out, err)
			}
			if err := dec(); (err == nil) != ok {
				t.Errorf("%s value %d decode: %v", name, i, err)
			}
		}
		{
			p := m.DP2296(v)
			ok := [...]bool{true, false, false, true, true, false}[i]
			check("DP2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeDP2296(aper)
				return err
			}, aper)
			check("DP2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERDP2296(uper)
				return err
			}, uper)
		}
		{
			p := m.RP2296(v)
			ok := [...]bool{true, false, false, true, true, false}[i]
			check("RP2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeRP2296(aper)
				return err
			}, aper)
			check("RP2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERRP2296(uper)
				return err
			}, uper)
		}
		{
			p := m.DF2296(v)
			ok := [...]bool{false, false, false, false, true, false}[i]
			check("DF2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeDF2296(aper)
				return err
			}, aper)
			check("DF2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERDF2296(uper)
				return err
			}, uper)
		}
		{
			p := m.RF2296(v)
			ok := [...]bool{false, false, false, false, true, false}[i]
			check("RF2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeRF2296(aper)
				return err
			}, aper)
			check("RF2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERRF2296(uper)
				return err
			}, uper)
		}
		{
			p := m.DE2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("DE2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeDE2296(aper)
				return err
			}, aper)
			check("DE2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERDE2296(uper)
				return err
			}, uper)
		}
		{
			p := m.RE2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("RE2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeRE2296(aper)
				return err
			}, aper)
			check("RE2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERRE2296(uper)
				return err
			}, uper)
		}
		{
			p := m.DS2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("DS2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeDS2296(aper)
				return err
			}, aper)
			check("DS2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERDS2296(uper)
				return err
			}, uper)
		}
		{
			p := m.RS2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("RS2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeRS2296(aper)
				return err
			}, aper)
			check("RS2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERRS2296(uper)
				return err
			}, uper)
		}
		{
			p := m.DA2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("DA2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeDA2296(aper)
				return err
			}, aper)
			check("DA2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERDA2296(uper)
				return err
			}, uper)
		}
		{
			p := m.RA2296(v)
			ok := [...]bool{true, true, true, true, true, true}[i]
			check("RA2296 APER", ok, p.Encode, func() error {
				_, err := m.DecodeRA2296(aper)
				return err
			}, aper)
			check("RA2296 UPER", ok, p.EncodeUPER, func() error {
				_, err := m.DecodeUPERRA2296(uper)
				return err
			}, uper)
		}
	}
}

// KNOWN-ISSUES row 802: two modules that each define a type of one name,
// written CL.&field, have two types of their own. The octets are those of
// X.691 worked by hand, which the C code of the modules gives too
// (check-2262).
package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	a "asn1cgo.test/go/mod2262a"
	b "asn1cgo.test/go/mod2262b"
	c "asn1cgo.test/go/mod2262c"
)

type pdu2262 interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func check2262[T pdu2262](t *testing.T, v T, aper, uper string,
	decode, decodeUPER func([]byte) (T, error)) {
	t.Helper()
	for _, x := range []struct {
		want   string
		enc    func() ([]byte, error)
		decode func([]byte) (T, error)
	}{{aper, v.Encode, decode}, {uper, v.EncodeUPER, decodeUPER}} {
		out, err := x.enc()
		if err != nil {
			t.Errorf("%T: %v", v, err)
			continue
		}
		if hex.EncodeToString(out) != x.want {
			t.Errorf("%T: %x, C %s", v, out, x.want)
		}
		back, err := x.decode(out)
		if err != nil || !reflect.DeepEqual(back, v) {
			t.Errorf("%T: decoded %+v from %x: %v", v, back, out, err)
		}
	}
}

func TestClassFieldTypesOfOneName(t *testing.T) {
	check2262(t, &c.Pairs2262{
		A: a.Mod2262AKey2262(3), B: b.Mod2262BKey2262(1000),
		X: a.Mod2262AHue2262(1), Y: b.Mod2262BHue2262(2),
		M: a.Mod2262ABlend2262(9), N: b.Mod2262BBlend2262(5),
	}, "c003e8d20005", "fe8d2028", c.DecodePairs2262, c.DecodeUPERPairs2262)
	check2262(t, &c.Loads2262{
		S: a.Mod2262ALoad2262{M: a.Mod2262ALoad2262M(1), L: a.Mod2262ALoad2262L{5}},
		T: b.Mod2262BLoad2262{M: 100, N: true},
	}, "8001b920", "80dc90", c.DecodeLoads2262, c.DecodeUPERLoads2262)
}

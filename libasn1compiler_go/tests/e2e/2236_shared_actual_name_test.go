// KNOWN-ISSUES row 668: instances of one template in three modules, whose
// actual parameters have the same generated names. Each instance has the type
// of the actual written in its own module. The octets are those of the C code
// of the module (its converter, -iper and -iaper).
package e2e

import (
	"encoding/hex"
	"reflect"
	"testing"

	sa "asn1cgo.test/go/modulesharedactual"
	far "asn1cgo.test/go/modulesharedactualfar"
	third "asn1cgo.test/go/modulesharedactualthird"
	use "asn1cgo.test/go/modulesharedactualuse"
)

type saPDU interface {
	Encode() ([]byte, error)
	EncodeUPER() ([]byte, error)
}

func saCheck[T saPDU](t *testing.T, v T, uper, aper string,
	decodeUPER, decode func([]byte) (T, error)) {
	t.Helper()
	for _, c := range []struct {
		want   string
		enc    func() ([]byte, error)
		decode func([]byte) (T, error)
	}{{uper, v.EncodeUPER, decodeUPER}, {aper, v.Encode, decode}} {
		b, err := c.enc()
		if err != nil {
			t.Errorf("%T: %v", v, err)
			continue
		}
		if got := hex.EncodeToString(b); got != c.want {
			t.Errorf("%T: %s, C %s", v, got, c.want)
		}
		w, _ := hex.DecodeString(c.want)
		back, err := c.decode(w)
		if err != nil {
			t.Errorf("%T: %s: %v", v, c.want, err)
		} else if !reflect.DeepEqual(back, v) {
			t.Errorf("%T: %s: decoded %+v, want %+v", v, c.want, back, v)
		}
	}
}

func saFar() *far.SaX {
	return &far.SaX{
		M: use.SaTP5{A: 1, B: 200},
		N: use.ModuleSharedActualUseActual91{X: 200},
		O: use.SaTP7{A: 1, B: use.SaTP8{A: 2, B: 500}},
		P: &third.SaTP9{A: 1, B: -5},
		Q: third.ModuleSharedActualThirdActual91{X: true},
		R: far.SaXR{{X: 100}, {X: 255}},
		S: use.ModuleSharedActualUseActual91{X: 7},
		T: far.SaTP10{A: 1, B: 8},
	}
}

func TestSharedActualName(t *testing.T) {
	saCheck(t, &sa.SaA{A: 1, B: 3},
		"0101c0", "0101c0",
		sa.DecodeUPERSaA, sa.DecodeSaA)
	saCheck(t, &sa.SaH{A: 1, B: true},
		"010180", "010180",
		sa.DecodeUPERSaH, sa.DecodeSaH)
	saCheck(t, &sa.SaWA{X: 3},
		"c0", "c0",
		sa.DecodeUPERSaWA, sa.DecodeSaWA)
	saCheck(t, &sa.SaNA{A: 1, B: sa.SaTP3{A: 2, B: 7}},
		"01010102e0", "01010102e0",
		sa.DecodeUPERSaNA, sa.DecodeSaNA)
	saCheck(t, &sa.SaFA{I: sa.SaTP4{A: 1, B: "abcd"}},
		"0101f0e2c790", "0101c061626364",
		sa.DecodeUPERSaFA, sa.DecodeSaFA)
	saCheck(t, &use.SaI{A: 1, B: -300},
		"010102fed4", "010102fed4",
		use.DecodeUPERSaI, use.DecodeSaI)
	saCheck(t, &use.SaFB{I: use.SaTP11{A: 1, B: "abcdefgh"}},
		"010107c38b1e4cb9b3e8", "0101076162636465666768",
		use.DecodeUPERSaFB, use.DecodeSaFB)
	saCheck(t, saFar(),
		"8080e464008080813e8020210264ff07010140",
		"800101c8c80101010201f40101080264ff07010140",
		far.DecodeUPERSaX, far.DecodeSaX)
}

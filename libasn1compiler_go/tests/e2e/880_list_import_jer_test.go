package e2e

import (
	"testing"

	a880 "asn1cgo.test/go/g880al"
	i880 "asn1cgo.test/go/g880inst"
	o880 "asn1cgo.test/go/g880one"
	h880 "asn1cgo.test/go/g880three"
)

// Row 451: the JER round trip (built only with -gen-JER).
func TestImportElemJER(t *testing.T) {
	l1, ae, al := o880.G880L1(list880B(0, 255)), a880.G880AEGreen, a880.G880AL(list880B(6, 7))
	homeJerRT(t, "880/L1", &l1, o880.DecodeJERG880L1)
	homeJerRT(t, "880/M3", val880M3(), h880.DecodeJERG880M3)
	homeJerRT(t, "880/AE", &ae, a880.DecodeJERG880AE)
	homeJerRT(t, "880/AL", &al, a880.DecodeJERG880AL)
	homeJerRT(t, "880/M6", val880M6(), i880.DecodeJERG880M6)
}

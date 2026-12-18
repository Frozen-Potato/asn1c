package e2e

import (
	"testing"

	u885 "asn1cgo.test/go/g885use"
)

// Row 452: the JER round trip (built only with -gen-JER).
func TestHeaderRingJER(t *testing.T) {
	homeJerRT(t, "885/Top", val885Top(), u885.DecodeJERG885Top)
	homeJerRT(t, "885/Deep", val885Deep(), u885.DecodeJERG885Deep)
	homeJerRT(t, "885/Many", val885Many(), u885.DecodeJERG885Many)
}

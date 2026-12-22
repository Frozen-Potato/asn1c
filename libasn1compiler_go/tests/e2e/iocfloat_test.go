// A REAL held in a C float and an INTEGER held unsigned, written directly in
// information objects (tests/e2e/iocfloat.asn): the C table that selects the
// decoder names the descriptor of the member, so the value comes back. Copied
// into the generated module by tests/run-e2e.sh together with seqof_test.go
// (siCase helpers), bits_test.go (bsXML) and default_test.go (the converter).
package e2e

import (
	"bytes"
	"encoding/hex"
	"testing"

	iof "asn1cgo.test/go/iocfloat"
)

func TestIocFloatRoundTrip(t *testing.T) {
	bin := converter(t)
	add := func(name, aper, alt string, id int64, v iof.FloatIE) {
		xer := "<FloatIE><id>" + itoa(id) + "</id><value>" + alt + "</value></FloatIE>"
		c := siMk(name, "FloatIE", xer, &v, iof.DecodeFloatIE)
		b, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", name, err)
			return
		}
		if got := hex.EncodeToString(b); got != aper {
			t.Errorf("%s: APER %s, want %s", name, got, aper)
		}
		if err := c.dec(b); err != nil {
			t.Errorf("%s: decode % x: %v", name, b, err)
		}
		if re, ok := siConv(t, bin, c, b, "-iaper", "-oaper"); ok && !bytes.Equal(re, b) {
			t.Errorf("%s: C APER re-encode % x != Go % x", name, re, b)
		}
		if x, ok := siConv(t, bin, c, b, "-iaper", "-oxer"); ok && bsXML(x) != xer {
			t.Errorf("%s: C XER = %s, want %s", name, bsXML(x), xer)
		}
	}

	add("float", "01040380ff03", "<REAL>1.5</REAL>", 1, iof.NewFloatIEId1(1.5))
	add("unsigned", "0205c0ffffffff", "<INTEGER>4294967295</INTEGER>", 2,
		iof.NewFloatIEId2(4294967295))
}

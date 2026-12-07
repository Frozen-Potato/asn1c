package e2e

import "encoding/hex"

// The encodings of Wrap values of the newer module version
// (tests/e2e/cunknown-peer.asn) whose Msg is one of the alternatives c, d
// and e that cunknown.asn does not know: cunknown_peer_test.go checks the
// peer still encodes them so, cunknown_test.go decodes them with
// -fopen-type-unknown and cunknown_plain_test.go without it.
type cuVector struct{ aper, uper, jer []byte }

func cuHex(s string) []byte {
	b, err := hex.DecodeString(s)
	if err != nil {
		panic(err)
	}
	return b
}

var cuVectors = map[string]cuVector{
	// c BOOLEAN: the first extension addition (index 0)
	"c": {
		cuHex("b000018080"),
		cuHex("b0003010"),
		[]byte(`{"x":5,"m":{"c":true},"y":true}`),
	},
	// d OCTET STRING (index 1)
	"d": {
		cuHex("b020040301020380"),
		cuHex("b0208060204070"),
		[]byte(`{"x":5,"m":{"d":"010203"},"y":true}`),
	},
	// e SEQUENCE (index 2)
	"e": {
		cuHex("b040045402686980"),
		cuHex("b0408a809a1a50"),
		[]byte(`{"x":5,"m":{"e":{"p":42,"q":"hi"}},"y":true}`),
	},
}

// Fixed of the newer version with its alternative c: the old Fixed has no
// extension marker and refuses it.
var cuFixedJER = []byte(`{"c":true}`)

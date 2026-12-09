package e2e

import "encoding/hex"

// The encodings of values of the newer module version
// (tests/e2e/gounknown-peer.asn, id 4) that gounknown.asn does not know:
// gounknown_peer_test.go checks the peer still encodes them so, and
// gounknown_test.go decodes them with -fopen-type-unknown.
type guVector struct{ aper, uper, jer []byte }

func guHex(s string) []byte {
	b, err := hex.DecodeString(s)
	if err != nil {
		panic(err)
	}
	return b
}

var guVectors = map[string]guVector{
	// id 4 in the group with its criticality and open type
	"same": {
		guHex("c040050004800180"),
		guHex("c041400120180000"),
		[]byte(`{"a":true,"gid":4,"gprio":"notify","gval":true}`),
	},
	// id 4 in the root, the open type in the group
	"root": {
		guHex("80000401020180"),
		guHex("8002008100c000"),
		[]byte(`{"rid":4,"rval":true}`),
	},
	// the open type in the root, id 4 in the group
	"back": {
		guHex("80018001020004"),
		guHex("80c00081000200"),
		[]byte(`{"bval":true,"bid":4}`),
	},
	// an inline SEQUENCE
	"iseq": {
		guHex("800004800180"),
		guHex("8002403000"),
		[]byte(`{"a":true,"inner":{"iid":4,"iprio":"notify","ival":true}}`),
	},
	// the id in an inline SEQUENCE, named by a dotted path
	"dot": {
		guHex("8000040180"),
		guHex("800200c000"),
		[]byte(`{"a":true,"n":{"did":4},"dval":true}`),
	},
	// a list of open types, the id 4 in the SEQUENCE (the SET OF is sorted)
	"list": {
		guHex("00040201000180"),
		guHex("00040201000180"),
		[]byte(`{"lid":4,"lvals":[true,false]}`),
	},
	// an open type alternative of a CHOICE, the id 4 in the SEQUENCE
	"choice": {
		guHex("0004000180"),
		guHex("000400c000"),
		[]byte(`{"cid":4,"cval":{"v":true}}`),
	},
}

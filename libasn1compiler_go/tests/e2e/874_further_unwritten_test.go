package e2e

import (
	"testing"

	fu "asn1cgo.test/go/modulefurtherunwritten"
)

// Row 874: the Go API refuses what the further table constraints of
// tests/e2e/874-further-unwritten.asn do not permit, as C does (the values of
// test 2874). Copied into the generated module by tests/run-e2e.sh
// (run_further_unwritten).

func decodeAll[P interface{ Encode() ([]byte, error) }](
	f func([]byte) (P, error)) func([]byte) error {
	return func(in []byte) error {
		p, err := f(in)
		if err == nil {
			_, err = p.Encode()
		}
		return err
	}
}

func TestFurtherUnwritten(t *testing.T) {
	decoders := map[string]func([]byte) error{
		"SimpleV": decodeAll(fu.DecodeJERSimpleV),
		"RelatedV": decodeAll(fu.DecodeJERRelatedV),
		"RelatedS": decodeAll(fu.DecodeJERRelatedS),
		"RelatedT": decodeAll(fu.DecodeJERRelatedT),
		"ExtensibleV": decodeAll(fu.DecodeJERExtensibleV),
		"GroupV": decodeAll(fu.DecodeJERGroupV),
		"GroupS": decodeAll(fu.DecodeJERGroupS),
	}
	for _, c := range []struct {
		name, jer string
		valid     bool
	}{
		{"SimpleV", `{"id":1,"v":1}`, true},
		{"SimpleV", `{"id":1,"v":2}`, false},
		{"SimpleV", `{"id":2,"v":2}`, true},
		{"SimpleV", `{"id":2,"v":3}`, false},
		{"SimpleV", `{"id":3,"v":3}`, true},
		{"SimpleV", `{"id":3,"v":4}`, false},
		{"SimpleV", `{"id":4,"v":4}`, true},
		{"SimpleV", `{"id":4,"v":5}`, false},
		{"SimpleV", `{"id":5,"v":5}`, false},
		{"SimpleV", `{"id":6,"v":6}`, true},
		{"SimpleV", `{"id":6,"v":7}`, false},
		{"SimpleV", `{"id":7,"v":7}`, true},
		{"SimpleV", `{"id":7,"v":1}`, false},
		{"RelatedV", `{"id":1,"v":1}`, true},
		{"RelatedV", `{"id":1,"v":2}`, false},
		{"RelatedV", `{"id":2,"v":2}`, true},
		{"RelatedV", `{"id":2,"v":3}`, false},
		{"RelatedV", `{"id":3,"v":3}`, true},
		{"RelatedV", `{"id":3,"v":4}`, false},
		{"RelatedV", `{"id":4,"v":4}`, true},
		{"RelatedV", `{"id":4,"v":5}`, false},
		{"RelatedV", `{"id":5,"v":5}`, false},
		{"RelatedV", `{"id":6,"v":6}`, true},
		{"RelatedV", `{"id":6,"v":7}`, false},
		{"RelatedV", `{"id":7,"v":7}`, true},
		{"RelatedV", `{"id":7,"v":1}`, false},
		{"RelatedS", `{"id":1,"s":1}`, true},
		{"RelatedS", `{"id":1,"s":2}`, true},
		{"RelatedS", `{"id":2,"s":2}`, true},
		{"RelatedS", `{"id":2,"s":3}`, false},
		{"RelatedS", `{"id":3,"s":3}`, true},
		{"RelatedS", `{"id":3,"s":4}`, true},
		{"RelatedS", `{"id":4,"s":4}`, true},
		{"RelatedS", `{"id":4,"s":5}`, false},
		{"RelatedS", `{"id":5,"s":5}`, false},
		{"RelatedS", `{"id":6,"s":6}`, true},
		{"RelatedS", `{"id":6,"s":7}`, true},
		{"RelatedS", `{"id":7,"s":7}`, true},
		{"RelatedS", `{"id":7,"s":1}`, false},
		{"RelatedT", `{"id":1,"t":5}`, true},
		{"RelatedT", `{"id":2,"t":true}`, true},
		{"RelatedT", `{"id":3,"t":5}`, true},
		{"RelatedT", `{"id":4,"t":true}`, true},
		{"RelatedT", `{"id":5,"t":5}`, false},
		{"RelatedT", `{"id":6,"t":5}`, true},
		{"RelatedT", `{"id":7,"t":true}`, true},
		{"ExtensibleV", `{"id":1,"v":1}`, true},
		{"ExtensibleV", `{"id":1,"v":2}`, false},
		{"ExtensibleV", `{"id":2,"v":2}`, true},
		{"ExtensibleV", `{"id":2,"v":3}`, false},
		{"ExtensibleV", `{"id":3,"v":3}`, true},
		{"ExtensibleV", `{"id":3,"v":4}`, false},
		{"ExtensibleV", `{"id":4,"v":4}`, true},
		{"ExtensibleV", `{"id":4,"v":5}`, false},
		{"ExtensibleV", `{"id":5,"v":5}`, true},
		{"ExtensibleV", `{"id":5,"v":6}`, false},
		{"ExtensibleV", `{"id":6,"v":6}`, true},
		{"ExtensibleV", `{"id":6,"v":7}`, false},
		{"ExtensibleV", `{"id":7,"v":7}`, true},
		{"ExtensibleV", `{"id":7,"v":1}`, false},
		{"GroupV", `{"g":7,"v":1}`, true},
		{"GroupV", `{"g":7,"v":2}`, true},
		{"GroupV", `{"g":7,"v":6}`, true},
		{"GroupV", `{"g":8,"v":3}`, true},
		{"GroupV", `{"g":8,"v":2}`, false},
		{"GroupV", `{"g":8,"v":4}`, true},
		{"GroupV", `{"g":8,"v":7}`, true},
		{"GroupV", `{"g":9,"v":5}`, false},
		{"GroupS", `{"g":7,"s":1}`, true},
		{"GroupS", `{"g":7,"s":2}`, true},
		{"GroupS", `{"g":7,"s":6}`, true},
		{"GroupS", `{"g":7,"s":7}`, true},
		{"GroupS", `{"g":8,"s":3}`, true},
		{"GroupS", `{"g":8,"s":2}`, false},
		{"GroupS", `{"g":8,"s":4}`, true},
		{"GroupS", `{"g":8,"s":7}`, true},
		{"GroupS", `{"g":9,"s":5}`, false},
	} {
		err := decoders[c.name]([]byte(c.jer))
		if (err == nil) != c.valid {
			t.Errorf("%s %s: valid %v, got %v", c.name, c.jer, c.valid, err)
		}
	}
}

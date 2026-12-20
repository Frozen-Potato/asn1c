package e2e

import (
	"testing"

	tm "asn1cgo.test/go/timeparts"
)

func TestTimePartsJER(t *testing.T) {
	v := tm.Pair{Span: "P7D", Repeat: "R15/P1D"}
	checkParts(t, &v, v.EncodeJER, tm.DecodeJERPair)
}

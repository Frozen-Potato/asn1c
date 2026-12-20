package e2e

import (
	"testing"

	tm "asn1cgo.test/go/timecontained"
)

func TestTimeContainedJER(t *testing.T) {
	checkContained(t, "JER", "",
		(*tm.Plain).EncodeJER, (*tm.Written).EncodeJER, tm.DecodeJERPlain)
}

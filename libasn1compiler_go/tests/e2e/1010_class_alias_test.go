package e2e

import (
	"bytes"
	"testing"

	a "asn1cgo.test/go/alias1010"
	u "asn1cgo.test/go/use1011"
)

func TestClassAlias(t *testing.T) {
	direct := a.NewDir1010Q(true)
	one := a.NewOne1010Q(true)
	chain := a.NewPrm1010Q(true)
	integer := a.NewInt1010Id1(true)
	imported := u.NewPrm1011Id1(true)
	if chain.Id != a.Color1010Q || chain.Value.Present != a.Prm1010ValuePrBOOLEAN {
		t.Fatalf("wrong class instance row %+v", chain)
	}
	cases := []homeCase{
		homeMk("direct", "Dir1010", &direct, a.DecodeDir1010, a.DecodeUPERDir1010),
		homeMk("one", "One1010", &one, a.DecodeOne1010, a.DecodeUPEROne1010),
		homeMk("chain", "Prm1010", &chain, a.DecodePrm1010, a.DecodeUPERPrm1010),
		homeMk("integer", "Int1010", &integer, a.DecodeInt1010, a.DecodeUPERInt1010),
		homeMk("import", "Prm1011", &imported, u.DecodePrm1011, u.DecodeUPERPrm1011),
	}
	crossRun(t, cases)
	for _, c := range cases[1:3] {
		for _, pair := range [][2]func() ([]byte, error){
			{cases[0].enc, c.enc}, {cases[0].encU, c.encU},
		} {
			want, err := pair[0]()
			if err != nil {
				t.Fatal(err)
			}
			got, err := pair[1]()
			if err != nil || !bytes.Equal(got, want) {
				t.Errorf("%s got %x, want %x, error %v", c.name, got, want, err)
			}
		}
	}
}

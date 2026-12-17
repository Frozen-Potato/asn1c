package e2e

import (
	"bytes"
	"testing"

	pal "asn1cgo.test/go/paramalias"
)

// Named instances of parameterized types as members (tests/e2e/840-param-
// instance-alias.asn): an OPTIONAL member, a CHOICE alternative, a SET member
// and a DEFAULT of a named instance (C "struct PqN1 *" over "typedef Rec_P0_t
// N1_t"), also two names of one instance, a mandatory member, an inline
// instance and the instances of a parameterized CHOICE, SET, SEQUENCE OF and
// ENUMERATED. Copied into the generated module by tests/run-e2e.sh together
// with seqof_test.go (the siCase helpers) and default_test.go (the converter
// helpers). Every value is encoded in Go, compared with the C converter's APER
// of the same value written as XER, re-encoded by the C converter and decoded
// back in Go.
func palCases() []siCase {
	yes, no := true, false
	three := int64(3)
	ea := pal.PqEnuP0Y
	eb := pal.PqEnuP0X
	return []siCase{
		siMk("PqPOpt/present", "PqPOpt", "<PqPOpt><a><v>5</v><w><true/></w></a><z><false/></z></PqPOpt>",
			&pal.PqPOpt{A: &pal.PqRecP0{V: 5, W: &yes}, Z: false}, pal.DecodePqPOpt),
		siMk("PqPOpt/absent", "PqPOpt", "<PqPOpt><z><true/></z></PqPOpt>",
			&pal.PqPOpt{Z: true}, pal.DecodePqPOpt),
		siMk("PqPMand", "PqPMand", "<PqPMand><a><v>7</v></a><b><v><true/></v><w><false/></w></b></PqPMand>",
			&pal.PqPMand{A: pal.PqRecP0{V: 7}, B: pal.PqRecP1{V: true, W: &no}}, pal.DecodePqPMand),
		siMk("PqPTwo/all", "PqPTwo", "<PqPTwo><a><v>1</v></a><b><v>2</v></b><c><v><false/></v></c></PqPTwo>",
			&pal.PqPTwo{A: &pal.PqRecP0{V: 1}, B: &pal.PqRecP0{V: 2}, C: &pal.PqRecP1{V: false}}, pal.DecodePqPTwo),
		siMk("PqPTwo/one", "PqPTwo", "<PqPTwo><b><v>6</v></b></PqPTwo>",
			&pal.PqPTwo{B: &pal.PqRecP0{V: 6}}, pal.DecodePqPTwo),
		siMk("PqPDflt/default", "PqPDflt", "<PqPDflt/>",
			&pal.PqPDflt{E: pal.PqEnuP0X, F: pal.PqEnuP0Y}, pal.DecodePqPDflt),
		siMk("PqPDflt/other", "PqPDflt", "<PqPDflt><e><y/></e><f><x/></f></PqPDflt>",
			&pal.PqPDflt{E: ea, F: eb}, pal.DecodePqPDflt),
		siMk("PqPChoice/a", "PqPChoice", "<PqPChoice><a><v>4</v></a></PqPChoice>",
			&pal.PqPChoice{Present: pal.PqPChoicePrA, A: &pal.PqRecP0{V: 4}}, pal.DecodePqPChoice),
		siMk("PqPChoice/b", "PqPChoice", "<PqPChoice><b><v><true/></v></b></PqPChoice>",
			&pal.PqPChoice{Present: pal.PqPChoicePrB, B: &pal.PqRecP1{V: true}}, pal.DecodePqPChoice),
		siMk("PqPChoice/c", "PqPChoice", "<PqPChoice><c><a>2</a></c></PqPChoice>",
			&pal.PqPChoice{Present: pal.PqPChoicePrC, C: &pal.PqAltP0{Present: pal.PqAltP0PrA, A: func() *int64 { v := int64(2); return &v }()}}, pal.DecodePqPChoice),
		siMk("PqPChoice/d", "PqPChoice", "<PqPChoice><d><x>1</x><y><true/></y></d></PqPChoice>",
			&pal.PqPChoice{Present: pal.PqPChoicePrD, D: &pal.PqBagP0{X: 1, Y: &yes}}, pal.DecodePqPChoice),
		siMk("PqPChoice/e", "PqPChoice", "<PqPChoice><e><INTEGER>1</INTEGER><INTEGER>3</INTEGER></e></PqPChoice>",
			&pal.PqPChoice{Present: pal.PqPChoicePrE, E: &pal.PqLstP0{1, 3}}, pal.DecodePqPChoice),
		siMk("PqPSeqOf", "PqPSeqOf", "<PqPSeqOf><PqN1><v>2</v></PqN1><PqN1><v>3</v><w><true/></w></PqN1></PqPSeqOf>",
			&pal.PqPSeqOf{{V: 2}, {V: 3, W: &yes}}, pal.DecodePqPSeqOf),
		siMk("PqPSet", "PqPSet", "<PqPSet><a><v>5</v></a><b><v><false/></v></b></PqPSet>",
			&pal.PqPSet{A: &pal.PqRecP0{V: 5}, B: &pal.PqRecP1{V: false}}, pal.DecodePqPSet),
		siMk("PqPInl", "PqPInl", "<PqPInl><a><v>1</v></a><b><v>6</v></b></PqPInl>",
			&pal.PqPInl{A: &pal.PqRecP0{V: 1}, B: pal.PqRecP0{V: 6}}, pal.DecodePqPInl),
		siMk("PqPAll", "PqPAll", "<PqPAll><a><b/></a><b><x>3</x></b><c><INTEGER>0</INTEGER></c><d><y/></d></PqPAll>",
			&pal.PqPAll{A: &pal.PqAltP0{Present: pal.PqAltP0PrB}, B: &pal.PqBagP0{X: three}, C: &pal.PqLstP0{0}, D: &ea}, pal.DecodePqPAll),
	}
}

func TestParamAliasRoundTrip(t *testing.T) {
	for _, c := range palCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if err := c.dec(aper); err != nil {
			t.Errorf("%s: decode % x: %v", c.name, aper, err)
		}
	}
}

func TestParamAliasCConverter(t *testing.T) {
	bin := converter(t)
	for _, c := range palCases() {
		aper, err := c.enc()
		if err != nil {
			t.Errorf("%s: encode: %v", c.name, err)
			continue
		}
		if ref, ok := siConv(t, bin, c, []byte(c.xer), "-ixer", "-oaper"); ok && !bytes.Equal(ref, aper) {
			t.Errorf("%s: Go APER % x != C APER of the XER value % x", c.name, aper, ref)
		}
		if re, ok := siConv(t, bin, c, aper, "-iaper", "-oaper"); ok && !bytes.Equal(re, aper) {
			t.Errorf("%s: C APER re-encode % x != Go % x", c.name, re, aper)
		}
	}
}

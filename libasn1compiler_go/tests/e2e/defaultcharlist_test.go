package e2e

import (
	"bytes"
	"testing"

	dl "asn1cgo.test/go/defaultcharlist"
)

// A restricted character string DEFAULT written as a CharacterStringList
// (X.680 41.8, 25.12), tests/e2e/790-default-charlist.asn. It is the DEFAULT
// of the quoted string with the same characters: the member takes it when it
// is absent and is omitted when it equals it (X.691 19.5, 11.5 of X.690).
//
// The APER bytes are hand-computed. DlSeq has eleven DEFAULT members, so the
// preamble is eleven bits (two octets), then the INTEGER n (aligned): length 01,
// value 05.
//
//	all defaults, n 5            -> 00 00 01 05
//	list "zz"                    -> 80 00 02 7a 7a 01 05   (bit 0, then the string)
//	bmp "b"                      -> 02 00 01 00 62 01 05   (bit 6, one character)
func TestDefaultCharlist(t *testing.T) {
	// every spelling of the default is the default of the quoted string
	for name, got := range map[string]string{
		"list": dl.DlSeqListDefault, "viaList": dl.DlSeqViaListDefault,
		"viaQuo": dl.DlSeqViaQuoDefault,
	} {
		if got != dl.DlSeqQuotedDefault {
			t.Errorf("%s default %q, want %q", name, got, dl.DlSeqQuotedDefault)
		}
	}
	for name, c := range map[string][2]string{
		"mixed":  {dl.DlSeqMixedDefault, "abx!"},
		"named":  {string(dl.DlSeqNamedDefault), "no"},
		"bmp":    {dl.DlSeqBmpDefault, "aā"},
		"ia5":    {dl.DlSeqIa5Default, "aba"},
		"uni":    {dl.DlSeqUniDefault, "Aÿ"},
		"num":    {dl.DlSeqNumDefault, "123"},
		"sized":  {dl.DlSeqSizedDefault, "éÿ"},
		"set":    {dl.DlSetInnerZDefault, "ab"},
		"list z": {dl.DlListMemberZDefault, "ab"},
		"param":  {dl.DlParamP0ADefault, "abx"},
	} {
		if c[0] != c[1] {
			t.Errorf("%s default %q, want %q", name, c[0], c[1])
		}
	}

	v := dl.NewDlSeq()
	v.N = 5
	b, err := v.Encode()
	if err != nil || !bytes.Equal(b, []byte{0, 0, 1, 5}) {
		t.Fatalf("defaults: % x, %v, want 00 00 01 05", b, err)
	}
	got, err := dl.DecodeDlSeq(b)
	if err != nil || *got != *v {
		t.Fatalf("decode of the defaults: %+v, %v, want %+v", got, err, *v)
	}

	w := dl.NewDlSeq()
	w.N = 5
	w.List = "zz"
	b, err = w.Encode()
	if err != nil || !bytes.Equal(b, []byte{0x80, 0, 2, 'z', 'z', 1, 5}) {
		t.Fatalf("list zz: % x, %v", b, err)
	}
	if got, err = dl.DecodeDlSeq(b); err != nil || *got != *w {
		t.Fatalf("decode of list zz: %+v, %v", got, err)
	}

	w = dl.NewDlSeq()
	w.N = 5
	w.Bmp = "b"
	b, err = w.Encode()
	if err != nil || !bytes.Equal(b, []byte{0x02, 0, 1, 0, 'b', 1, 5}) {
		t.Fatalf("bmp b: % x, %v", b, err)
	}
	if got, err = dl.DecodeDlSeq(b); err != nil || *got != *w {
		t.Fatalf("decode of bmp b: %+v, %v", got, err)
	}

	// UPER: the same values, the preamble is not padded
	for _, x := range []*dl.DlSeq{v, w} {
		u, err := x.EncodeUPER()
		if err != nil {
			t.Fatal(err)
		}
		back, err := dl.DecodeUPERDlSeq(u)
		if err != nil || *back != *x {
			t.Fatalf("UPER: %+v, %v, want %+v", back, err, *x)
		}
	}
}

// The SET, the SEQUENCE OF and the parameterized type of the module.
func TestDefaultCharlistNested(t *testing.T) {
	s := dl.NewDlSet()
	s.Pick = dl.DlSetPick{Present: dl.DlSetPickPrY, Y: new(int64)}
	s.N = 3
	b, err := s.Encode()
	if err != nil {
		t.Fatal(err)
	}
	back, err := dl.DecodeDlSet(b)
	if err != nil || back.Inner.Z != "ab" || back.N != 3 {
		t.Fatalf("DlSet: %+v, %v", back, err)
	}
	s.Inner.Z = "x"
	b2, err := s.Encode()
	if err != nil || bytes.Equal(b, b2) {
		t.Fatalf("a member that differs from the default is encoded: % x and % x, %v", b, b2, err)
	}

	// SEQUENCE OF: count 01, member preamble 0, q aligned (length 01, value 01)
	l := dl.DlList{*dl.NewDlListMember()}
	l[0].Q = 1
	b, err = l.Encode()
	if err != nil || !bytes.Equal(b, []byte{1, 0, 1, 1}) {
		t.Fatalf("DlList: % x, %v, want 01 00 01 01", b, err)
	}
	lback, err := dl.DecodeDlList(b)
	if err != nil || len(*lback) != 1 || (*lback)[0].Z != "ab" {
		t.Fatalf("decode of DlList: %+v, %v", lback, err)
	}

	// DlParam{"ab"}: the DEFAULT is p followed by "x", the SIZE(3) string
	i := dl.DlInst(*dl.NewDlParamP0())
	b, err = i.Encode()
	if err != nil || !bytes.Equal(b, []byte{0}) {
		t.Fatalf("DlInst default: % x, %v, want 00", b, err)
	}
	i.A = "xyz"
	b, err = i.Encode()
	if err != nil || !bytes.Equal(b, []byte{0x80, 3, 'x', 'y', 'z'}) {
		t.Fatalf("DlInst xyz: % x, %v", b, err)
	}
	iback, err := dl.DecodeDlInst([]byte{0})
	if err != nil || iback.A != "abx" {
		t.Fatalf("decode of DlInst: %+v, %v", iback, err)
	}
}

// A CharacterStringList inside a constructed DEFAULT (DlDeep): a value equal to
// the DEFAULT is omitted, and an absent member takes it. Two preamble bits,
// then the INTEGER n (aligned): 00 01 05.
func TestDefaultCharlistConstructed(t *testing.T) {
	v := &dl.DlDeep{A: dl.DlT{X: "abx"}, B: dl.DlDeepB{"cA", "d"}, N: 5}
	b, err := v.Encode()
	if err != nil || !bytes.Equal(b, []byte{0, 1, 5}) {
		t.Fatalf("defaults: % x, %v, want 00 01 05", b, err)
	}
	got, err := dl.DecodeDlDeep(b)
	if err != nil || got.A.X != "abx" || len(got.B) != 2 || got.B[0] != "cA" || got.B[1] != "d" {
		t.Fatalf("decode of the defaults: %+v, %v", got, err)
	}
	v.A.X = "ab"
	b, err = v.Encode()
	if err != nil || !bytes.Equal(b, []byte{0x80, 2, 'a', 'b', 1, 5}) {
		t.Fatalf("a other than the default: % x, %v", b, err)
	}
}

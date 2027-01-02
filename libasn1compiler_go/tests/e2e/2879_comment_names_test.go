package e2e

import (
	"reflect"
	"testing"

	cn "asn1cgo.test/go/commentnames"
)

// Row 720: the Go names of inline types written in objects do not take the
// words of comments in them (X.680 12.6.1).
func cnRT(t *testing.T, v cn.T) {
	t.Helper()
	b, err := v.Encode()
	if err != nil {
		t.Fatal(err)
	}
	got, err := cn.DecodeT(b)
	if err != nil || !reflect.DeepEqual(*got, v) {
		t.Fatalf("APER % x: %v %+v", b, err, got)
	}
	b, err = v.EncodeUPER()
	if err != nil {
		t.Fatal(err)
	}
	got, err = cn.DecodeUPERT(b)
	if err != nil || !reflect.DeepEqual(*got, v) {
		t.Fatalf("UPER % x: %v %+v", b, err, got)
	}
}

func TestCommentNames(t *testing.T) {
	cnRT(t, cn.NewTId1(cn.TVSEQUENCEOFINTEGER{1, 2}))
	cnRT(t, cn.NewTId11(cn.TVSEQUENCEABOOLEANBBOOLEAN{A: true}))
}

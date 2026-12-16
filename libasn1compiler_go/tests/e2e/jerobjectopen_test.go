package e2e

import (
	"testing"

	"asn1cgo.test/go/jerobjectopengo"
)

func checkJERObjectOpen(t *testing.T, encode func() ([]byte, error), want string) {
	t.Helper()
	got, err := encode()
	if err != nil || string(got) != want {
		t.Fatalf("EncodeJER = %s, %v, want %s", got, err, want)
	}
}

func TestJERObjectOpen(t *testing.T) {
	t.Run("local key", func(t *testing.T) {
		const text = `{"n":4,"a\"b":{"a":7,"b":true},"z":null}`
		value, err := jerobjectopengo.DecodeJERObjInner([]byte(text))
		if err != nil {
			t.Fatal(err)
		}
		checkJERObjectOpen(t, value.EncodeJER, text)
	})
	t.Run("outer key", func(t *testing.T) {
		value, err := jerobjectopengo.DecodeJERObjOuter([]byte(`{"m":{"x":4},"id":"aaa"}`))
		if err != nil {
			t.Fatal(err)
		}
		checkJERObjectOpen(t, value.EncodeJER, `{"id":"aaa","m":{"x":4}}`)
	})
	t.Run("outer key with list value", func(t *testing.T) {
		value, err := jerobjectopengo.DecodeJERObjOuterList([]byte(`{"m":{"x":[4,5]},"id":"aaa"}`))
		if err != nil {
			t.Fatal(err)
		}
		checkJERObjectOpen(t, value.EncodeJER, `{"id":"aaa","m":{"x":[4,5]}}`)
	})
}

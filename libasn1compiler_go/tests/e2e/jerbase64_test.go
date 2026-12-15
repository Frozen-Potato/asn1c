package e2e

import (
	"bytes"
	"testing"

	"asn1cgo.test/go/jerbase64"
)

func TestJERBase64(t *testing.T) {
	certificate := []byte{1, 2, 3, 4, 5, 255, 238, 136, 170, 204}
	const want = `{"certificate":"AQIDBAX/7oiqzA==","cancelled":"0102030405FFEE88AACC","targeted":"AQIDBAX/7oiqzA=="}`
	value := jerbase64.Envelope{
		Certificate: certificate,
		Cancelled:   certificate,
		Targeted:    certificate,
	}
	encoded, err := value.EncodeJER()
	if err != nil || string(encoded) != want {
		t.Fatalf("EncodeJER = %s, %v, want %s", encoded, err, want)
	}
	got, err := jerbase64.DecodeJEREnvelope(encoded)
	if err != nil {
		t.Fatal(err)
	}
	if !bytes.Equal(got.Certificate, certificate) || !bytes.Equal(got.Cancelled, certificate) ||
		!bytes.Equal(got.Targeted, certificate) {
		t.Fatalf("DecodeJEREnvelope = %+v", got)
	}
	for _, bad := range []string{`AR==`, `AQJ=`, `AQ ==`, `AQ==\r`, `AQ==\n`, `AQ==!`} {
		input := []byte(`{"certificate":"` + bad + `","cancelled":"","targeted":""}`)
		if _, err := jerbase64.DecodeJEREnvelope(input); err == nil {
			t.Errorf("accepted malformed Base64 %q", bad)
		}
	}
}

package e2e

import (
	"testing"

	t885 "asn1cgo.test/go/g885tmpl"
	u885 "asn1cgo.test/go/g885use"
)

func val885Top() *u885.G885Top {
	n := int64(3)
	return &u885.G885Top{P: u885.G885WrapP0{W: u885.G885PairP5{P: u885.G885Local{N: 200}, K: true}, N: &n}}
}

func val885Deep() *u885.G885Deep {
	n := int64(9)
	in := u885.G885WrapP2{W: u885.G885PairP7{P: u885.G885ColorGreen, K: true}, N: &n}
	return &u885.G885Deep{D: u885.G885PairP2{
		P: u885.G885WrapP1{W: u885.G885PairP6{P: u885.G885PairP8{P: in}, K: true}}, K: true}}
}

func val885Many() *u885.G885Many {
	lst := func(n int64) u885.G885LstP1 {
		l := u885.G885Local{N: n}
		return u885.G885LstP1{L: u885.G885LstP1L{l, l}, P: &l, S: u885.G885LstP1S{Q: l}}
	}
	box := u885.G885BoxP0{B: u885.G885BoxP0B{lst(1), lst(2)}, V: lst(3)}
	return &u885.G885Many{L: u885.G885LstP0L{box}, P: &box, S: u885.G885LstP0S{Q: box}}
}

// Row 452 (885-header-ring.asn): the C headers of templates that use instances
// of each other compile, and the Go types convert to them and back.
func TestHeaderRing(t *testing.T) {
	loc := u885.G885Local{N: 7}
	crossRun(t, []homeCase{
		homeMk("885/Top", "G885Top", val885Top(), u885.DecodeG885Top, u885.DecodeUPERG885Top),
		homeMk("885/Deep", "G885Deep", val885Deep(), u885.DecodeG885Deep, u885.DecodeUPERG885Deep),
		homeMk("885/Cho/h", "G885Cho", &u885.G885Cho{Present: u885.G885AltP0PrA, A: &u885.G885HoldP0{Present: u885.G885HoldP0PrH, H: &u885.G885AltP1{Present: u885.G885AltP1PrA, A: &loc}}}, u885.DecodeG885Cho, u885.DecodeUPERG885Cho),
		homeMk("885/Cho/y", "G885Cho", &u885.G885Cho{Present: u885.G885AltP0PrA, A: &u885.G885HoldP0{Present: u885.G885HoldP0PrY}}, u885.DecodeG885Cho, u885.DecodeUPERG885Cho),
		homeMk("885/Many", "G885Many", val885Many(), u885.DecodeG885Many, u885.DecodeUPERG885Many),
		homeMk("885/Ring", "G885Ring", &u885.G885Ring{A: u885.G885RingCP0{C: u885.G885RingBP0{B: u885.G885RingAP1{A: loc}}}}, u885.DecodeG885Ring, u885.DecodeUPERG885Ring),
		homeMk("885/SetTop", "G885SetTop", &u885.G885SetTop{P: u885.G885SackP0{W: u885.G885BagP1{P: loc, K: true}, E: u885.G885SackP0EY}}, u885.DecodeG885SetTop, u885.DecodeUPERG885SetTop),
		homeMk("885/MidTop", "G885MidTop", &u885.G885MidTop{P: u885.G885Mid{M: t885.G885PairP0{P: true}}, K: true}, u885.DecodeG885MidTop, u885.DecodeUPERG885MidTop),
		homeMk("885/FarTop", "G885FarTop", &u885.G885FarTop{P: u885.G885OutP0{O: u885.G885PairP7{P: u885.G885ColorGreen, K: true}}}, u885.DecodeG885FarTop, u885.DecodeUPERG885FarTop),
	})
}

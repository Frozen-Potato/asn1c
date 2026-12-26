/*
 * The boundary matrix of the PER INTEGER codecs (see
 * 200-int-per-matrix-OK.asn1): for constraints at and around the 64-bit
 * limits and the 8/16-bit and 64K range edges, the exact UPER and APER
 * octets, the round trip, the refusal of out-of-range values, and the refusal
 * of out-of-range encodings. The undefined behavior sanitizer must stay quiet.
 */
#undef	NDEBUG
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#include <limits.h>

#include <S64.h>
#include <U64.h>
#include <Neg64.h>
#include <LoNeg5.h>
#include <HiPos6.h>
#include <I0S63.h>
#include <Im1S63.h>
#include <NegTo1.h>
#include <Z0Max.h>
#include <M5P5.h>
#include <R255.h>
#include <R256.h>
#include <R65535.h>
#include <R65536.h>
#include <R1to65536.h>
#include <I8.h>
#include <X255.h>
#include <XS64.h>
#include <N32.h>
#include <One.h>
#include <R1.h>
#include <R257.h>
#include <R24.h>
#include <R25.h>
#include <I32.h>
#include <R2p32.h>
#include <R33.h>
#include <R40.h>
#include <R56.h>
#include <R57.h>
#include <XU64.h>
#include <X0Max.h>
#include <R100.h>
#include <R300.h>
#include <R70000.h>
#include <Lb1000.h>
#include <BigLo.h>
#include <BigHi.h>
#include <SA.h>
#include <SB.h>
#include <SC.h>
#include <SD.h>
#include <SX.h>
#include <SemiSeq.h>

#define	NELEM(a)	(sizeof(a) / sizeof((a)[0]))

/* A value, and its UPER and APER octets in hex (0: it must not encode). */
struct enc_row {
	const asn_TYPE_descriptor_t *td;
	const char *value;
	const char *uper;
	const char *aper;
};

/* An encoding to decode: the XER of the value (0: it must not decode). */
struct dec_row {
	const asn_TYPE_descriptor_t *td;
	const char *hex;
	int aligned;
	const char *value;
};

#define	T(n)	&asn_DEF_##n

static const struct enc_row enc_rows[] = {
	{ T(S64), "-9223372036854775808", "0000000000000000", "0000" },
	{ T(S64), "-9223372036854775807", "0000000000000001", "0001" },
	{ T(S64), "-1", "7fffffffffffffff", "e07fffffffffffffff" },
	{ T(S64), "0", "8000000000000000", "e08000000000000000" },
	{ T(S64), "9223372036854775806", "fffffffffffffffe", "e0fffffffffffffffe" },
	{ T(S64), "9223372036854775807", "ffffffffffffffff", "e0ffffffffffffffff" },
	{ T(S64), "9223372036854775808", 0, 0 },
	{ T(U64), "-1", 0, 0 },
	{ T(U64), "0", "0000000000000000", "0000" },
	{ T(U64), "1", "0000000000000001", "0001" },
	{ T(U64), "9223372036854775807", "7fffffffffffffff", "e07fffffffffffffff" },
	{ T(U64), "18446744073709551614", "fffffffffffffffe", "e0fffffffffffffffe" },
	{ T(U64), "18446744073709551615", "ffffffffffffffff", "e0ffffffffffffffff" },
	{ T(Neg64), "-9223372036854775808", "0000000000000000", "0000" },
	{ T(Neg64), "-9223372036854775807", "0000000000000001", "0001" },
	{ T(Neg64), "-4611686018427387904", "4000000000000000", "e04000000000000000" },
	{ T(Neg64), "-1", "7fffffffffffffff", "e07fffffffffffffff" },
	{ T(Neg64), "0", "8000000000000000", "e08000000000000000" },
	{ T(Neg64), "1", 0, 0 },
	{ T(LoNeg5), "-9223372036854775808", "00", "00" },
	{ T(LoNeg5), "-9223372036854775807", "20", "20" },
	{ T(LoNeg5), "-9223372036854775806", "40", "40" },
	{ T(LoNeg5), "-9223372036854775804", "80", "80" },
	{ T(LoNeg5), "-9223372036854775803", "a0", "a0" },
	{ T(LoNeg5), "-9223372036854775802", 0, 0 },
	{ T(LoNeg5), "0", 0, 0 },
	{ T(HiPos6), "0", 0, 0 },
	{ T(HiPos6), "9223372036854775801", 0, 0 },
	{ T(HiPos6), "9223372036854775802", "00", "00" },
	{ T(HiPos6), "9223372036854775803", "20", "20" },
	{ T(HiPos6), "9223372036854775804", "40", "40" },
	{ T(HiPos6), "9223372036854775806", "80", "80" },
	{ T(HiPos6), "9223372036854775807", "a0", "a0" },
	{ T(HiPos6), "9223372036854775808", 0, 0 },
	{ T(I0S63), "-1", 0, 0 },
	{ T(I0S63), "0", "0000000000000000", "0000" },
	{ T(I0S63), "1", "0000000000000002", "0001" },
	{ T(I0S63), "4611686018427387903", "7ffffffffffffffe", "e03fffffffffffffff" },
	{ T(I0S63), "9223372036854775806", "fffffffffffffffc", "e07ffffffffffffffe" },
	{ T(I0S63), "9223372036854775807", "fffffffffffffffe", "e07fffffffffffffff" },
	{ T(I0S63), "9223372036854775808", 0, 0 },
	{ T(Im1S63), "-2", 0, 0 },
	{ T(Im1S63), "-1", "0000000000000000", "0000" },
	{ T(Im1S63), "0", "0000000000000001", "0001" },
	{ T(Im1S63), "4611686018427387903", "4000000000000000", "e04000000000000000" },
	{ T(Im1S63), "9223372036854775806", "7fffffffffffffff", "e07fffffffffffffff" },
	{ T(Im1S63), "9223372036854775807", "8000000000000000", "e08000000000000000" },
	{ T(Im1S63), "9223372036854775808", 0, 0 },
	{ T(NegTo1), "-9223372036854775808", "0000000000000000", "0000" },
	{ T(NegTo1), "-9223372036854775807", "0000000000000001", "0001" },
	{ T(NegTo1), "-4611686018427387904", "4000000000000000", "e04000000000000000" },
	{ T(NegTo1), "0", "8000000000000000", "e08000000000000000" },
	{ T(NegTo1), "1", "8000000000000001", "e08000000000000001" },
	{ T(NegTo1), "2", 0, 0 },
	{ T(Z0Max), "0", "0100", "0100" },
	{ T(Z0Max), "1", "0101", "0101" },
	{ T(Z0Max), "9223372036854775807", "087fffffffffffffff", "087fffffffffffffff" },
	{ T(Z0Max), "18446744073709551614", "08fffffffffffffffe", "08fffffffffffffffe" },
	{ T(Z0Max), "18446744073709551615", "08ffffffffffffffff", "08ffffffffffffffff" },
	{ T(SA), "4", 0, 0 },
	{ T(SA), "5", "0100", "0100" },
	{ T(SA), "6", "0101", "0101" },
	{ T(SA), "260", "01ff", "01ff" },
	{ T(SA), "261", "020100", "020100" },
	{ T(SA), "65540", "02ffff", "02ffff" },
	{ T(SA), "9223372036854775807", "087ffffffffffffffa", "087ffffffffffffffa" },
	{ T(SA), "9223372036854775812", "087fffffffffffffff", "087fffffffffffffff" },
	{ T(SA), "18446744073709551615", "08fffffffffffffffa", "08fffffffffffffffa" },
	{ T(SB), "-6", 0, 0 },
	{ T(SB), "-5", "0100", "0100" },
	{ T(SB), "-4", "0101", "0101" },
	{ T(SB), "0", "0105", "0105" },
	{ T(SB), "250", "01ff", "01ff" },
	{ T(SB), "251", "020100", "020100" },
	{ T(SB), "9223372036854775807", "088000000000000004", "088000000000000004" },
	{ T(SC), "-9223372036854775808", "0100", "0100" },
	{ T(SC), "-9223372036854775807", "0101", "0101" },
	{ T(SC), "-9223372036854775553", "01ff", "01ff" },
	{ T(SC), "-9223372036854775552", "020100", "020100" },
	{ T(SC), "-1", "087fffffffffffffff", "087fffffffffffffff" },
	{ T(SC), "0", "088000000000000000", "088000000000000000" },
	{ T(SC), "9223372036854775807", "08ffffffffffffffff", "08ffffffffffffffff" },
	{ T(SD), "0", 0, 0 },
	{ T(SD), "1", "0100", "0100" },
	{ T(SD), "256", "01ff", "01ff" },
	{ T(SD), "257", "020100", "020100" },
	{ T(SD), "4294967297", "050100000000", "050100000000" },
	{ T(SX), "4611686018427387903", 0, 0 },
	{ T(SX), "4611686018427387904", "0100", "0100" },
	{ T(SX), "4611686018427388160", "020100", "020100" },
	{ T(SX), "9223372036854775807", "083fffffffffffffff", "083fffffffffffffff" },
	{ T(SemiSeq), "<f><true/></f><a>1</a><b>0</b>", "8080008280", "8001000105" },
	{ T(SemiSeq), "<f><false/></f><a>300</a><b>70000</b>", "010095818088ba80", "0002012b03011175" },
	{ T(M5P5), "-6", 0, 0 },
	{ T(M5P5), "-5", "00", "00" },
	{ T(M5P5), "-4", "10", "10" },
	{ T(M5P5), "0", "50", "50" },
	{ T(M5P5), "4", "90", "90" },
	{ T(M5P5), "5", "a0", "a0" },
	{ T(M5P5), "6", 0, 0 },
	{ T(R255), "-1", 0, 0 },
	{ T(R255), "0", "00", "00" },
	{ T(R255), "1", "01", "01" },
	{ T(R255), "127", "7f", "7f" },
	{ T(R255), "254", "fe", "fe" },
	{ T(R255), "255", "ff", "ff" },
	{ T(R255), "256", 0, 0 },
	{ T(R256), "-1", 0, 0 },
	{ T(R256), "0", "0000", "0000" },
	{ T(R256), "1", "0080", "0001" },
	{ T(R256), "128", "4000", "0080" },
	{ T(R256), "255", "7f80", "00ff" },
	{ T(R256), "256", "8000", "0100" },
	{ T(R256), "257", 0, 0 },
	{ T(R65535), "-1", 0, 0 },
	{ T(R65535), "0", "0000", "0000" },
	{ T(R65535), "1", "0001", "0001" },
	{ T(R65535), "32767", "7fff", "7fff" },
	{ T(R65535), "65534", "fffe", "fffe" },
	{ T(R65535), "65535", "ffff", "ffff" },
	{ T(R65535), "65536", 0, 0 },
	{ T(R65536), "-1", 0, 0 },
	{ T(R65536), "0", "000000", "0000" },
	{ T(R65536), "1", "000080", "0001" },
	{ T(R65536), "32768", "400000", "408000" },
	{ T(R65536), "65535", "7fff80", "40ffff" },
	{ T(R65536), "65536", "800000", "80010000" },
	{ T(R65536), "65537", 0, 0 },
	{ T(R1to65536), "0", 0, 0 },
	{ T(R1to65536), "1", "0000", "0000" },
	{ T(R1to65536), "2", "0001", "0001" },
	{ T(R1to65536), "32768", "7fff", "7fff" },
	{ T(R1to65536), "65535", "fffe", "fffe" },
	{ T(R1to65536), "65536", "ffff", "ffff" },
	{ T(R1to65536), "65537", 0, 0 },
	{ T(I8), "-129", 0, 0 },
	{ T(I8), "-128", "00", "00" },
	{ T(I8), "-127", "01", "01" },
	{ T(I8), "-1", "7f", "7f" },
	{ T(I8), "0", "80", "80" },
	{ T(I8), "126", "fe", "fe" },
	{ T(I8), "127", "ff", "ff" },
	{ T(I8), "128", 0, 0 },
	{ T(X255), "-300", "817f6a00", "8002fed4" },
	{ T(X255), "-1", "80ff80", "8001ff" },
	{ T(X255), "0", "0000", "0000" },
	{ T(X255), "1", "0080", "0001" },
	{ T(X255), "127", "3f80", "007f" },
	{ T(X255), "254", "7f00", "00fe" },
	{ T(X255), "255", "7f80", "00ff" },
	{ T(X255), "256", "81008000", "80020100" },
	{ T(X255), "300", "81009600", "8002012c" },
	{ T(X255), "70000", "818088b800", "8003011170" },
	{ T(XS64), "-9223372036854775808", "000000000000000000", "0000" },
	{ T(XS64), "-9223372036854775807", "000000000000000080", "0001" },
	{ T(XS64), "-300", "3fffffffffffff6a00", "707ffffffffffffed4" },
	{ T(XS64), "-1", "3fffffffffffffff80", "707fffffffffffffff" },
	{ T(XS64), "0", "400000000000000000", "708000000000000000" },
	{ T(XS64), "300", "400000000000009600", "70800000000000012c" },
	{ T(XS64), "70000", "40000000000088b800", "708000000000011170" },
	{ T(XS64), "9223372036854775806", "7fffffffffffffff00", "70fffffffffffffffe" },
	{ T(XS64), "9223372036854775807", "7fffffffffffffff80", "70ffffffffffffffff" },
	/* outside an extensible root: unconstrained (X.691 13.1), 9 octets */
	{ T(XS64), "9223372036854775808",
	  "8480400000000000000000", "8009008000000000000000" },
	{ T(N32), "0", "00000000", "0000" },
	{ T(N32), "1", "00000001", "0001" },
	{ T(N32), "2147483647", "7fffffff", "c07fffffff" },
	{ T(N32), "4294967294", "fffffffe", "c0fffffffe" },
	{ T(N32), "4294967295", "ffffffff", "c0ffffffff" },
	{ T(N32), "4294967296", 0, 0 },
	{ T(One), "0", 0, 0 },
	{ T(One), "6", 0, 0 },
	{ T(One), "7", "00", "00" },
	{ T(One), "8", 0, 0 },
	{ T(R1), "-1", 0, 0 },
	{ T(R1), "0", "00", "00" },
	{ T(R1), "1", "80", "80" },
	{ T(R1), "2", 0, 0 },
	{ T(R257), "-1", 0, 0 },
	{ T(R257), "0", "0000", "0000" },
	{ T(R257), "1", "0080", "0001" },
	{ T(R257), "128", "4000", "0080" },
	{ T(R257), "256", "8000", "0100" },
	{ T(R257), "257", "8080", "0101" },
	{ T(R257), "258", 0, 0 },
	{ T(R24), "-1", 0, 0 },
	{ T(R24), "0", "000000", "0000" },
	{ T(R24), "1", "000001", "0001" },
	{ T(R24), "8388607", "7fffff", "807fffff" },
	{ T(R24), "16777214", "fffffe", "80fffffe" },
	{ T(R24), "16777215", "ffffff", "80ffffff" },
	{ T(R24), "16777216", 0, 0 },
	{ T(R25), "-1", 0, 0 },
	{ T(R25), "0", "00000000", "0000" },
	{ T(R25), "1", "00000080", "0001" },
	{ T(R25), "8388608", "40000000", "80800000" },
	{ T(R25), "16777215", "7fffff80", "80ffffff" },
	{ T(R25), "16777216", "80000000", "c001000000" },
	{ T(R25), "16777217", 0, 0 },
	{ T(I32), "-2147483649", 0, 0 },
	{ T(I32), "-2147483648", "00000000", "0000" },
	{ T(I32), "-2147483647", "00000001", "0001" },
	{ T(I32), "-1", "7fffffff", "c07fffffff" },
	{ T(I32), "0", "80000000", "c080000000" },
	{ T(I32), "2147483646", "fffffffe", "c0fffffffe" },
	{ T(I32), "2147483647", "ffffffff", "c0ffffffff" },
	{ T(I32), "2147483648", 0, 0 },
	{ T(R2p32), "-1", 0, 0 },
	{ T(R2p32), "0", "0000000000", "0000" },
	{ T(R2p32), "1", "0000000080", "0001" },
	{ T(R2p32), "2147483648", "4000000000", "6080000000" },
	{ T(R2p32), "4294967295", "7fffffff80", "60ffffffff" },
	{ T(R2p32), "4294967296", "8000000000", "800100000000" },
	{ T(R2p32), "4294967297", 0, 0 },
	{ T(R33), "-1", 0, 0 },
	{ T(R33), "0", "0000000000", "0000" },
	{ T(R33), "1", "0000000080", "0001" },
	{ T(R33), "4294967295", "7fffffff80", "60ffffffff" },
	{ T(R33), "8589934590", "ffffffff00", "8001fffffffe" },
	{ T(R33), "8589934591", "ffffffff80", "8001ffffffff" },
	{ T(R33), "8589934592", 0, 0 },
	{ T(R40), "-1", 0, 0 },
	{ T(R40), "0", "0000000000", "0000" },
	{ T(R40), "1", "0000000001", "0001" },
	{ T(R40), "549755813887", "7fffffffff", "807fffffffff" },
	{ T(R40), "1099511627774", "fffffffffe", "80fffffffffe" },
	{ T(R40), "1099511627775", "ffffffffff", "80ffffffffff" },
	{ T(R40), "1099511627776", 0, 0 },
	{ T(R56), "-1", 0, 0 },
	{ T(R56), "0", "00000000000000", "0000" },
	{ T(R56), "1", "00000000000001", "0001" },
	{ T(R56), "36028797018963967", "7fffffffffffff", "c07fffffffffffff" },
	{ T(R56), "72057594037927934", "fffffffffffffe", "c0fffffffffffffe" },
	{ T(R56), "72057594037927935", "ffffffffffffff", "c0ffffffffffffff" },
	{ T(R56), "72057594037927936", 0, 0 },
	{ T(R57), "-1", 0, 0 },
	{ T(R57), "0", "0000000000000000", "0000" },
	{ T(R57), "1", "0000000000000080", "0001" },
	{ T(R57), "36028797018963968", "4000000000000000", "c080000000000000" },
	{ T(R57), "72057594037927935", "7fffffffffffff80", "c0ffffffffffffff" },
	{ T(R57), "72057594037927936", "8000000000000000", "e00100000000000000" },
	{ T(R57), "72057594037927937", 0, 0 },
	{ T(XU64), "-300", "817f6a00", "8002fed4" },
	{ T(XU64), "-1", "80ff80", "8001ff" },
	{ T(XU64), "0", "000000000000000000", "0000" },
	{ T(XU64), "1", "000000000000000080", "0001" },
	{ T(XU64), "300", "000000000000009600", "10012c" },
	{ T(XU64), "70000", "00000000000088b800", "20011170" },
	{ T(XU64), "9223372036854775807", "3fffffffffffffff80", "707fffffffffffffff" },
	{ T(XU64), "18446744073709551614", "7fffffffffffffff00", "70fffffffffffffffe" },
	{ T(XU64), "18446744073709551615", "7fffffffffffffff80", "70ffffffffffffffff" },
	{ T(X0Max), "0", "008000", "000100" },
	{ T(X0Max), "1", "008080", "000101" },
	{ T(X0Max), "300", "01009600", "0002012c" },
	{ T(X0Max), "70000", "018088b800", "0003011170" },
	{ T(X0Max), "9223372036854775807", "043fffffffffffffff80", "00087fffffffffffffff" },
	{ T(X0Max), "18446744073709551614", "047fffffffffffffff00", "0008fffffffffffffffe" },
	{ T(X0Max), "18446744073709551615", "047fffffffffffffff80", "0008ffffffffffffffff" },
	{ T(R100), "-1", 0, 0 },
	{ T(R100), "0", "00", "00" },
	{ T(R100), "1", "02", "02" },
	{ T(R100), "50", "64", "64" },
	{ T(R100), "99", "c6", "c6" },
	{ T(R100), "100", "c8", "c8" },
	{ T(R100), "101", 0, 0 },
	{ T(R300), "-1", 0, 0 },
	{ T(R300), "0", "0000", "0000" },
	{ T(R300), "1", "0080", "0001" },
	{ T(R300), "150", "4b00", "0096" },
	{ T(R300), "299", "9580", "012b" },
	{ T(R300), "300", "9600", "012c" },
	{ T(R300), "301", 0, 0 },
	{ T(R70000), "-1", 0, 0 },
	{ T(R70000), "0", "000000", "0000" },
	{ T(R70000), "1", "000080", "0001" },
	{ T(R70000), "35000", "445c00", "4088b8" },
	{ T(R70000), "69999", "88b780", "8001116f" },
	{ T(R70000), "70000", "88b800", "80011170" },
	{ T(R70000), "70001", 0, 0 },
	{ T(Lb1000), "0", 0, 0 },
	{ T(Lb1000), "999", 0, 0 },
	{ T(Lb1000), "1000", "00", "00" },
	{ T(Lb1000), "1001", "02", "02" },
	{ T(Lb1000), "1050", "64", "64" },
	{ T(Lb1000), "1099", "c6", "c6" },
	{ T(Lb1000), "1100", "c8", "c8" },
	{ T(Lb1000), "1101", 0, 0 },
	{ T(BigLo), "0", 0, 0 },
	{ T(BigLo), "9223372036854775807", 0, 0 },
	{ T(BigLo), "9223372036854775808", "00", "00" },
	{ T(BigLo), "9223372036854775809", "20", "20" },
	{ T(BigLo), "9223372036854775810", "40", "40" },
	{ T(BigLo), "9223372036854775811", "60", "60" },
	{ T(BigLo), "9223372036854775812", "80", "80" },
	{ T(BigLo), "9223372036854775813", 0, 0 },
	{ T(BigHi), "0", 0, 0 },
	{ T(BigHi), "18446744073709551609", 0, 0 },
	{ T(BigHi), "18446744073709551610", "00", "00" },
	{ T(BigHi), "18446744073709551611", "20", "20" },
	{ T(BigHi), "18446744073709551612", "40", "40" },
	{ T(BigHi), "18446744073709551614", "80", "80" },
	{ T(BigHi), "18446744073709551615", "a0", "a0" },
};

static const struct dec_row dec_rows[] = {
	{ T(SA), "0100", 0, "5" },
	{ T(SA), "0100", 1, "5" },
	{ T(SA), "017f", 0, "132" },
	{ T(SA), "017f", 1, "132" },
	{ T(SA), "01ff", 0, "260" },
	{ T(SA), "01ff", 1, "260" },
	{ T(SA), "0200ff", 0, "260" },
	{ T(SA), "0200ff", 1, "260" },
	{ T(SA), "02ffff", 0, "65540" },
	{ T(SA), "02ffff", 1, "65540" },
	{ T(SA), "087fffffffffffffff", 0, "9223372036854775812" },
	{ T(SA), "087fffffffffffffff", 1, "9223372036854775812" },
	{ T(SA), "08ffffffffffffffff", 0, 0 },
	{ T(SA), "08ffffffffffffffff", 1, 0 },
	{ T(SA), "0780000000000000", 0, "36028797018963973" },
	{ T(SA), "0780000000000000", 1, "36028797018963973" },
	{ T(SA), "0900ffffffffffffffff", 0, 0 },
	{ T(SA), "0900ffffffffffffffff", 1, 0 },
	{ T(SA), "0a00ffffffffffffffff", 0, 0 },
	{ T(SA), "0a00ffffffffffffffff", 1, 0 },
	{ T(SA), "0800000000000000ff", 0, "260" },
	{ T(SA), "0800000000000000ff", 1, "260" },
	{ T(SA), "0100", 0, "5" },
	{ T(SA), "0100", 1, "5" },
	{ T(SB), "0100", 0, "-5" },
	{ T(SB), "0100", 1, "-5" },
	{ T(SB), "017f", 0, "122" },
	{ T(SB), "017f", 1, "122" },
	{ T(SB), "01ff", 0, "250" },
	{ T(SB), "01ff", 1, "250" },
	{ T(SB), "0200ff", 0, "250" },
	{ T(SB), "0200ff", 1, "250" },
	{ T(SB), "02ffff", 0, "65530" },
	{ T(SB), "02ffff", 1, "65530" },
	{ T(SB), "087fffffffffffffff", 0, "9223372036854775802" },
	{ T(SB), "087fffffffffffffff", 1, "9223372036854775802" },
	{ T(SB), "08ffffffffffffffff", 0, 0 },
	{ T(SB), "08ffffffffffffffff", 1, 0 },
	{ T(SB), "0780000000000000", 0, "36028797018963963" },
	{ T(SB), "0780000000000000", 1, "36028797018963963" },
	{ T(SB), "0900ffffffffffffffff", 0, 0 },
	{ T(SB), "0900ffffffffffffffff", 1, 0 },
	{ T(SB), "0a00ffffffffffffffff", 0, 0 },
	{ T(SB), "0a00ffffffffffffffff", 1, 0 },
	{ T(SB), "0800000000000000ff", 0, "250" },
	{ T(SB), "0800000000000000ff", 1, "250" },
	{ T(SB), "0100", 0, "-5" },
	{ T(SB), "0100", 1, "-5" },
	{ T(SC), "0100", 0, "-9223372036854775808" },
	{ T(SC), "0100", 1, "-9223372036854775808" },
	{ T(SC), "017f", 0, "-9223372036854775681" },
	{ T(SC), "017f", 1, "-9223372036854775681" },
	{ T(SC), "01ff", 0, "-9223372036854775553" },
	{ T(SC), "01ff", 1, "-9223372036854775553" },
	{ T(SC), "0200ff", 0, "-9223372036854775553" },
	{ T(SC), "0200ff", 1, "-9223372036854775553" },
	{ T(SC), "02ffff", 0, "-9223372036854710273" },
	{ T(SC), "02ffff", 1, "-9223372036854710273" },
	{ T(SC), "087fffffffffffffff", 0, "-1" },
	{ T(SC), "087fffffffffffffff", 1, "-1" },
	{ T(SC), "08ffffffffffffffff", 0, "9223372036854775807" },
	{ T(SC), "08ffffffffffffffff", 1, "9223372036854775807" },
	{ T(SC), "0780000000000000", 0, "-9187343239835811840" },
	{ T(SC), "0780000000000000", 1, "-9187343239835811840" },
	{ T(SC), "0900ffffffffffffffff", 0, "9223372036854775807" },
	{ T(SC), "0900ffffffffffffffff", 1, "9223372036854775807" },
	{ T(SC), "0a00ffffffffffffffff", 0, 0 },
	{ T(SC), "0a00ffffffffffffffff", 1, 0 },
	{ T(SC), "0800000000000000ff", 0, "-9223372036854775553" },
	{ T(SC), "0800000000000000ff", 1, "-9223372036854775553" },
	{ T(SC), "0100", 0, "-9223372036854775808" },
	{ T(SC), "0100", 1, "-9223372036854775808" },
	{ T(SD), "0100", 0, "1" },
	{ T(SD), "0100", 1, "1" },
	{ T(SD), "017f", 0, "128" },
	{ T(SD), "017f", 1, "128" },
	{ T(SD), "01ff", 0, "256" },
	{ T(SD), "01ff", 1, "256" },
	{ T(SD), "0200ff", 0, "256" },
	{ T(SD), "0200ff", 1, "256" },
	{ T(SD), "02ffff", 0, "65536" },
	{ T(SD), "02ffff", 1, "65536" },
	{ T(SD), "087fffffffffffffff", 0, "9223372036854775808" },
	{ T(SD), "087fffffffffffffff", 1, "9223372036854775808" },
	{ T(SD), "08ffffffffffffffff", 0, 0 },
	{ T(SD), "08ffffffffffffffff", 1, 0 },
	{ T(SD), "0780000000000000", 0, "36028797018963969" },
	{ T(SD), "0780000000000000", 1, "36028797018963969" },
	{ T(SD), "0900ffffffffffffffff", 0, 0 },
	{ T(SD), "0900ffffffffffffffff", 1, 0 },
	{ T(SD), "0a00ffffffffffffffff", 0, 0 },
	{ T(SD), "0a00ffffffffffffffff", 1, 0 },
	{ T(SD), "0800000000000000ff", 0, "256" },
	{ T(SD), "0800000000000000ff", 1, "256" },
	{ T(SD), "0100", 0, "1" },
	{ T(SD), "0100", 1, "1" },
	{ T(R100), "fe", 0, 0 },
	{ T(R100), "fe", 1, 0 },
	{ T(R100), "c8", 0, "100" },
	{ T(R100), "c8", 1, "100" },
	{ T(R100), "ca", 0, 0 },
	{ T(R100), "ca", 1, 0 },
	{ T(R300), "ffff", 0, 0 },
	{ T(R300), "ffff", 1, 0 },
	{ T(R300), "0200", 0, "4" },
	{ T(R300), "0200", 1, 0 },
	{ T(R300), "0190", 0, "3" },
	{ T(R300), "0190", 1, 0 },
	{ T(R300), "012c", 0, "2" },
	{ T(R300), "012c", 1, "300" },
	{ T(R300), "012d", 0, "2" },
	{ T(R300), "012d", 1, 0 },
	{ T(R70000), "ffff80", 0, 0 },
	{ T(R70000), "ffff80", 1, 0 },
	{ T(R70000), "80ffffff", 0, "66047" },
	{ T(R70000), "80ffffff", 1, 0 },
	{ T(R70000), "80011171", 0, "65538" },
	{ T(R70000), "80011171", 1, 0 },
	{ T(R70000), "60011170", 0, "49154" },
	{ T(R70000), "60011170", 1, 0 },
	{ T(R70000), "60011171", 0, "49154" },
	{ T(R70000), "60011171", 1, 0 },
	{ T(R70000), "60ffffff", 0, "49663" },
	{ T(R70000), "60ffffff", 1, 0 },
	{ T(Lb1000), "fe", 0, 0 },
	{ T(Lb1000), "fe", 1, 0 },
	{ T(Lb1000), "c8", 0, "1100" },
	{ T(Lb1000), "c8", 1, "1100" },
	{ T(M5P5), "f0", 0, 0 },
	{ T(M5P5), "f0", 1, 0 },
	{ T(M5P5), "a0", 0, "5" },
	{ T(M5P5), "a0", 1, "5" },
	{ T(M5P5), "50", 0, "0" },
	{ T(M5P5), "50", 1, "0" },
	{ T(BigLo), "a0", 0, 0 },
	{ T(BigLo), "a0", 1, 0 },
	{ T(BigLo), "e0", 0, 0 },
	{ T(BigLo), "e0", 1, 0 },
	{ T(BigHi), "e0", 0, 0 },
	{ T(BigHi), "e0", 1, 0 },
	{ T(R255), "ff", 0, "255" },
	{ T(R255), "ff", 1, "255" },
	{ T(R255), "00", 0, "0" },
	{ T(R255), "00", 1, "0" },
	{ T(R256), "ffff", 0, 0 },
	{ T(R256), "ffff", 1, 0 },
	{ T(R256), "0100", 0, "2" },
	{ T(R256), "0100", 1, "256" },
	{ T(R256), "00", 0, 0 },
	{ T(R256), "00", 1, 0 },
};

static size_t
unhex(const char *hex, uint8_t *buf, size_t size) {
	size_t i, n = strlen(hex) / 2;
	assert(n <= size);
	for(i = 0; i < n; i++) {
		unsigned int b;
		int r = sscanf(hex + 2 * i, "%2x", &b);
		assert(r == 1);
		buf[i] = b;
	}
	return n;
}

static void
xer_string(const asn_TYPE_descriptor_t *td, const void *sptr, char *out,
           size_t size) {
	asn_enc_rval_t er = asn_encode_to_buffer(0, ATS_BASIC_XER, td, sptr,
	                                         out, size - 1);
	assert(er.encoded >= 0 && (size_t)er.encoded < size);
	out[er.encoded] = '\0';
	while(er.encoded > 0 && out[er.encoded - 1] == '\n')
		out[--er.encoded] = '\0';
}

static void
check_enc(const struct enc_row *r, int aligned) {
	enum asn_transfer_syntax ts =
		aligned ? ATS_ALIGNED_BASIC_PER : ATS_UNALIGNED_BASIC_PER;
	const char *want = aligned ? r->aper : r->uper;
	char xml[256], before[256], after[256];
	uint8_t buf[64], wbuf[64];
	void *in = 0, *out = 0;
	asn_dec_rval_t dr;
	asn_enc_rval_t er;

	snprintf(xml, sizeof(xml), "<%s>%s</%s>", r->td->name, r->value,
	         r->td->name);
	dr = asn_decode(0, ATS_BASIC_XER, r->td, &in, xml, strlen(xml));
	assert(dr.code == RC_OK);
	xer_string(r->td, in, before, sizeof(before));

	memset(buf, 0, sizeof(buf));
	er = asn_encode_to_buffer(0, ts, r->td, in, buf, sizeof(buf));
	if(!want) {
		assert(er.encoded < 0);
		ASN_STRUCT_FREE(*r->td, in);
		return;
	}
	assert(er.encoded == (ssize_t)(strlen(want) / 2));
	{
		size_t n = unhex(want, wbuf, sizeof(wbuf));
		assert(memcmp(buf, wbuf, n) == 0);
	}

	dr = asn_decode(0, ts, r->td, &out, buf, sizeof(buf));
	assert(dr.code == RC_OK);
	xer_string(r->td, out, after, sizeof(after));
	assert(strcmp(before, after) == 0);
	ASN_STRUCT_FREE(*r->td, in);
	ASN_STRUCT_FREE(*r->td, out);
}

static void
check_dec(const struct dec_row *r) {
	uint8_t buf[64];
	char got[256];
	void *out = 0;
	char want[256];
	size_t n;
	asn_dec_rval_t dr;

	memset(buf, 0, sizeof(buf));
	n = unhex(r->hex, buf, sizeof(buf));
	dr = asn_decode(0, r->aligned ? ATS_ALIGNED_BASIC_PER
	                              : ATS_UNALIGNED_BASIC_PER,
	                r->td, &out, buf, n);
	if(!r->value) {
		assert(dr.code != RC_OK);
	} else {
		assert(dr.code == RC_OK);
		xer_string(r->td, out, got, sizeof(got));
		snprintf(want, sizeof(want), "<%s>%s</%s>", r->td->name,
		         r->value, r->td->name);
		assert(strcmp(got, want) == 0);
	}
	if(out) ASN_STRUCT_FREE(*r->td, out);
}

int
main() {
	size_t i;

	for(i = 0; i < NELEM(enc_rows); i++) {
		check_enc(&enc_rows[i], 0);
		check_enc(&enc_rows[i], 1);
	}
	for(i = 0; i < NELEM(dec_rows); i++)
		check_dec(&dec_rows[i]);

	return 0;
}

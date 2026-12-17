//go:build amd64 || arm64

// errors.go — the ONE shared Go error model. The Error
// type, one Code constant per C asn1cgo_err_code, and ONE exported sentinel
// per code live here, in the rt module, exactly once; every spec
// package returns *rt.Error, so errors.Is works uniformly across specs
// — including a mixed-spec test asserting errors from two spec
// packages against the same sentinel.
//
// The C side of this package is the canonical rt/err.h + err.c (identical
// across every spec package, byte for byte). This file is the single source: the generator copies it into
// the rt module verbatim; the identity check compares
// the copy to THIS file, never to generator output.
//
// Single cgo surface: the arena bridge functions
// ride here, not in a separate cgo.go. The published preamble carries only
// what consumers need — the include path, the libs the skeleton subset
// links, and the headers. Compile strictness for consumers comes from
// CGO_CFLAGS in the consumer's environment, not from this file.
//
// OER: generated trees made with -no-gen-OER compile their C with
// -DASN_DISABLE_OER_SUPPORT; this module defines it by default too. Trees
// generated with OER enabled also work for APER without any tag (the OER
// codec pointers are just NULL). `-tags asn1cgo_oer` only compiles the
// runtime's OER codec in; the generated Go API has no OER entry points, so it matters
// only if you call the C OER functions yourself.
//
// JER: this module defines ASN_ENABLE_JER_SUPPORT, so the JER (X.697)
// codec is always compiled in. The descriptor layout is the same with or
// without it, so trees generated without -gen-JER link and behave as
// before; trees generated with -gen-JER get EncodeJER / DecodeJER<T>.
package rt

/*
#cgo CFLAGS: -I${SRCDIR} -DASN_ENABLE_JER_SUPPORT -DASN1CGO_OPEN_KEY_STRICT
#cgo !asn1cgo_oer CFLAGS: -DASN_DISABLE_OER_SUPPORT
#cgo LDFLAGS: -lm -lpthread
#include "arena.h"
#include "err.h"
*/
import "C"

// ArenaBalance reports the process-global live-arena count (arena.c's
// balance counter): 0 == every arena created was freed. It may be read
// concurrently with other calls but is exact only when no calls are in
// flight. Tests assert this after EVERY decode/error path.
func ArenaBalance() int64 { return int64(C.asn1cgo_arena_balance()) }

// ArenaFailAt arms the deterministic allocation-fault hook
// E_ALLOC injection (n-th rt allocation EVENT returns NULL, 1-based;
// n<=0 disables injection but keeps counting events). Test-only and
// single-threaded: it works only when built with -tags asn1cgo_faults
// and is a no-op otherwise.
func ArenaFailAt(n int64) { C.asn1cgo_arena_fail_at(C.int64_t(n)) }

// ArenaEvents reports the rt allocation-event count since the last
// ArenaFailAt arm (always 0 without -tags asn1cgo_faults). The sweep reads it after an un-injected run
// (ArenaFailAt(0)) to get that run's total N, then sweeps n = 1..N.
func ArenaEvents() uint64 { return uint64(C.asn1cgo_arena_events()) }

// Code mirrors asn1cgo_err_code one-for-one . The Ok code is
// CodeOk (not Ok): the Err-prefixed names are the SENTINELS below — one
// namespace, twelve members, no collision between a Code const and the
// error value of the same name.
type Code int

const (
	CodeOk            Code = 0
	CodeArg           Code = -1
	CodeAlloc         Code = -2
	CodeConstraint    Code = -3
	CodeEncode        Code = -4
	CodeDecode        Code = -5
	CodeTrailing      Code = -6
	CodeChoiceNothing Code = -7
	CodeChoiceBad     Code = -8
	CodeIOCUnknown    Code = -9
	CodeIOCMismatch   Code = -10
	CodeDepth         Code = -11
	CodeInternal      Code = -12
)

// One exported sentinel per code:
// errors.Is(err, rt.ErrConstraint), errors.Is(err, rt.ErrDecode), ...
// Each is a distinct *codeError value; Is matches by Code, so a sentinel
// from this package matches an *Error returned by ANY spec package.
var (
	ErrArg           = &codeError{CodeArg, "asn1cgo: NULL argument"}
	ErrAlloc         = &codeError{CodeAlloc, "asn1cgo: allocation failed"}
	ErrConstraint    = &codeError{CodeConstraint, "asn1cgo: constraint violation"}
	ErrEncode        = &codeError{CodeEncode, "asn1cgo: encode failed"}
	ErrDecode        = &codeError{CodeDecode, "asn1cgo: decode failed"}
	ErrTrailing      = &codeError{CodeTrailing, "asn1cgo: trailing bytes after PDU"}
	ErrChoiceNothing = &codeError{CodeChoiceNothing, "asn1cgo: CHOICE present == NOTHING"}
	ErrChoiceBad     = &codeError{CodeChoiceBad, "asn1cgo: CHOICE present out of range or alt nil"}
	ErrIOCUnknown    = &codeError{CodeIOCUnknown, "asn1cgo: unknown IOC id"}
	ErrIOCMismatch   = &codeError{CodeIOCMismatch, "asn1cgo: IOC id, value mismatch"}
	ErrDepth         = &codeError{CodeDepth, "asn1cgo: recursion depth exceeded"}
	ErrInternal      = &codeError{CodeInternal, "asn1cgo: internal invariant violated"}
)

// Reason says why a PER/APER decode failed. The values mirror the C
// asn_dec_diag_reason_e one-for-one. ReasonNone means nothing was recorded:
// the error is not a PER/APER decode failure, or the decoder gave no detail.
type Reason int

const (
	ReasonNone        Reason = 0  // nothing recorded
	ReasonTruncated   Reason = 1  // input ended too early
	ReasonIntRange    Reason = 2  // integer outside the allowed range or the native type
	ReasonLength      Reason = 3  // bad length, SIZE or element count
	ReasonChoiceIndex Reason = 4  // CHOICE alternative index out of range
	ReasonEnumIndex   Reason = 5  // ENUMERATED value or index not defined
	ReasonExtension   Reason = 6  // bad extension bitmap, open type or missing member
	ReasonUnsupported Reason = 7  // not supported by this type or build
	ReasonAlloc       Reason = 8  // memory allocation failed
	ReasonStack       Reason = 9  // C stack budget exceeded
	ReasonOther       Reason = 10 // any other failure
)

// String returns a short description of r.
func (r Reason) String() string {
	switch r {
	case ReasonNone:
		return "none"
	case ReasonTruncated:
		return "input truncated"
	case ReasonIntRange:
		return "value out of range"
	case ReasonLength:
		return "bad length or size"
	case ReasonChoiceIndex:
		return "CHOICE index out of range"
	case ReasonEnumIndex:
		return "ENUMERATED value not defined"
	case ReasonExtension:
		return "bad extension or open type"
	case ReasonUnsupported:
		return "not supported"
	case ReasonAlloc:
		return "out of memory"
	case ReasonStack:
		return "C stack budget exceeded"
	case ReasonOther:
		return "invalid data"
	}
	return "reason " + itoa(uintptr(r))
}

// Sentinels for groups of decode reasons. An *Error with Code CodeDecode
// also matches ErrDecode. ErrConstraint is NOT matched by decoder failures:
// it is only the post-decode constraint check.
var (
	// ErrOutOfRange matches ReasonIntRange and ReasonLength.
	ErrOutOfRange = &reasonError{ReasonIntRange, "asn1cgo: decoded value out of range"}
	// ErrTruncated matches ReasonTruncated.
	ErrTruncated = &reasonError{ReasonTruncated, "asn1cgo: input truncated"}
)

// reasonError is the type of ErrOutOfRange and ErrTruncated.
type reasonError struct {
	reason Reason
	msg    string
}

func (e *reasonError) Error() string { return e.msg }

// codeError is the sentinel's type: a Code + message pair. Exported
// sentinels are *codeError values; Is compares Codes, not pointers.
type codeError struct {
	code Code
	msg  string
}

func (e *codeError) Error() string { return e.msg }

// Error is the one error type every spec package's glue returns.
// The old per-package asn1cgoError is retired. TypeName/Field
// name the innermost ASN.1 type/member; Message carries the constraint
// path or codec message.
//
// For a failed PER/APER decode (Code == CodeDecode) the last three fields say
// why: Reason, CType (the innermost C type that failed, which may be a
// member type rather than TypeName) and BitOffset (bits from the start of
// the input, -1 when unknown). They are ReasonNone, "" and -1 otherwise.
// Build an Error by hand with BitOffset 0 only if you mean bit 0.
type Error struct {
	Code      Code
	TypeName  string
	Field     string
	Message   string
	Reason    Reason
	CType     string
	BitOffset int64
}

func (e *Error) Error() string {
	s := "asn1cgo code=" + itoa(uintptr(-e.Code)) + " type=" + e.TypeName
	if e.Field != "" {
		s += " field=" + e.Field
	}
	if e.Message != "" {
		s += " msg=" + e.Message
	}
	return s
}

// Is matches the exported sentinel of e.Code: errors.Is on a
// returned *Error is true against exactly one rt sentinel.
func (e *Error) Is(target error) bool {
	switch t := target.(type) {
	case *codeError:
		return e.Code == t.code
	case *reasonError:
		if e.Code != CodeDecode {
			return false
		}
		if t.reason == ReasonIntRange {
			return e.Reason == ReasonIntRange || e.Reason == ReasonLength
		}
		return e.Reason == t.reason
	}
	return false
}

// goErr copies a C asn1cgo_err into a fresh *Error. The C struct's type and
// field strings are static strings from the generated/converter code (never
// freed); msg is a fixed in-struct array. The copy is made immediately, so
// nothing aliases C memory beyond the call.
func goErr(cerr *C.asn1cgo_err) error {
	if cerr == nil || cerr.code == 0 {
		return nil
	}
	e := &Error{Code: Code(cerr.code), BitOffset: -1}
	if cerr.type_name != nil {
		e.TypeName = C.GoString(cerr.type_name)
	}
	if cerr.field != nil {
		e.Field = C.GoString(cerr.field)
	}
	e.Message = C.GoStringN(&cerr.msg[0], C.int(C.asn1cgo_err_msg_len(cerr)))
	if cerr.dec_reason != 0 {
		e.Reason = Reason(cerr.dec_reason)
		if cerr.dec_type != nil {
			e.CType = C.GoString(cerr.dec_type)
		}
		e.BitOffset = int64(cerr.dec_bit)
	}
	return e
}

// itoa is the decimal formatter shared with the glue/layout files (the
// layout.go form; uintptr-typed, values here are always >= 0).
func itoa(v uintptr) string {
	if v == 0 {
		return "0"
	}
	var buf [20]byte
	i := len(buf)
	for v > 0 {
		i--
		buf[i] = byte('0' + v%10)
		v /= 10
	}
	return string(buf[i:])
}

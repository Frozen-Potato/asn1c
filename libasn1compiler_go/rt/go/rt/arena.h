/*
 * asn1cgo arena.
 * Chunked bump allocator. Chunks are a singly-linked list, never realloc'd,
 * so handed-out pointers are stable for the arena's lifetime. All
 * allocations are zero-filled. Used only for Flat/Tree *output*
 * (`_from_tree` results); Tree memory built *to* the codec is calloc/free'd
 * (the arena-free rule), because ASN_STRUCT_FREE -> FREEMEM -> free.
 */
#ifndef ASN1CGO_RT_ARENA_H
#define ASN1CGO_RT_ARENA_H

#include <stddef.h>
#include <stdint.h>

typedef struct asn1cgo_arena asn1cgo_arena;

/* NULL on OOM. first_chunk = size of the initial chunk (0 => default). */
asn1cgo_arena *asn1cgo_arena_new(size_t first_chunk);

/* Zeroed; n bytes (n == 0 is served as 1), aligned to align (power-of-two).
 * NULL on OOM. */
void *asn1cgo_arena_alloc(asn1cgo_arena *, size_t n, size_t align);

/* Frees all chunks; the arena handle is invalid after. */
void asn1cgo_arena_free(asn1cgo_arena *);

/* Bytes handed out so far (for tests / sizing-pass reconciliation). */
size_t asn1cgo_arena_used(const asn1cgo_arena *);


/* calloc() for the generated encode-side converters, which build the asn1c
 * Tree on the heap (freed by ASN_STRUCT_FREE -> free()). Behaves exactly like
 * calloc, but under ASN1CGO_ARENA_FAULTS each call is one counted allocation
 * event, so the fault sweep reaches the encode path. NULL on OOM/injection. */
void *asn1cgo_calloc(size_t nmemb, size_t size);

/* The Go encode side's single backing block (fixed structs + payloads).
 * Plain malloc (NOT zeroed; the Go caller zero-fills it), NULL on OOM —
 * unlike cgo's C.malloc, which aborts the process. Under
 * ASN1CGO_ARENA_FAULTS each call is one counted allocation event. Release
 * with asn1cgo_block_free (plain free). n == 0 is the caller's concern. */
void *asn1cgo_block_alloc(size_t n);
void asn1cgo_block_free(void *p);

/* ---- Arena balance + fault injection ----
 * Balance: arena_new increments (once the arena fully exists), arena_free
 * decrements a process-global live-arena counter (relaxed atomics);
 * asn1cgo_arena_balance() == 0 means every arena created was freed. It may
 * be read concurrently with other calls but is EXACT only when no
 * new/free calls are in flight (tests assert it after every path).
 *
 * Fault hook: TEST-ONLY and SINGLE-THREADED. Compiled in only when the rt
 * is built with -DASN1CGO_ARENA_FAULTS (Go build tag asn1cgo_faults);
 * otherwise asn1cgo_arena_fail_at() is a no-op and
 * asn1cgo_arena_events() returns 0. With it,
 * asn1cgo_arena_fail_at(n) makes the n-th rt ALLOCATION EVENT return NULL
 * (1-based; n<=0 disables injection but keeps counting). An "event" is one
 * arena_new call, the first-chunk allocation inside it, plus each
 * arena_alloc call that passes its !a guard, plus each
 * asn1cgo_calloc call — i.e. every rt allocation the E_ALLOC failure paths
 * in the generated code can see. (asn1c's own internal allocations inside
 * the skeletons are not counted.)
 * The sweep is n = 1..asn1cgo_arena_events() (the event count of the
 * un-injected run, read after asn1cgo_arena_fail_at(0) + the call). */
int64_t asn1cgo_arena_balance(void);
void asn1cgo_arena_fail_at(int64_t n);
uint64_t asn1cgo_arena_events(void);

#endif /* ASN1CGO_RT_ARENA_H */

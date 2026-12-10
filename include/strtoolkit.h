#ifndef STRTOOLKIT_H
#define STRTOOLKIT_H

#include <stdbool.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(__GNUC__) || defined(__clang__)
#define STRING_WARN_UNUSED __attribute__((warn_unused_result))
#else
#define STRING_WARN_UNUSED
#endif

typedef enum
{
    STRING_OK = 0,
    STRING_ERR_OVERFLOW,
    STRING_ERR_INVALID,
    STRING_ERR_ALLOC
} StringStatus;

/* Non-owning view of a byte range. Not necessarily NUL-terminated. */
typedef struct
{
    const char *data;
    size_t count;
} String_View;

/* Inline fixed-capacity owned string types. The +1 leaves room for the NUL. */
#define INLINE_STRING_DEFINE_SIZE(N)                                           \
    typedef struct                                                             \
    {                                                                          \
        size_t len;                                                            \
        char data[(N) + 1];                                                    \
    } InlineString##N

INLINE_STRING_DEFINE_SIZE(8);
INLINE_STRING_DEFINE_SIZE(16);
INLINE_STRING_DEFINE_SIZE(32);
INLINE_STRING_DEFINE_SIZE(64);
INLINE_STRING_DEFINE_SIZE(128);
INLINE_STRING_DEFINE_SIZE(256);
INLINE_STRING_DEFINE_SIZE(512);
INLINE_STRING_DEFINE_SIZE(1024);
INLINE_STRING_DEFINE_SIZE(4096);
INLINE_STRING_DEFINE_SIZE(65536);

#undef INLINE_STRING_DEFINE_SIZE

/* Heap-backed string with an optional hard byte limit (excluding NUL).
 * max_cap == 0 means unbounded (up to SIZE_MAX - 1). */
typedef struct
{
    char *data;
    size_t len;
    size_t cap;
    size_t max_cap;
} HeapString;

/* Low-level fixed-buffer operations (cap includes room for trailing NUL). */
STRING_WARN_UNUSED StringStatus
fbuf_assign_c(char *dst, size_t cap, size_t *len, const char *src);
STRING_WARN_UNUSED StringStatus fbuf_assign_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
);
STRING_WARN_UNUSED StringStatus
fbuf_assign_trunc_c(char *dst, size_t cap, size_t *len, const char *src);
STRING_WARN_UNUSED StringStatus fbuf_assign_trunc_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
);

STRING_WARN_UNUSED StringStatus
fbuf_append_c(char *dst, size_t cap, size_t *len, const char *src);
STRING_WARN_UNUSED StringStatus fbuf_append_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
);
STRING_WARN_UNUSED StringStatus
fbuf_append_trunc_c(char *dst, size_t cap, size_t *len, const char *src);
STRING_WARN_UNUSED StringStatus fbuf_append_trunc_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
);
STRING_WARN_UNUSED StringStatus
fbuf_append_ch(char *dst, size_t cap, size_t *len, char c);

void fbuf_clear(char *dst, size_t *len);

/* Convenience macros for InlineStringN structs (pass an lvalue without side
 * effects). */
#define inline_str_assign_c(s, src)                                            \
    fbuf_assign_c((s).data, sizeof((s).data), &(s).len, (src))
#define inline_str_assign_range(s, src, n)                                     \
    fbuf_assign_range((s).data, sizeof((s).data), &(s).len, (src), (n))
#define inline_str_assign_sv(s, v)                                             \
    fbuf_assign_range((s).data, sizeof((s).data), &(s).len, (v).data, (v).count)

#define inline_str_assign_trunc_c(s, src)                                      \
    fbuf_assign_trunc_c((s).data, sizeof((s).data), &(s).len, (src))
#define inline_str_assign_trunc_range(s, src, n)                               \
    fbuf_assign_trunc_range((s).data, sizeof((s).data), &(s).len, (src), (n))
#define inline_str_assign_trunc_sv(s, v)                                       \
    fbuf_assign_trunc_range(                                                   \
        (s).data, sizeof((s).data), &(s).len, (v).data, (v).count              \
    )

#define inline_str_append_c(s, src)                                            \
    fbuf_append_c((s).data, sizeof((s).data), &(s).len, (src))
#define inline_str_append_range(s, src, n)                                     \
    fbuf_append_range((s).data, sizeof((s).data), &(s).len, (src), (n))
#define inline_str_append_sv(s, v)                                             \
    fbuf_append_range((s).data, sizeof((s).data), &(s).len, (v).data, (v).count)
#define inline_str_append_ch(s, c)                                             \
    fbuf_append_ch((s).data, sizeof((s).data), &(s).len, (c))

#define inline_str_append_trunc_c(s, src)                                      \
    fbuf_append_trunc_c((s).data, sizeof((s).data), &(s).len, (src))
#define inline_str_append_trunc_range(s, src, n)                               \
    fbuf_append_trunc_range((s).data, sizeof((s).data), &(s).len, (src), (n))
#define inline_str_append_trunc_sv(s, v)                                       \
    fbuf_append_trunc_range(                                                   \
        (s).data, sizeof((s).data), &(s).len, (v).data, (v).count              \
    )

#define inline_str_clear(s) fbuf_clear((s).data, &(s).len)

/* HeapString lifecycle */
HeapString heap_str_init(size_t max_cap);
STRING_WARN_UNUSED StringStatus heap_str_reserve(HeapString *s, size_t min_cap);
void heap_str_clear(HeapString *s);
void heap_str_free(HeapString *s);

/* HeapString assignment */
STRING_WARN_UNUSED StringStatus
heap_str_assign_c(HeapString *s, const char *src);
STRING_WARN_UNUSED StringStatus
heap_str_assign_range(HeapString *s, const char *src, size_t n);
STRING_WARN_UNUSED StringStatus
heap_str_assign_sv(HeapString *s, String_View v);

STRING_WARN_UNUSED StringStatus
heap_str_assign_trunc_c(HeapString *s, const char *src);
STRING_WARN_UNUSED StringStatus
heap_str_assign_trunc_range(HeapString *s, const char *src, size_t n);
STRING_WARN_UNUSED StringStatus
heap_str_assign_trunc_sv(HeapString *s, String_View v);

/* HeapString appending */
STRING_WARN_UNUSED StringStatus
heap_str_append_c(HeapString *s, const char *src);
STRING_WARN_UNUSED StringStatus
heap_str_append_range(HeapString *s, const char *src, size_t n);
STRING_WARN_UNUSED StringStatus
heap_str_append_sv(HeapString *s, String_View v);
STRING_WARN_UNUSED StringStatus heap_str_append_ch(HeapString *s, char c);

STRING_WARN_UNUSED StringStatus
heap_str_append_trunc_c(HeapString *s, const char *src);
STRING_WARN_UNUSED StringStatus
heap_str_append_trunc_range(HeapString *s, const char *src, size_t n);
STRING_WARN_UNUSED StringStatus
heap_str_append_trunc_sv(HeapString *s, String_View v);

/* Shared byte/string helpers */
bool bytes_eq(const char *a, size_t alen, const char *b, size_t blen);
bool bytes_eq_c(const char *a, size_t alen, const char *b);
bool heap_str_eq(const HeapString *a, const HeapString *b);
bool heap_str_eq_c(const HeapString *a, const char *b);
String_View heap_str_view(const HeapString *s);
void heap_str_fprint(FILE *out, const HeapString *s);

/* String views */
String_View sv(const char *cstr);
String_View sv_from_parts(const char *data, size_t count);

void sv_chop_left(String_View *s, size_t n);
void sv_chop_right(String_View *s, size_t n);
void sv_trim_left(String_View *s);
void sv_trim_right(String_View *s);
void sv_trim(String_View *s);
String_View sv_chop_by_delim(String_View *s, char delim);
String_View sv_chop_by_type(String_View *s, int (*istype)(int));
String_View sv_chop_until_type(String_View *s, int (*istype)(int));

bool sv_eq(String_View a, String_View b);
bool sv_eq_c(String_View a, const char *b);
void sv_fprint(FILE *out, String_View v);

/* Compile-time literal view helper (use only with string literals). */
#define SV_LIT(literal) sv_from_parts((literal), sizeof(literal) - 1)

/* Fatal contract check for invariants */
static inline void str_check_status(
    StringStatus status, const char *what, const char *file, int line
)
{
    if (status == STRING_OK) {
        return;
    }
    fprintf(
        stderr,
        "%s:%d: %s: string error %d\n",
        file ? file : "<unknown>",
        line,
        what ? what : "<string>",
        (int)status
    );
    abort();
}

#define CHECK_STRING(expr) str_check_status((expr), #expr, __FILE__, __LINE__)

#endif

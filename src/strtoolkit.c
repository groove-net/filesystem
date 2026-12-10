#include "strtoolkit.h"

#include <ctype.h>
#include <stdint.h>
#include <string.h>

#define HEAP_STR_INITIAL_CAP 16

/* --- Fixed buffer helpers --- */

StringStatus
fbuf_assign_range(char *dst, size_t cap, size_t *len, const char *src, size_t n)
{
    if (!dst || !len || cap == 0 || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }
    if (n >= cap) {
        return STRING_ERR_OVERFLOW;
    }
    if (n != 0 && src != dst) {
        memmove(dst, src, n);
    }
    dst[n] = '\0';
    *len = n;
    return STRING_OK;
}

StringStatus fbuf_assign_c(char *dst, size_t cap, size_t *len, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return fbuf_assign_range(dst, cap, len, src, strlen(src));
}

StringStatus fbuf_assign_trunc_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
)
{
    size_t copy;

    if (!dst || !len || cap == 0 || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }
    copy = n < cap - 1 ? n : cap - 1;
    if (copy != 0 && src != dst) {
        memmove(dst, src, copy);
    }
    dst[copy] = '\0';
    *len = copy;
    return n > copy ? STRING_ERR_OVERFLOW : STRING_OK;
}

StringStatus
fbuf_assign_trunc_c(char *dst, size_t cap, size_t *len, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return fbuf_assign_trunc_range(dst, cap, len, src, strlen(src));
}

StringStatus
fbuf_append_range(char *dst, size_t cap, size_t *len, const char *src, size_t n)
{
    if (!dst || !len || cap == 0 || *len >= cap || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }
    if (n > cap - 1 - *len) {
        return STRING_ERR_OVERFLOW;
    }
    if (n != 0) {
        memmove(dst + *len, src, n);
    }
    *len += n;
    dst[*len] = '\0';
    return STRING_OK;
}

StringStatus fbuf_append_c(char *dst, size_t cap, size_t *len, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return fbuf_append_range(dst, cap, len, src, strlen(src));
}

StringStatus fbuf_append_trunc_range(
    char *dst, size_t cap, size_t *len, const char *src, size_t n
)
{
    size_t available;
    size_t copy;

    if (!dst || !len || cap == 0 || *len >= cap || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }
    available = cap - 1 - *len;
    copy = n < available ? n : available;
    if (copy != 0) {
        memmove(dst + *len, src, copy);
    }
    *len += copy;
    dst[*len] = '\0';
    return n > copy ? STRING_ERR_OVERFLOW : STRING_OK;
}

StringStatus
fbuf_append_trunc_c(char *dst, size_t cap, size_t *len, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return fbuf_append_trunc_range(dst, cap, len, src, strlen(src));
}

StringStatus fbuf_append_ch(char *dst, size_t cap, size_t *len, char c)
{
    if (!dst || !len || cap == 0 || *len >= cap) {
        return STRING_ERR_INVALID;
    }
    if (*len >= cap - 1) {
        return STRING_ERR_OVERFLOW;
    }
    dst[(*len)++] = c;
    dst[*len] = '\0';
    return STRING_OK;
}

void fbuf_clear(char *dst, size_t *len)
{
    if (!dst || !len) {
        return;
    }
    *len = 0;
    dst[0] = '\0';
}

/* --- HeapString helpers --- */

static size_t heap_str_effective_max(const HeapString *s)
{
    if (!s || s->max_cap == 0) {
        return SIZE_MAX - 1;
    }
    return s->max_cap;
}

static bool heap_str_valid_state(const HeapString *s)
{
    if (!s) {
        return false;
    }
    if (s->cap > heap_str_effective_max(s)) {
        return false;
    }
    if (s->len > s->cap) {
        return false;
    }
    if (s->cap > 0 && !s->data) {
        return false;
    }
    if (s->data && s->data[s->len] != '\0') {
        return false;
    }
    return true;
}

static StringStatus heap_str_grow_to(HeapString *s, size_t needed)
{
    size_t limit = heap_str_effective_max(s);
    size_t next_cap;
    char *grown;

    if (needed > limit) {
        return STRING_ERR_OVERFLOW;
    }
    if (needed <= s->cap) {
        return STRING_OK;
    }

    next_cap = s->cap > 0 ? s->cap : HEAP_STR_INITIAL_CAP;
    if (next_cap > limit) {
        next_cap = limit;
    }
    while (next_cap < needed) {
        if (next_cap > limit / 2) {
            next_cap = limit;
            break;
        }
        next_cap *= 2;
    }

    if (next_cap == SIZE_MAX) {
        return STRING_ERR_OVERFLOW;
    }
    grown = (char *)realloc(s->data, next_cap + 1);
    if (!grown) {
        return STRING_ERR_ALLOC;
    }

    s->data = grown;
    s->cap = next_cap;
    s->data[s->len] = '\0';
    return STRING_OK;
}

HeapString heap_str_init(size_t max_cap)
{
    HeapString s;
    s.data = NULL;
    s.len = 0;
    s.cap = 0;
    s.max_cap = max_cap;
    return s;
}

StringStatus heap_str_reserve(HeapString *s, size_t min_cap)
{
    if (!heap_str_valid_state(s)) {
        return STRING_ERR_INVALID;
    }
    return heap_str_grow_to(s, min_cap);
}

void heap_str_clear(HeapString *s)
{
    if (!s) {
        return;
    }
    s->len = 0;
    if (s->data) {
        s->data[0] = '\0';
    }
}

void heap_str_free(HeapString *s)
{
    if (!s) {
        return;
    }
    free(s->data);
    s->data = NULL;
    s->len = 0;
    s->cap = 0;
}

StringStatus heap_str_assign_range(HeapString *s, const char *src, size_t n)
{
    StringStatus st;

    if (!heap_str_valid_state(s) || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }
    if (n > heap_str_effective_max(s)) {
        return STRING_ERR_OVERFLOW;
    }

    st = heap_str_grow_to(s, n);
    if (st != STRING_OK) {
        return st;
    }

    if (n != 0 && src != s->data) {
        memmove(s->data, src, n);
    }
    s->len = n;
    s->data[s->len] = '\0';
    return STRING_OK;
}

StringStatus heap_str_assign_c(HeapString *s, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return heap_str_assign_range(s, src, strlen(src));
}

StringStatus heap_str_assign_sv(HeapString *s, String_View v)
{
    return heap_str_assign_range(s, v.data, v.count);
}

StringStatus heap_str_assign_trunc_range(HeapString *s, const char *src, size_t n)
{
    size_t limit;
    size_t copy;
    StringStatus st;

    if (!heap_str_valid_state(s) || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }

    limit = heap_str_effective_max(s);
    copy = n < limit ? n : limit;

    st = heap_str_grow_to(s, copy);
    if (st != STRING_OK) {
        return st;
    }

    if (copy != 0 && src != s->data) {
        memmove(s->data, src, copy);
    }
    s->len = copy;
    s->data[s->len] = '\0';
    return n > copy ? STRING_ERR_OVERFLOW : STRING_OK;
}

StringStatus heap_str_assign_trunc_c(HeapString *s, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return heap_str_assign_trunc_range(s, src, strlen(src));
}

StringStatus heap_str_assign_trunc_sv(HeapString *s, String_View v)
{
    return heap_str_assign_trunc_range(s, v.data, v.count);
}

StringStatus heap_str_append_range(HeapString *s, const char *src, size_t n)
{
    size_t limit;
    size_t needed;
    StringStatus st;

    if (!heap_str_valid_state(s) || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }

    limit = heap_str_effective_max(s);
    if (n > limit - s->len) {
        return STRING_ERR_OVERFLOW;
    }
    needed = s->len + n;

    st = heap_str_grow_to(s, needed);
    if (st != STRING_OK) {
        return st;
    }

    if (n != 0) {
        memmove(s->data + s->len, src, n);
    }
    s->len = needed;
    s->data[s->len] = '\0';
    return STRING_OK;
}

StringStatus heap_str_append_c(HeapString *s, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return heap_str_append_range(s, src, strlen(src));
}

StringStatus heap_str_append_sv(HeapString *s, String_View v)
{
    return heap_str_append_range(s, v.data, v.count);
}

StringStatus heap_str_append_ch(HeapString *s, char c)
{
    return heap_str_append_range(s, &c, 1);
}

StringStatus heap_str_append_trunc_range(HeapString *s, const char *src, size_t n)
{
    size_t limit;
    size_t remaining;
    size_t copy;
    size_t needed;
    StringStatus st;

    if (!heap_str_valid_state(s) || (!src && n != 0)) {
        return STRING_ERR_INVALID;
    }

    limit = heap_str_effective_max(s);
    remaining = limit - s->len;
    copy = n < remaining ? n : remaining;
    needed = s->len + copy;

    st = heap_str_grow_to(s, needed);
    if (st != STRING_OK) {
        return st;
    }

    if (copy != 0) {
        memmove(s->data + s->len, src, copy);
    }
    s->len = needed;
    s->data[s->len] = '\0';
    return n > copy ? STRING_ERR_OVERFLOW : STRING_OK;
}

StringStatus heap_str_append_trunc_c(HeapString *s, const char *src)
{
    if (!src) {
        return STRING_ERR_INVALID;
    }
    return heap_str_append_trunc_range(s, src, strlen(src));
}

StringStatus heap_str_append_trunc_sv(HeapString *s, String_View v)
{
    return heap_str_append_trunc_range(s, v.data, v.count);
}

/* --- Shared & String_View helpers --- */

bool bytes_eq(const char *a, size_t alen, const char *b, size_t blen)
{
    if (alen != blen) {
        return false;
    }
    if (alen == 0) {
        return true;
    }
    if (!a || !b) {
        return false;
    }
    return memcmp(a, b, alen) == 0;
}

bool bytes_eq_c(const char *a, size_t alen, const char *b)
{
    if (!b) {
        return false;
    }
    return bytes_eq(a, alen, b, strlen(b));
}

bool heap_str_eq(const HeapString *a, const HeapString *b)
{
    if (!a || !b) {
        return false;
    }
    return bytes_eq(a->data, a->len, b->data, b->len);
}

bool heap_str_eq_c(const HeapString *a, const char *b)
{
    if (!a) {
        return false;
    }
    return bytes_eq_c(a->data, a->len, b);
}

String_View heap_str_view(const HeapString *s)
{
    if (!s) {
        return sv_from_parts(NULL, 0);
    }
    return sv_from_parts(s->data, s->len);
}

void heap_str_fprint(FILE *out, const HeapString *s)
{
    if (!out || !s || !s->data || s->len == 0) {
        return;
    }
    fwrite(s->data, 1, s->len, out);
}

String_View sv_from_parts(const char *data, size_t count)
{
    String_View view;
    view.data = data;
    view.count = count;
    return view;
}

String_View sv(const char *cstr)
{
    if (!cstr) {
        return sv_from_parts(NULL, 0);
    }
    return sv_from_parts(cstr, strlen(cstr));
}

void sv_chop_left(String_View *s, size_t n)
{
    if (!s) {
        return;
    }
    if (n > s->count) {
        n = s->count;
    }
    s->data += n;
    s->count -= n;
}

void sv_chop_right(String_View *s, size_t n)
{
    if (!s) {
        return;
    }
    if (n > s->count) {
        n = s->count;
    }
    s->count -= n;
}

void sv_trim_left(String_View *s)
{
    if (!s) {
        return;
    }
    while (s->count > 0 && isspace((unsigned char)s->data[0])) {
        sv_chop_left(s, 1);
    }
}

void sv_trim_right(String_View *s)
{
    if (!s) {
        return;
    }
    while (s->count > 0 && isspace((unsigned char)s->data[s->count - 1])) {
        sv_chop_right(s, 1);
    }
}

void sv_trim(String_View *s)
{
    sv_trim_left(s);
    sv_trim_right(s);
}

String_View sv_chop_by_delim(String_View *s, char delim)
{
    String_View result;
    size_t i = 0;

    if (!s) {
        return sv_from_parts(NULL, 0);
    }

    while (i < s->count && s->data[i] != delim) {
        i++;
    }

    result = sv_from_parts(s->data, i);
    if (i < s->count) {
        sv_chop_left(s, i + 1);
    } else {
        sv_chop_left(s, s->count);
    }
    return result;
}

String_View sv_chop_by_type(String_View *s, int (*istype)(int))
{
    String_View result;
    size_t i = 0;

    if (!s || !istype) {
        return sv_from_parts(NULL, 0);
    }

    while (i < s->count && !istype((unsigned char)s->data[i])) {
        i++;
    }

    result = sv_from_parts(s->data, i);
    if (i < s->count) {
        sv_chop_left(s, i + 1);
    } else {
        sv_chop_left(s, s->count);
    }
    return result;
}

String_View sv_chop_until_type(String_View *s, int (*istype)(int))
{
    String_View result;
    size_t i = 0;

    if (!s || !istype) {
        return sv_from_parts(NULL, 0);
    }

    while (i < s->count && !istype((unsigned char)s->data[i])) {
        i++;
    }

    result = sv_from_parts(s->data, i);
    sv_chop_left(s, i);
    return result;
}

bool sv_eq(String_View a, String_View b)
{
    return bytes_eq(a.data, a.count, b.data, b.count);
}

bool sv_eq_c(String_View a, const char *b)
{
    return bytes_eq_c(a.data, a.count, b);
}

void sv_fprint(FILE *out, String_View v)
{
    if (!out || !v.data || v.count == 0) {
        return;
    }
    fwrite(v.data, 1, v.count, out);
}

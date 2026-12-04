#include "bigint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

int bi_reserve(BigInt *x, size_t needed) {
    if (!x || needed > SIZE_MAX / sizeof(uint32_t)) return BIGINT_ERR_MEMORY;
    if (x->capacity >= needed) return BIGINT_OK;
    size_t cap = x->capacity ? x->capacity : 1;
    while (cap < needed) {
        if (cap > SIZE_MAX / (2 * sizeof(uint32_t))) {
            cap = needed;
            break;
        }
        cap *= 2;
    }
    uint32_t *new_blocks = (uint32_t *)realloc(x->blocks, cap * sizeof(uint32_t));
    if (!new_blocks) return BIGINT_ERR_MEMORY;
    memset(new_blocks + x->capacity, 0, (cap - x->capacity) * sizeof(uint32_t));
    x->blocks = new_blocks;
    x->capacity = cap;
    return BIGINT_OK;
}

void bi_normalize(BigInt *x) {
    while (x->size > 1 && x->blocks[x->size - 1] == 0) --x->size;
    if (x->size == 1 && x->blocks[0] == 0) x->sign = 0;
    else if (x->sign == 0) x->sign = 1;
}

int bigint_init(BigInt *x) {
    if (!x) return BIGINT_ERR_INPUT;
    x->blocks = NULL;
    x->size = 0;
    x->capacity = 0;
    x->sign = 0;
    int st = bi_reserve(x, 1);
    if (st) return st;
    x->blocks[0] = 0;
    x->size = 1;
    return BIGINT_OK;
}

void bigint_free(BigInt *x) {
    if (!x) return;
    free(x->blocks);
    x->blocks = NULL;
    x->size = x->capacity = 0;
    x->sign = 0;
}

int bi_copy(BigInt *dst, const BigInt *src) {
    if (!dst || !src || !src->blocks) return BIGINT_ERR_INPUT;
    if (dst == src) return BIGINT_OK;
    int st = bi_reserve(dst, src->size);
    if (st) return st;
    memcpy(dst->blocks, src->blocks, src->size * sizeof(uint32_t));
    dst->size = src->size;
    dst->sign = src->sign;
    return BIGINT_OK;
}

int bi_mag_compare(const BigInt *a, const BigInt *b) {
    if (a->size != b->size) return a->size > b->size ? 1 : -1;
    for (size_t i = a->size; i > 0; --i) {
        if (a->blocks[i - 1] != b->blocks[i - 1])
            return a->blocks[i - 1] > b->blocks[i - 1] ? 1 : -1;
    }
    return 0;
}

int bigint_compare(const BigInt *a, const BigInt *b) {
    if (!a || !b || !a->blocks || !b->blocks) return 0;
    if (a->sign != b->sign) return a->sign > b->sign ? 1 : -1;
    if (a->sign == 0) return 0;
    int cmp = bi_mag_compare(a, b);
    return a->sign > 0 ? cmp : -cmp;
}

int bigint_from_string(BigInt *x, const char *decimal) {
    if (!x || !decimal || !x->blocks) return BIGINT_ERR_INPUT;
    const char *s = decimal;
    int sign = 1;
    if (*s == '-') { sign = -1; ++s; }
    if (!*s) return BIGINT_ERR_INPUT;
    for (const char *p = s; *p; ++p)
        if (*p < '0' || *p > '9') return BIGINT_ERR_INPUT;
    while (*s == '0' && s[1]) ++s;
    size_t len = strlen(s);
    if (len > SIZE_MAX - 8) return BIGINT_ERR_INPUT;
    size_t blocks = (len + 8) / 9;
    int st = bi_reserve(x, blocks);
    if (st) return st;
    memset(x->blocks, 0, blocks * sizeof(uint32_t));
    x->size = blocks;
    size_t pos = len;
    for (size_t i = 0; i < blocks; ++i) {
        size_t first = pos >= 9 ? pos - 9 : 0;
        uint32_t value = 0;
        for (size_t j = first; j < pos; ++j) value = value * 10 + (uint32_t)(s[j] - '0');
        x->blocks[i] = value;
        pos = first;
    }
    x->sign = sign;
    bi_normalize(x);
    return BIGINT_OK;
}

int bi_make_string(const BigInt *x, char **result) {
    if (!x || !result || !x->blocks) return BIGINT_ERR_INPUT;
    *result = NULL;
    if (x->size > (SIZE_MAX - 3) / 9) return BIGINT_ERR_MEMORY;
    size_t cap = x->size * 9 + 3;
    char *buf = (char *)malloc(cap);
    if (!buf) return BIGINT_ERR_MEMORY;
    size_t off = 0;
    if (x->sign < 0) buf[off++] = '-';
    int n = snprintf(buf + off, cap - off, "%u", x->blocks[x->size - 1]);
    if (n < 0 || (size_t)n >= cap - off) { free(buf); return BIGINT_ERR_MEMORY; }
    off += (size_t)n;
    for (size_t i = x->size - 1; i > 0; --i) {
        n = snprintf(buf + off, cap - off, "%09u", x->blocks[i - 1]);
        if (n < 0 || (size_t)n >= cap - off) { free(buf); return BIGINT_ERR_MEMORY; }
        off += (size_t)n;
    }
    *result = buf;
    return BIGINT_OK;
}

int bigint_to_string(const BigInt *x, char *buffer, size_t capacity) {
    if (!buffer || !capacity) return BIGINT_ERR_INPUT;
    char *s = NULL;
    int st = bi_make_string(x, &s);
    if (st) return st;
    size_t len = strlen(s) + 1;
    if (len > capacity) { free(s); return BIGINT_ERR_INPUT; }
    memcpy(buffer, s, len);
    free(s);
    return BIGINT_OK;
}

int bi_mag_add(const BigInt *a, const BigInt *b, BigInt *dst) {
    size_t n = a->size > b->size ? a->size : b->size;
    int st = bi_reserve(dst, n + 1);
    if (st) return st;
    uint64_t carry = 0;
    for (size_t i = 0; i < n; ++i) {
        uint64_t x = i < a->size ? a->blocks[i] : 0;
        uint64_t y = i < b->size ? b->blocks[i] : 0;
        uint64_t v = x + y + carry;
        dst->blocks[i] = (uint32_t)(v % BIGINT_BASE);
        carry = v / BIGINT_BASE;
    }
    dst->blocks[n] = (uint32_t)carry;
    dst->size = n + 1;
    dst->sign = 1;
    bi_normalize(dst);
    return BIGINT_OK;
}

int bi_mag_subtract(const BigInt *a, const BigInt *b, BigInt *dst) {
    /* Требуется |a| >= |b|. */
    int st = bi_reserve(dst, a->size);
    if (st) return st;
    int64_t borrow = 0;
    for (size_t i = 0; i < a->size; ++i) {
        int64_t y = i < b->size ? b->blocks[i] : 0;
        int64_t v = (int64_t)a->blocks[i] - y - borrow;
        if (v < 0) { v += BIGINT_BASE; borrow = 1; }
        else borrow = 0;
        dst->blocks[i] = (uint32_t)v;
    }
    dst->size = a->size;
    dst->sign = 1;
    bi_normalize(dst);
    return BIGINT_OK;
}

int bi_mag_sub_inplace(BigInt *a, const BigInt *b) {
    if (bi_mag_compare(a, b) < 0) return BIGINT_ERR_INPUT;
    int64_t borrow = 0;
    for (size_t i = 0; i < a->size; ++i) {
        int64_t y = i < b->size ? b->blocks[i] : 0;
        int64_t v = (int64_t)a->blocks[i] - y - borrow;
        if (v < 0) { v += BIGINT_BASE; borrow = 1; }
        else borrow = 0;
        a->blocks[i] = (uint32_t)v;
    }
    bi_normalize(a);
    return BIGINT_OK;
}

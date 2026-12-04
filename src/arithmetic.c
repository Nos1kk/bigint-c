#include "bigint.h"
#include <stdint.h>
#include <stdlib.h>

/* Результат вычисляется во временном объекте: a, b и result могут совпадать. */
static void bi_commit(BigInt *dst, BigInt *tmp) {
    bigint_free(dst);
    *dst = *tmp;
    tmp->blocks = NULL;
    tmp->size = tmp->capacity = 0;
    tmp->sign = 0;
}

static int bi_valid(const BigInt *x) {
    return x && x->blocks && x->size >= 1 && x->size <= x->capacity;
}

int bigint_add(const BigInt *a, const BigInt *b, BigInt *result) {
    if (!bi_valid(a) || !bi_valid(b) || !bi_valid(result)) return BIGINT_ERR_INPUT;
    BigInt tmp;
    int st = bigint_init(&tmp);
    if (st) return st;
    if (!a->sign) st = bi_copy(&tmp, b);
    else if (!b->sign) st = bi_copy(&tmp, a);
    else if (a->sign == b->sign) {
        st = bi_mag_add(a, b, &tmp);
        if (!st && tmp.sign) tmp.sign = a->sign;
    } else {
        int cmp = bi_mag_compare(a, b);
        if (!cmp) { /* Оставляем нормализованный ноль. */ }
        else if (cmp > 0) {
            st = bi_mag_subtract(a, b, &tmp);
            if (!st && tmp.sign) tmp.sign = a->sign;
        } else {
            st = bi_mag_subtract(b, a, &tmp);
            if (!st && tmp.sign) tmp.sign = b->sign;
        }
    }
    if (!st) bi_commit(result, &tmp);
    bigint_free(&tmp);
    return st;
}

int bigint_subtract(const BigInt *a, const BigInt *b, BigInt *result) {
    if (!bi_valid(a) || !bi_valid(b) || !bi_valid(result)) return BIGINT_ERR_INPUT;
    BigInt opposite = *b;
    opposite.sign = -opposite.sign;
    return bigint_add(a, &opposite, result);
}

int bigint_multiply(const BigInt *a, const BigInt *b, BigInt *result) {
    if (!bi_valid(a) || !bi_valid(b) || !bi_valid(result)) return BIGINT_ERR_INPUT;
    BigInt tmp;
    int st = bigint_init(&tmp);
    if (st) return st;
    if (a->sign && b->sign) {
        if (a->size > SIZE_MAX - b->size) {
            bigint_free(&tmp);
            return BIGINT_ERR_MEMORY;
        }
        size_t n = a->size, m = b->size;
        st = bi_reserve(&tmp, n + m);
        if (!st) {
            for (size_t i = 0; i < n + m; ++i) tmp.blocks[i] = 0;
            tmp.size = n + m;
            for (size_t i = 0; i < n; ++i) {
                uint64_t carry = 0;
                for (size_t j = 0; j < m; ++j) {
                    uint64_t t = (uint64_t)tmp.blocks[i + j]
                               + (uint64_t)a->blocks[i] * b->blocks[j] + carry;
                    tmp.blocks[i + j] = (uint32_t)(t % BIGINT_BASE);
                    carry = t / BIGINT_BASE;
                }
                tmp.blocks[i + m] = (uint32_t)carry;
            }
            tmp.sign = a->sign == b->sign ? 1 : -1;
            bi_normalize(&tmp);
        }
    }
    if (!st) bi_commit(result, &tmp);
    bigint_free(&tmp);
    return st;
}

int bi_mul_small(const BigInt *a, uint32_t factor, BigInt *dst) {
    if (!bi_valid(a) || !bi_valid(dst) || factor >= BIGINT_BASE) return BIGINT_ERR_INPUT;
    BigInt tmp;
    int st = bigint_init(&tmp);
    if (st) return st;
    if (a->sign && factor) {
        if (a->size == SIZE_MAX) { bigint_free(&tmp); return BIGINT_ERR_MEMORY; }
        st = bi_reserve(&tmp, a->size + 1);
        if (!st) {
            uint64_t carry = 0;
            for (size_t i = 0; i < a->size; ++i) {
                uint64_t v = (uint64_t)a->blocks[i] * factor + carry;
                tmp.blocks[i] = (uint32_t)(v % BIGINT_BASE);
                carry = v / BIGINT_BASE;
            }
            tmp.blocks[a->size] = (uint32_t)carry;
            tmp.size = a->size + 1;
            tmp.sign = a->sign;
            bi_normalize(&tmp);
        }
    }
    if (!st) bi_commit(dst, &tmp);
    bigint_free(&tmp);
    return st;
}

int bi_div_small(const BigInt *a, uint32_t divisor, BigInt *dst) {
    if (!bi_valid(a) || !bi_valid(dst) || !divisor) return BIGINT_ERR_INPUT;
    BigInt tmp;
    int st = bigint_init(&tmp);
    if (st) return st;
    st = bi_reserve(&tmp, a->size);
    if (!st) {
        uint64_t rem = 0;
        for (size_t i = a->size; i > 0; --i) {
            uint64_t v = rem * BIGINT_BASE + a->blocks[i - 1];
            tmp.blocks[i - 1] = (uint32_t)(v / divisor);
            rem = v % divisor;
        }
        tmp.size = a->size;
        tmp.sign = a->sign;
        bi_normalize(&tmp);
        bi_commit(dst, &tmp);
    }
    bigint_free(&tmp);
    return st;
}

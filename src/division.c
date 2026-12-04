#include "bigint.h"
#include <stdint.h>
#include <stdlib.h>

static int is_valid(const BigInt *v) {
    return v && v->blocks && v->size > 0 && v->size <= v->capacity;
}

static void swap_into(BigInt *target, BigInt *temp) {
    bigint_free(target);
    *target = *temp;
    temp->blocks = NULL;
    temp->size = temp->capacity = 0;
    temp->sign = 0;
}

/* Текущий остаток r <- r*BASE + digit (digit < BASE). */
static int append_block(BigInt *r, uint32_t digit) {
    int st = bi_reserve(r, r->size + 1);
    if (st) return st;
    for (size_t i = r->size; i > 0; --i) r->blocks[i] = r->blocks[i - 1];
    r->blocks[0] = digit;
    ++r->size;
    r->sign = 1;
    bi_normalize(r);
    return BIGINT_OK;
}

int bigint_divide(const BigInt *a, const BigInt *b, BigInt *quotient, BigInt *remainder) {
    if (!is_valid(a) || !is_valid(b) || !is_valid(quotient) || !is_valid(remainder) || quotient == remainder)
        return BIGINT_ERR_INPUT;
    if (!b->sign) return BIGINT_ERR_ZERO_DIVISION;
    BigInt q, rem, trial, chosen;
    int st = bigint_init(&q);
    if (st) return st;
    st = bigint_init(&rem);
    if (st) { bigint_free(&q); return st; }
    st = bigint_init(&trial);
    if (st) { bigint_free(&q); bigint_free(&rem); return st; }
    st = bigint_init(&chosen);
    if (st) { bigint_free(&q); bigint_free(&rem); bigint_free(&trial); return st; }

    BigInt mag_b = *b;
    mag_b.sign = b->sign ? 1 : 0;
    st = bi_reserve(&q, a->size);
    if (!st) {
        for (size_t i = 0; i < a->size; ++i) q.blocks[i] = 0;
        q.size = a->size;
        for (size_t i = a->size; i > 0 && !st; --i) {
            st = append_block(&rem, a->blocks[i - 1]);
            if (st) break;
            uint32_t low = 0, high = BIGINT_BASE - 1, best = 0;
            while (low <= high) {
                uint32_t mid = low + (high - low) / 2;
                st = bi_mul_small(&mag_b, mid, &trial);
                if (st) break;
                int cmp = bi_mag_compare(&trial, &rem);
                if (cmp <= 0) {
                    best = mid;
                    low = mid + 1;
                } else {
                    if (!mid) break;
                    high = mid - 1;
                }
            }
            if (st) break;
            q.blocks[i - 1] = best;
            if (best) {
                st = bi_mul_small(&mag_b, best, &chosen);
                if (!st) st = bi_mag_sub_inplace(&rem, &chosen);
            }
        }
    }
    if (!st) {
        q.sign = a->sign == 0 ? 0 : (a->sign == b->sign ? 1 : -1);
        rem.sign = a->sign;
        bi_normalize(&q);
        bi_normalize(&rem);
        swap_into(quotient, &q);
        swap_into(remainder, &rem);
    }
    bigint_free(&q);
    bigint_free(&rem);
    bigint_free(&trial);
    bigint_free(&chosen);
    return st;
}

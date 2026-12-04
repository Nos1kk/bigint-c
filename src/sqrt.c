#include "bigint.h"
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

/* Целочисленный метод Ньютона со стартовой оценкой 10^ceil(d/2). */
int bigint_sqrt(const BigInt *a, BigInt *result) {
    if (!a || !result || !a->blocks || !result->blocks) return BIGINT_ERR_INPUT;
    if (a->sign < 0) return BIGINT_ERR_NEGATIVE_ROOT;
    BigInt x, div, rem, sum, next;
    int st = bigint_init(&x);
    if (st) return st;
    st = bigint_init(&div);
    if (st) { bigint_free(&x); return st; }
    st = bigint_init(&rem);
    if (st) { bigint_free(&x); bigint_free(&div); return st; }
    st = bigint_init(&sum);
    if (st) { bigint_free(&x); bigint_free(&div); bigint_free(&rem); return st; }
    st = bigint_init(&next);
    if (st) { bigint_free(&x); bigint_free(&div); bigint_free(&rem); bigint_free(&sum); return st; }
    if (!a->sign) {
        st = bi_copy(result, &x);
        goto done;
    }
    char *s = NULL;
    st = bi_make_string(a, &s);
    if (st) goto done;
    size_t digits = strlen(s);
    free(s);
    size_t bound_digits = (digits + 1) / 2;
    if (bound_digits > SIZE_MAX - 2) { st = BIGINT_ERR_MEMORY; goto done; }
    char *initial = (char *)malloc(bound_digits + 2);
    if (!initial) { st = BIGINT_ERR_MEMORY; goto done; }
    initial[0] = '1';
    memset(initial + 1, '0', bound_digits);
    initial[bound_digits + 1] = '\0';
    st = bigint_from_string(&x, initial);
    free(initial);
    if (st) goto done;
    for (;;) {
        st = bigint_divide(a, &x, &div, &rem);
        if (st) break;
        st = bigint_add(&x, &div, &sum);
        if (st) break;
        st = bi_div_small(&sum, 2, &next);
        if (st) break;
        if (bigint_compare(&next, &x) >= 0) {
            st = bi_copy(result, &x);
            break;
        }
        st = bi_copy(&x, &next);
        if (st) break;
    }
done:
    bigint_free(&x);
    bigint_free(&div);
    bigint_free(&rem);
    bigint_free(&sum);
    bigint_free(&next);
    return st;
}

#include "bigint.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static int valid_decimal(const char *s) {
    if (!s || !*s) return 0;
    if (*s == '-') ++s;
    if (!*s) return 0;
    for (; *s; ++s) if (*s < '0' || *s > '9') return 0;
    return 1;
}

static int build_division_result(const BigInt *q, const BigInt *rem, char **out) {
    char *qs = NULL, *rs = NULL;
    int st = bi_make_string(q, &qs);
    if (st) return st;
    st = bi_make_string(rem, &rs);
    if (st) { free(qs); return st; }
    /* Локализованный результат для окна Tkinter. */
    const char *a = "Частное: ";
    const char *b = "\nОстаток: ";
    if (strlen(qs) > SIZE_MAX - strlen(rs) - strlen(a) - strlen(b) - 1) {
        free(qs); free(rs); return BIGINT_ERR_MEMORY;
    }
    size_t len = strlen(qs) + strlen(rs) + strlen(a) + strlen(b) + 1;
    *out = (char *)malloc(len);
    if (!*out) { free(qs); free(rs); return BIGINT_ERR_MEMORY; }
    snprintf(*out, len, "%s%s%s%s", a, qs, b, rs);
    free(qs); free(rs);
    return BIGINT_OK;
}

BIGINT_API int bigint_execute(const char *left, const char *right, int operation, char **result) {
    if (!result) return BIGINT_ERR_OPERATION;
    *result = NULL;
    if (operation < BIGINT_COMPARE || operation > BIGINT_SQRT)
        return BIGINT_ERR_OPERATION;
    if (!valid_decimal(left) || (operation != BIGINT_SQRT && !valid_decimal(right)))
        return BIGINT_ERR_INPUT;
    BigInt a, b, r, q, rem;
    int st = bigint_init(&a);
    if (st) return st;
    if ((st = bigint_init(&b))) { bigint_free(&a); return st; }
    if ((st = bigint_init(&r))) { bigint_free(&a); bigint_free(&b); return st; }
    if ((st = bigint_init(&q))) { bigint_free(&a); bigint_free(&b); bigint_free(&r); return st; }
    if ((st = bigint_init(&rem))) { bigint_free(&a); bigint_free(&b); bigint_free(&r); bigint_free(&q); return st; }
    st = bigint_from_string(&a, left);
    if (!st && operation != BIGINT_SQRT) st = bigint_from_string(&b, right);
    if (!st) {
        switch (operation) {
        case BIGINT_COMPARE: {
            char value[4];
            snprintf(value, sizeof(value), "%d", bigint_compare(&a, &b));
            *result = (char *)malloc(strlen(value) + 1);
            if (!*result) st = BIGINT_ERR_MEMORY;
            else strcpy(*result, value);
            break;
        }
        case BIGINT_ADD: st = bigint_add(&a, &b, &r); break;
        case BIGINT_SUBTRACT: st = bigint_subtract(&a, &b, &r); break;
        case BIGINT_MULTIPLY: st = bigint_multiply(&a, &b, &r); break;
        case BIGINT_DIVIDE: st = bigint_divide(&a, &b, &q, &rem); break;
        case BIGINT_SQRT: st = bigint_sqrt(&a, &r); break;
        default: st = BIGINT_ERR_OPERATION; break;
        }
    }
    if (!st && !*result) {
        if (operation == BIGINT_DIVIDE) st = build_division_result(&q, &rem, result);
        else st = bi_make_string(&r, result);
    }
    bigint_free(&a);
    bigint_free(&b);
    bigint_free(&r);
    bigint_free(&q);
    bigint_free(&rem);
    return st;
}

BIGINT_API void bigint_free_string(char *result) {
    free(result);
}

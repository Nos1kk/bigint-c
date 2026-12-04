#ifndef BIGINT_H
#define BIGINT_H

#include <stddef.h>
#include <stdint.h>

#ifdef _WIN32
#  define BIGINT_API __declspec(dllexport)
#else
#  define BIGINT_API __attribute__((visibility("default")))
#endif

#define BIGINT_BASE UINT32_C(1000000000)

typedef struct {
    uint32_t *blocks;
    size_t size;
    size_t capacity;
    int sign;
} BigInt;

enum {
    BIGINT_OK = 0,
    BIGINT_ERR_INPUT = 1,
    BIGINT_ERR_MEMORY = 2,
    BIGINT_ERR_ZERO_DIVISION = 3,
    BIGINT_ERR_NEGATIVE_ROOT = 4,
    BIGINT_ERR_OPERATION = 5
};

enum {
    BIGINT_COMPARE = 0,
    BIGINT_ADD = 1,
    BIGINT_SUBTRACT = 2,
    BIGINT_MULTIPLY = 3,
    BIGINT_DIVIDE = 4,
    BIGINT_SQRT = 5
};

BIGINT_API int bigint_init(BigInt *x);
BIGINT_API void bigint_free(BigInt *x);
BIGINT_API int bigint_from_string(BigInt *x, const char *decimal);
BIGINT_API int bigint_to_string(const BigInt *x, char *buffer, size_t capacity);
BIGINT_API int bigint_compare(const BigInt *a, const BigInt *b);
BIGINT_API int bigint_add(const BigInt *a, const BigInt *b, BigInt *result);
BIGINT_API int bigint_subtract(const BigInt *a, const BigInt *b, BigInt *result);
BIGINT_API int bigint_multiply(const BigInt *a, const BigInt *b, BigInt *result);
BIGINT_API int bigint_divide(const BigInt *a, const BigInt *b, BigInt *quotient, BigInt *remainder);
BIGINT_API int bigint_sqrt(const BigInt *a, BigInt *result);
BIGINT_API int bigint_execute(const char *left, const char *right, int operation, char **result);
BIGINT_API void bigint_free_string(char *result);

/* Вспомогательные функции используются только внутри библиотеки. */
int bi_reserve(BigInt *x, size_t needed);
void bi_normalize(BigInt *x);
int bi_copy(BigInt *dst, const BigInt *src);
int bi_mag_compare(const BigInt *a, const BigInt *b);
int bi_mag_add(const BigInt *a, const BigInt *b, BigInt *dst);
int bi_mag_subtract(const BigInt *a, const BigInt *b, BigInt *dst);
int bi_mul_small(const BigInt *a, uint32_t factor, BigInt *dst);
int bi_div_small(const BigInt *a, uint32_t divisor, BigInt *dst);
int bi_mag_sub_inplace(BigInt *a, const BigInt *b);
int bi_make_string(const BigInt *x, char **result);

#endif

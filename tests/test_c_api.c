#include "bigint.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static void expect(const BigInt *value, const char *decimal) {
    char buffer[256];
    assert(bigint_to_string(value, buffer, sizeof(buffer)) == BIGINT_OK);
    assert(strcmp(buffer, decimal) == 0);
}

int main(void) {
    BigInt a, b, q, r;
    assert(bigint_init(&a) == BIGINT_OK);
    assert(bigint_init(&b) == BIGINT_OK);
    assert(bigint_init(&q) == BIGINT_OK);
    assert(bigint_init(&r) == BIGINT_OK);
    assert(bigint_from_string(&a, "-0000") == BIGINT_OK);
    expect(&a, "0");
    assert(a.sign == 0 && a.size == 1);
    assert(bigint_from_string(&a, "999999999999999999") == BIGINT_OK);
    assert(bigint_from_string(&b, "1") == BIGINT_OK);
    assert(bigint_add(&a, &b, &a) == BIGINT_OK);
    expect(&a, "1000000000000000000");
    assert(bigint_subtract(&a, &b, &a) == BIGINT_OK);
    expect(&a, "999999999999999999");
    assert(bigint_from_string(&a, "-7") == BIGINT_OK);
    assert(bigint_from_string(&b, "3") == BIGINT_OK);
    assert(bigint_divide(&a, &b, &a, &b) == BIGINT_OK);
    expect(&a, "-2");
    expect(&b, "-1");
    assert(bigint_divide(&a, &b, &q, &q) == BIGINT_ERR_INPUT);
    assert(bigint_from_string(&b, "0") == BIGINT_OK);
    assert(bigint_divide(&a, &b, &q, &r) == BIGINT_ERR_ZERO_DIVISION);
    assert(bigint_sqrt(&a, &r) == BIGINT_ERR_NEGATIVE_ROOT);
    assert(bigint_from_string(&a, "144") == BIGINT_OK);
    assert(bigint_sqrt(&a, &a) == BIGINT_OK);
    expect(&a, "12");
    assert(bigint_multiply(&a, &a, &a) == BIGINT_OK);
    expect(&a, "144");
    assert(bigint_from_string(&a, "12x") == BIGINT_ERR_INPUT);
    expect(&a, "144");
    char small[2];
    assert(bigint_to_string(&a, small, sizeof(small)) == BIGINT_ERR_INPUT);
    assert(bigint_init(NULL) == BIGINT_ERR_INPUT);
    char *text = NULL;
    assert(bigint_execute("12", "30", BIGINT_ADD, &text) == BIGINT_OK);
    assert(text && strcmp(text, "42") == 0);
    bigint_free_string(text);
    text = (char *)"sentinel";
    assert(bigint_execute("1", "2", 99, &text) == BIGINT_ERR_OPERATION);
    assert(text == NULL);
    assert(bigint_execute("1", "0", BIGINT_DIVIDE, &text) == BIGINT_ERR_ZERO_DIVISION);
    assert(text == NULL);
    assert(bigint_execute("1", "1", BIGINT_ADD, NULL) == BIGINT_ERR_OPERATION);
    bigint_free_string(NULL);
    bigint_free(&a);
    bigint_free(&a);
    bigint_free(&b);
    bigint_free(&q);
    bigint_free(&r);
    puts("C API tests passed");
    return 0;
}

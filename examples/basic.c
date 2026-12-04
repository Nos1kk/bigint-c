#include "bigint.h"
#include <stdio.h>

int main(void) {
    char *result = NULL;
    int status = bigint_execute("999999999999999999999", "1", BIGINT_ADD, &result);
    if (status != BIGINT_OK) {
        fprintf(stderr, "BigInt error: %d\n", status);
        return status;
    }
    puts(result);
    bigint_free_string(result);
    return 0;
}

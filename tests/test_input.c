#include "input.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    int value = 0;
    assert(input_parse_int("  10  ", 2, 10, &value) && value == 10);
    assert(!input_parse_int("10x", 2, 10, &value));
    assert(!input_parse_int("", 2, 10, &value));
    assert(!input_parse_int("999999999999999999999", 2, 10, &value));
    assert(!input_parse_int("1", 2, 10, &value));

    FILE *file = tmpfile();
    assert(file != NULL);
    assert(fputs("hello\nabcdefghijklmnop\n42\n", file) >= 0);
    rewind(file);
    char line[8];
    assert(input_read_line(file, line, (int)sizeof line) == 1);
    assert(strcmp(line, "hello") == 0);
    assert(input_read_line(file, line, (int)sizeof line) == -1);
    assert(input_read_line(file, line, (int)sizeof line) == 1);
    assert(strcmp(line, "42") == 0);
    assert(input_read_line(file, line, (int)sizeof line) == 0);
    fclose(file);
    puts("input: OK");
    return 0;
}

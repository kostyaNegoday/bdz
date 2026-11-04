#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <string.h>

int input_read_line(FILE *stream, char *buffer, int capacity) {
    if (stream == NULL || buffer == NULL || capacity < 2) return -2;
    if (fgets(buffer, capacity, stream) == NULL) {
        return feof(stream) ? 0 : -2;
    }

    size_t length = strlen(buffer);
    if (length > 0 && buffer[length - 1] == '\n') {
        buffer[length - 1] = '\0';
        return 1;
    }

    /* '\n' не поместился. Если следующий символ — конец строки или файла,
       строка влезла ровно; иначе дочитываем и выбрасываем хвост, чтобы он
       не попал в следующий запрос ввода. */
    int ch = fgetc(stream);
    if (ch == '\n') return 1;
    if (ch == EOF) return ferror(stream) ? -2 : 1;
    do {
        ch = fgetc(stream);
    } while (ch != '\n' && ch != EOF);
    return ferror(stream) ? -2 : -1;
}

int input_parse_int(const char *text, int min, int max, int *out_value) {
    if (text == NULL || out_value == NULL || min > max) return 0;
    while (isspace((unsigned char)*text)) ++text;
    if (*text == '\0') return 0;

    errno = 0;
    char *end;
    long value = strtol(text, &end, 10);
    /* end == text — ни одной цифры; ERANGE — число не влезает в long. */
    if (end == text || errno == ERANGE || value < INT_MIN || value > INT_MAX) return 0;
    while (isspace((unsigned char)*end)) ++end;
    if (*end != '\0' || value < min || value > max) return 0;
    *out_value = (int)value;
    return 1;
}

#ifndef GAME21_INPUT_H
#define GAME21_INPUT_H

#include <stdio.h>

/* Читает одну строку целиком (без '\n') в buffer размером capacity.
   1 — строка прочитана; 0 — конец ввода (EOF, Ctrl+D);
   -1 — строка длиннее буфера (остаток строки отброшен); -2 — ошибка чтения. */
int input_read_line(FILE *stream, char *buffer, int capacity);

/* Преобразует строку в целое число из [min, max].
   Пробелы по краям допустимы, любые другие лишние символы — нет.
   1 — успех (число в *out_value), 0 — некорректный ввод. */
int input_parse_int(const char *text, int min, int max, int *out_value);

#endif

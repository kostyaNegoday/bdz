#ifndef GAME21_SAVE_H
#define GAME21_SAVE_H

#include "game.h"

#define SAVE_FORMAT_VERSION 2
#define SAVE_NAME_CAPACITY 32 /* имя сохранения: до 31 символа + '\0' */
#define SAVE_EXTENSION ".save"
#define SAVE_PATH_CAPACITY (SAVE_NAME_CAPACITY + sizeof SAVE_EXTENSION)

/* Превращает имя сохранения в имя файла "<name>.save".
   Разрешены латинские буквы, цифры, '_' и '-' — такие имена файлов
   работают в любой системе и не позволяют выйти в другую папку.
   1 — успех, 0 — имя пустое, слишком длинное или с запрещёнными символами. */
int save_make_path(const char *name, char *path, int capacity);

/* Записывает матч в текстовый файл path. Сначала пишет path.tmp,
   затем переименовывает — старое сохранение не портится при сбое.
   1 — успех, 0 — ошибка. */
int save_write(const char *path, const Game *game);

/* Загружает матч из path во временный Game, проверяет его целиком
   (game_validate) и только потом заменяет *game.
   1 — успех; 0 — файла нет или он повреждён, *game не изменён. */
int save_load(const char *path, Game *game);

#endif

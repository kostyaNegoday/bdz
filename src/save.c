#include "save.h"
#include "input.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Записывает число отдельной строкой. 1 — успех. */
static int write_number(FILE *file, int number) {
    return fprintf(file, "%d\n", number) >= 0;
}

/* Читает строку с одним числом из [min, max]. 1 — успех. */
static int read_number(FILE *file, int min, int max, int *value) {
    char line[128];
    return input_read_line(file, line, (int)sizeof line) == 1 &&
           input_parse_int(line, min, max, value);
}

/* Записывает длину списка карт, а затем id каждой карты по порядку. */
static int write_card_list(FILE *file, int count, const CardNode *head) {
    int ok = write_number(file, count);
    for (const CardNode *node = head; ok && node != NULL; node = node->next) {
        ok = write_number(file, node->card.id);
    }
    return ok;
}

/* Читает id карты и создаёт для неё узел. NULL — ошибка формата или памяти. */
static CardNode *read_card_node(FILE *file) {
    Card card;
    if (!read_number(file, 0, CARD_COUNT - 1, &card.id)) return NULL;
    return card_node_create(card);
}

int save_make_path(const char *name, char *path, int capacity) {
    if (name == NULL || path == NULL) return 0;
    size_t length = strlen(name);
    if (length == 0 || length >= SAVE_NAME_CAPACITY ||
        length + sizeof SAVE_EXTENSION > (size_t)capacity) return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char ch = (unsigned char)name[i];
        if (!(isalnum(ch) || ch == '_' || ch == '-')) return 0;
    }
    snprintf(path, (size_t)capacity, "%s%s", name, SAVE_EXTENSION);
    return 1;
}

int save_write(const char *path, const Game *game) {
    if (path == NULL || path[0] == '\0' || !game_validate(game)) return 0;

    /* Имя временного файла: path + ".tmp" (память под строку — malloc). */
    size_t length = strlen(path);
    char *temporary_path = malloc(length + sizeof ".tmp");
    if (temporary_path == NULL) return 0;
    memcpy(temporary_path, path, length);
    memcpy(temporary_path + length, ".tmp", sizeof ".tmp");

    FILE *file = fopen(temporary_path, "w");
    if (file == NULL) {
        free(temporary_path);
        return 0;
    }

    int ok = fprintf(file, "GAME21 %d\n", SAVE_FORMAT_VERSION) >= 0;
    if (ok) ok = write_number(file, game->player_count);
    if (ok) ok = write_number(file, game->phase);
    if (ok) ok = write_number(file, game->current_player);
    if (ok) ok = write_card_list(file, game->deck.count, game->deck.top);
    for (int i = 0; ok && i < game->player_count; ++i) {
        const Player *player = &game->players[i];
        ok = fprintf(file, "%s\n", player->name) >= 0;
        if (ok) ok = write_number(file, player->wins);
        if (ok) ok = write_number(file, player->standing);
        if (ok) ok = write_number(file, player->busted);
        if (ok) ok = write_card_list(file, player->hand.count, player->hand.head);
    }

    /* fclose тоже может сообщить об ошибке записи (например, диск полон). */
    if (fclose(file) != 0) ok = 0;
    if (ok && rename(temporary_path, path) != 0) ok = 0;
    if (!ok) remove(temporary_path);
    free(temporary_path);
    return ok;
}

int save_load(const char *path, Game *game) {
    if (path == NULL || game == NULL ||
        (game->players != NULL && !game_validate(game))) return 0;
    FILE *file = fopen(path, "r");
    if (file == NULL) return 0;

    Game loaded = {0}; /* текущий матч не трогаем до полной проверки */
    char line[128];
    char expected[32];
    snprintf(expected, sizeof expected, "GAME21 %d", SAVE_FORMAT_VERSION);
    int ok = input_read_line(file, line, (int)sizeof line) == 1 &&
             strcmp(line, expected) == 0;

    if (ok) ok = read_number(file, GAME_MIN_PLAYERS, GAME_MAX_PLAYERS,
                             &loaded.player_count);
    if (ok) ok = read_number(file, GAME_PLAYING, GAME_MATCH_OVER, &loaded.phase);
    if (ok) ok = read_number(file, -1, GAME_MAX_PLAYERS - 1,
                             &loaded.current_player);
    if (ok) {
        loaded.players = calloc((size_t)loaded.player_count, sizeof *loaded.players);
        if (loaded.players == NULL) ok = 0;
    }

    /* Колода: карты в файле идут сверху вниз, поэтому добавляем каждую в низ. */
    int deck_count = 0;
    if (ok) ok = read_number(file, 0, CARD_COUNT, &deck_count);
    for (int i = 0; ok && i < deck_count; ++i) {
        CardNode *node = read_card_node(file);
        if (node == NULL) ok = 0;
        deck_put_bottom(&loaded.deck, node);
    }

    for (int i = 0; ok && i < loaded.player_count; ++i) {
        Player *player = &loaded.players[i];
        ok = input_read_line(file, player->name, GAME_NAME_CAPACITY) == 1 &&
             player->name[0] != '\0' &&
             strchr(player->name, '\r') == NULL;
        if (ok) ok = read_number(file, 0, GAME_WINS_TO_FINISH, &player->wins);
        if (ok) ok = read_number(file, 0, 1, &player->standing);
        if (ok) ok = read_number(file, 0, 1, &player->busted);
        int hand_count = 0;
        if (ok) ok = read_number(file, 0, CARD_COUNT, &hand_count);
        for (int j = 0; ok && j < hand_count; ++j) {
            CardNode *node = read_card_node(file);
            ok = hand_insert_sorted(&player->hand, node); /* 0 для NULL */
        }
    }

    /* После данных в файле не должно быть ничего, кроме пробелов. */
    if (ok) {
        int ch;
        while ((ch = fgetc(file)) != EOF) {
            if (!isspace((unsigned char)ch)) {
                ok = 0;
                break;
            }
        }
        if (ferror(file)) ok = 0;
    }
    if (fclose(file) != 0) ok = 0;
    /* game_validate ловит повторы карт, неверное число карт, лишние ходы и т.п. */
    if (ok) ok = game_validate(&loaded);

    if (!ok) {
        game_destroy(&loaded); /* освобождает всё, что успели создать */
        return 0;
    }
    game_destroy(game);
    *game = loaded;
    return 1;
}

#include "card.h"
#include "game.h"
#include "input.h"
#include "save.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* Спрашивает число из [min, max], пока ввод не станет корректным.
   0 — конец ввода или ошибка чтения (нужно завершить программу). */
static int ask_number(int min, int max, int *answer) {
    char line[128];
    for (;;) {
        fputs("Ваш выбор: ", stdout);
        fflush(stdout);
        int result = input_read_line(stdin, line, (int)sizeof line);
        if (result == 0) return 0; /* EOF */
        if (result == -2) {
            fputs("Ошибка чтения ввода.\n", stderr);
            return 0;
        }
        if (result == 1 && input_parse_int(line, min, max, answer)) return 1;
        puts("Введите одно число из указанного диапазона.");
    }
}

/* Печатает prompt и читает непустую строку, обрезая пробелы по краям.
   0 — конец ввода или ошибка чтения. */
static int ask_text(const char *prompt, char *text, int capacity) {
    for (;;) {
        fputs(prompt, stdout);
        fflush(stdout);
        int result = input_read_line(stdin, text, capacity);
        if (result == 0) return 0;
        if (result == -2) {
            fputs("Ошибка чтения ввода.\n", stderr);
            return 0;
        }
        if (result == -1) {
            printf("Слишком длинно: не больше %d байт.\n", capacity - 1);
            continue;
        }
        int length = (int)strlen(text);
        int begin = 0;
        while (begin < length && isspace((unsigned char)text[begin])) ++begin;
        while (length > begin && isspace((unsigned char)text[length - 1])) --length;
        text[length] = '\0';
        if (begin == length) {
            puts("Строка не может быть пустой.");
            continue;
        }
        if (begin > 0) memmove(text, text + begin, (size_t)(length - begin + 1));
        return 1;
    }
}

/* Спрашивает имя сохранения и строит по нему имя файла.
   0 — конец ввода или ошибка чтения. */
static int ask_save_path(char *path, int capacity) {
    char name[SAVE_NAME_CAPACITY];
    for (;;) {
        if (!ask_text("Имя сохранения (латиница, цифры, _ и -): ", name, (int)sizeof name)) {
            return 0;
        }
        if (save_make_path(name, path, capacity)) return 1;
        puts("Недопустимое имя сохранения.");
    }
}

/* Печатает карты руки через запятую (список уже отсортирован). */
static void show_hand(const Hand *hand) {
    if (hand->head == NULL) {
        fputs("нет карт", stdout);
        return;
    }
    for (const CardNode *node = hand->head; node != NULL; node = node->next) {
        printf("%s %s", card_rank_name(node->card), card_suit_name(node->card));
        if (node->next != NULL) fputs(", ", stdout);
    }
}

/* Печатает колоду, игроков, чей ход и итоги раунда/матча. */
static void show_state(const Game *game) {
    puts("\n=== Матч «21» ===");
    printf("Карт в колоде: %d\n", game->deck.count);
    for (int i = 0; i < game->player_count; ++i) {
        const Player *player = &game->players[i];
        printf("%d. %s — побед: %d; рука: ", i + 1, player->name, player->wins);
        show_hand(&player->hand);
        if (player->busted) {
            fputs("; перебор, выбыл", stdout);
        } else {
            printf("; очки: %d", hand_score(&player->hand));
            if (player->standing) fputs("; хватит", stdout);
        }
        putchar('\n');
    }
    if (game->phase == GAME_PLAYING) {
        printf("Сейчас ходит: %s\n", game->players[game->current_player].name);
    } else {
        int best = game_best_score(game);
        if (best < 0) {
            puts("Раунд завершён без победителя: все выбыли.");
        } else {
            printf("Победители раунда (%d очков): ", best);
            int first = 1;
            for (int i = 0; i < game->player_count; ++i) {
                if (game_is_round_winner(game, i)) {
                    printf("%s%s", first ? "" : ", ", game->players[i].name);
                    first = 0;
                }
            }
            putchar('\n');
        }
        if (game->phase == GAME_MATCH_OVER) {
            fputs("Победители матча: ", stdout);
            int first = 1;
            for (int i = 0; i < game->player_count; ++i) {
                if (game->players[i].wins >= GAME_WINS_TO_FINISH) {
                    printf("%s%s", first ? "" : ", ", game->players[i].name);
                    first = 0;
                }
            }
            putchar('\n');
        }
    }
}

/* Автосохранение после каждого хода; ошибка не прерывает игру. */
static void auto_save(const char *path, const Game *game) {
    if (!save_write(path, game)) {
        fprintf(stderr, "Не удалось обновить %s; игра продолжится.\n", path);
    }
}

/* Сохранение по команде игрока с сообщением о результате. */
static void manual_save(const char *path, const Game *game) {
    if (save_write(path, game)) {
        printf("Матч сохранён в %s.\n", path);
    } else {
        puts("Ошибка сохранения.");
    }
}

/* Главный цикл: только ввод, вывод и вызовы функций модулей.
   game.player_count == 0 означает, что матч ещё не начат. */
int main(void) {
    srand((unsigned)time(NULL));
    Game game = {0};
    char save_path[SAVE_PATH_CAPACITY]; /* файл текущего матча */

    for (;;) {
        if (game.player_count == 0) {
            puts("\n=== Игра «21» ===");
            puts("1 — новый матч; 2 — загрузить сохранение; 0 — выход");
            int choice;
            if (!ask_number(0, 2, &choice) || choice == 0) break;
            if (choice == 2) {
                if (!ask_save_path(save_path, (int)sizeof save_path)) break;
                if (!save_load(save_path, &game)) puts("Сохранение не найдено или повреждено.");
                continue;
            }

            puts("Количество игроков (2–10):");
            int count;
            if (!ask_number(GAME_MIN_PLAYERS, GAME_MAX_PLAYERS, &count)) break;
            char name_storage[GAME_MAX_PLAYERS][GAME_NAME_CAPACITY];
            const char *names[GAME_MAX_PLAYERS];
            int complete = 1;
            for (int i = 0; i < count; ++i) {
                char prompt[64];
                snprintf(prompt, sizeof prompt, "Имя игрока %d: ", i + 1);
                if (!ask_text(prompt, name_storage[i], GAME_NAME_CAPACITY)) {
                    complete = 0;
                    break;
                }
                names[i] = name_storage[i];
            }
            if (!complete || !ask_save_path(save_path, (int)sizeof save_path)) break;
            int result = game_new(&game, names, count);
            if (result != GAME_OK) {
                puts("Не удалось создать матч.");
                continue;
            }
            auto_save(save_path, &game);
            continue;
        }

        show_state(&game);
        int choice;
        if (game.phase == GAME_MATCH_OVER) {
            puts("1 — новый матч; 0 — выход");
            if (!ask_number(0, 1, &choice) || choice == 0) break;
            game_destroy(&game);
            continue;
        }
        if (game.phase == GAME_ROUND_OVER) {
            puts("1 — следующий раунд; 2 — сохранить; 0 — выход");
            if (!ask_number(0, 2, &choice) || choice == 0) break;
            if (choice == 2) {
                manual_save(save_path, &game);
            } else if (game_next_round(&game) == GAME_OK) {
                auto_save(save_path, &game);
            } else {
                puts("Не удалось начать следующий раунд.");
            }
            continue;
        }

        puts("1 — взять карту; 2 — хватит; 3 — перемешать; 4 — сохранить; 0 — выход");
        if (!ask_number(0, 4, &choice) || choice == 0) break;
        if (choice == 4) {
            manual_save(save_path, &game);
            continue;
        }

        int result = GAME_INVALID;
        if (choice == 1) result = game_draw(&game);
        if (choice == 2) result = game_stand(&game);
        if (choice == 3) result = game_shuffle(&game);
        if (result == GAME_OK) {
            auto_save(save_path, &game);
        } else if (result == GAME_NO_MEMORY) {
            puts("Недостаточно памяти; ход не выполнен.");
        } else if (result == GAME_NO_CARDS) {
            puts("В колоде больше нет карт.");
        } else {
            puts("Этот ход сейчас недопустим.");
        }
    }

    game_destroy(&game);
    puts("Игра завершена.");
    return 0;
}

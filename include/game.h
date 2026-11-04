#ifndef GAME21_GAME_H
#define GAME21_GAME_H

#include "deck.h"
#include "hand.h"

#define GAME_MIN_PLAYERS 2
#define GAME_MAX_PLAYERS 10
#define GAME_WINS_TO_FINISH 5
#define GAME_NAME_CAPACITY 64 /* 63 байта имени + '\0' */

/* Фазы матча. */
#define GAME_PLAYING 0    /* идёт раунд */
#define GAME_ROUND_OVER 1 /* раунд закончен, ждём следующий */
#define GAME_MATCH_OVER 2 /* кто-то набрал 5 побед */

/* Результаты игровых действий. */
#define GAME_OK 1
#define GAME_INVALID 0    /* действие сейчас недопустимо */
#define GAME_NO_MEMORY -1 /* malloc не смог выделить память */
#define GAME_NO_CARDS -2  /* колода пуста */

typedef struct {
    char name[GAME_NAME_CAPACITY];
    Hand hand;    /* список карт игрока */
    int wins;     /* победы в матче */
    int standing; /* 1 — сказал «хватит» в этом раунде */
    int busted;   /* 1 — перебор, выбыл из раунда */
} Player;

typedef struct {
    Player *players; /* динамический массив из player_count игроков */
    int player_count;
    Deck deck;
    int phase;
    int current_player; /* чей ход; -1 между раундами и после матча */
} Game;

/* Создаёт матч: игроки, перемешанная колода, каждому по одной карте
   (первый круг). Game должен быть пустым: Game game = {0}; */
int game_new(Game *game, const char *const *names, int count);

/* Текущий игрок берёт карту (узел переносится из колоды в руку).
   При переборе вся рука переносится в низ колоды.
   При 21 очке игрок автоматически говорит «хватит». Ход переходит дальше. */
int game_draw(Game *game);

/* Текущий игрок говорит «хватит» и больше не ходит в этом раунде. */
int game_stand(Game *game);

/* Текущий игрок перемешивает колоду. Ход НЕ передаётся.
   GAME_NO_MEMORY — не хватило памяти на временный массив. */
int game_shuffle(Game *game);

/* Начинает новый раунд с полной колодой; победы игроков сохраняются. */
int game_next_round(Game *game);

/* Лучший счёт раунда (не больше 21) среди невыбывших; -1, если таких нет. */
int game_best_score(const Game *game);

/* 1, если игрок index — один из победителей раунда (лучший счёт). */
int game_is_round_winner(const Game *game, int index);

/* Полная проверка состояния: поля в допустимых границах, руки
   отсортированы, каждая из 52 карт лежит ровно в одном месте. */
int game_validate(const Game *game);

/* Освобождает всю память матча и обнуляет структуру. */
void game_destroy(Game *game);

#endif

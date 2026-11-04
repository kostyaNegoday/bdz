#include "game.h"
#include <stdlib.h>
#include <string.h>

/* Может ли игрок ещё ходить в этом раунде. */
static int player_is_active(const Player *player) {
    return !player->standing && !player->busted;
}

/* Сколько игроков ещё не выбыло (включая сказавших «хватит»). */
static int players_in_round(const Game *game) {
    int count = 0;
    for (int i = 0; i < game->player_count; ++i) {
        if (!game->players[i].busted) ++count;
    }
    return count;
}

int game_best_score(const Game *game) {
    if (game == NULL || game->players == NULL) return -1;
    int best = -1;
    for (int i = 0; i < game->player_count; ++i) {
        if (!game->players[i].busted) {
            int score = hand_score(&game->players[i].hand);
            if (score > best) best = score;
        }
    }
    return best;
}

int game_is_round_winner(const Game *game, int index) {
    if (game == NULL || game->players == NULL ||
        index < 0 || index >= game->player_count) return 0;
    const Player *player = &game->players[index];
    int best = game_best_score(game);
    return best >= 0 && !player->busted && hand_score(&player->hand) == best;
}

/* Начисляет победы всем лидерам раунда и проверяет конец матча. */
static void finish_round(Game *game) {
    for (int i = 0; i < game->player_count; ++i) {
        if (game_is_round_winner(game, i)) ++game->players[i].wins;
    }

    game->phase = GAME_ROUND_OVER;
    game->current_player = -1;
    for (int i = 0; i < game->player_count; ++i) {
        if (game->players[i].wins >= GAME_WINS_TO_FINISH) {
            game->phase = GAME_MATCH_OVER;
        }
    }
}

/* Передаёт ход следующему активному игроку по кругу после previous.
   Раунд заканчивается, если колода пуста, ходить некому или в игре
   остался один невыбывший игрок (ему уже не с кем соревноваться). */
static void advance_turn(Game *game, int previous) {
    if (game->deck.count == 0 || players_in_round(game) < 2) {
        finish_round(game);
        return;
    }
    for (int offset = 1; offset <= game->player_count; ++offset) {
        int index = (previous + offset) % game->player_count;
        if (player_is_active(&game->players[index])) {
            game->current_player = index;
            return;
        }
    }
    finish_round(game);
}

/* Общая проверка перед любым ходом во время раунда. */
static Player *current_active_player(Game *game) {
    if (game == NULL || !game_validate(game) || game->phase != GAME_PLAYING) {
        return NULL;
    }
    return &game->players[game->current_player];
}

void game_destroy(Game *game) {
    if (game == NULL) return;
    if (game->players != NULL) {
        for (int i = 0; i < game->player_count; ++i) {
            hand_clear(&game->players[i].hand);
        }
    }
    free(game->players);
    deck_destroy(&game->deck);
    *game = (Game){0};
}

int game_new(Game *game, const char *const *names, int count) {
    if (game == NULL || names == NULL || count < GAME_MIN_PLAYERS ||
        count > GAME_MAX_PLAYERS || game->players != NULL ||
        game->deck.top != NULL || game->player_count != 0) return GAME_INVALID;

    for (int i = 0; i < count; ++i) {
        if (names[i] == NULL || names[i][0] == '\0' ||
            strlen(names[i]) >= GAME_NAME_CAPACITY ||
            strpbrk(names[i], "\r\n") != NULL) return GAME_INVALID;
    }

    /* Собираем матч во временной структуре: при любой ошибке
       освобождаем её, а *game остаётся нетронутым. */
    Game fresh = {0};
    fresh.players = calloc((size_t)count, sizeof *fresh.players);
    if (fresh.players == NULL) return GAME_NO_MEMORY;
    fresh.player_count = count;
    fresh.phase = GAME_PLAYING;
    fresh.current_player = 0;

    for (int i = 0; i < count; ++i) {
        strcpy(fresh.players[i].name, names[i]);
        hand_init(&fresh.players[i].hand);
    }

    if (!deck_init_full(&fresh.deck) || !deck_shuffle(&fresh.deck)) {
        game_destroy(&fresh);
        return GAME_NO_MEMORY;
    }

    /* Первый круг: каждый по очереди получает одну карту.
       52 карт хватает на 10 игроков, поэтому deck_draw здесь не вернёт NULL. */
    for (int i = 0; i < count; ++i) {
        hand_insert_sorted(&fresh.players[i].hand, deck_draw(&fresh.deck));
    }

    *game = fresh;
    return GAME_OK;
}

int game_draw(Game *game) {
    Player *player = current_active_player(game);
    if (player == NULL) return GAME_INVALID;

    /* Узел карты переносится из колоды в руку — без копирования и malloc. */
    CardNode *node = deck_draw(&game->deck);
    if (node == NULL) return GAME_NO_CARDS;
    hand_insert_sorted(&player->hand, node);

    int score = hand_score(&player->hand);
    if (score > HAND_MAX_SCORE) {
        /* Перебор: вся цепочка карт игрока переезжает в низ колоды.
           Так следующий игрок не вытянет только что показанные карты. */
        player->busted = 1;
        deck_put_bottom(&game->deck, hand_take_all(&player->hand));
    } else if (score == HAND_MAX_SCORE) {
        player->standing = 1; /* 21 — лучше уже не будет */
    }

    advance_turn(game, game->current_player);
    return GAME_OK;
}

int game_stand(Game *game) {
    Player *player = current_active_player(game);
    if (player == NULL) return GAME_INVALID;
    player->standing = 1;
    advance_turn(game, game->current_player);
    return GAME_OK;
}

int game_shuffle(Game *game) {
    if (current_active_player(game) == NULL) return GAME_INVALID;
    return deck_shuffle(&game->deck) ? GAME_OK : GAME_NO_MEMORY;
}

int game_next_round(Game *game) {
    if (game == NULL || !game_validate(game) || game->phase != GAME_ROUND_OVER) {
        return GAME_INVALID;
    }
    const char *names[GAME_MAX_PLAYERS];
    for (int i = 0; i < game->player_count; ++i) names[i] = game->players[i].name;

    /* Новый раунд = новый матч с теми же именами + перенесённые победы. */
    Game fresh = {0};
    int result = game_new(&fresh, names, game->player_count);
    if (result != GAME_OK) return result;
    for (int i = 0; i < game->player_count; ++i) {
        fresh.players[i].wins = game->players[i].wins;
    }
    game_destroy(game);
    *game = fresh;
    return GAME_OK;
}

/* Проходит список карт: проверяет id, отмечает каждую карту в seen
   (повтор = ошибка) и, если sorted, порядок по card_compare.
   В *last записывает последний узел. Возвращает длину списка или -1. */
static int check_card_list(const CardNode *head, int seen[CARD_COUNT], int sorted,
                           const CardNode **last) {
    int length = 0;
    *last = NULL;
    for (const CardNode *node = head; node != NULL; node = node->next) {
        int id = node->card.id;
        if (id < 0 || id >= CARD_COUNT || seen[id]++) return -1;
        if (sorted && *last != NULL && card_compare((*last)->card, node->card) > 0) return -1;
        *last = node;
        if (++length > CARD_COUNT) return -1; /* защита от зацикленного списка */
    }
    return length;
}

int game_validate(const Game *game) {
    if (game == NULL || game->players == NULL ||
        game->player_count < GAME_MIN_PLAYERS || game->player_count > GAME_MAX_PLAYERS ||
        game->phase < GAME_PLAYING || game->phase > GAME_MATCH_OVER) return 0;

    /* seen[id] — сколько раз карта id встретилась в колоде и руках. */
    int seen[CARD_COUNT] = {0};
    const CardNode *last;
    int total = check_card_list(game->deck.top, seen, 0, &last);
    if (total != game->deck.count || last != game->deck.bottom) return 0;

    int has_match_winner = 0;
    int has_active = 0;
    for (int i = 0; i < game->player_count; ++i) {
        const Player *player = &game->players[i];
        if (memchr(player->name, '\0', GAME_NAME_CAPACITY) == NULL ||
            player->name[0] == '\0' || strpbrk(player->name, "\r\n") != NULL ||
            player->wins < 0 || player->wins > GAME_WINS_TO_FINISH ||
            (player->standing != 0 && player->standing != 1) ||
            (player->busted != 0 && player->busted != 1) ||
            (player->standing && player->busted)) return 0;
        if (player->wins >= GAME_WINS_TO_FINISH) has_match_winner = 1;
        if (player_is_active(player)) has_active = 1;

        int hand_count = check_card_list(player->hand.head, seen, 1, &last);
        if (hand_count < 0 || hand_count != player->hand.count) return 0;
        /* У выбывшего рука пуста, у остальных — от 1 карты и не больше 21 очка. */
        if (player->busted ? hand_count != 0
                           : hand_count == 0 || hand_score(&player->hand) > HAND_MAX_SCORE) {
            return 0;
        }
        total += hand_count;
    }

    if (total != CARD_COUNT) return 0;
    if (game->phase == GAME_PLAYING) {
        if (has_match_winner || !has_active || game->deck.count == 0 ||
            players_in_round(game) < 2 ||
            game->current_player < 0 || game->current_player >= game->player_count ||
            !player_is_active(&game->players[game->current_player])) return 0;
    } else {
        if (game->current_player != -1) return 0;
        if ((game->phase == GAME_MATCH_OVER) != has_match_winner) return 0;
    }
    return 1;
}

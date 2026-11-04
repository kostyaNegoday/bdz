#include "game.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static CardNode *find_in_deck(Game *game, int desired_id) {
    for (CardNode *node = game->deck.top; node != NULL; node = node->next) {
        if (node->card.id == desired_id) return node;
    }
    assert(0 && "desired card missing from deck");
    return NULL;
}

/* Swap card values, so every card still appears exactly once. */
static void swap_cards(CardNode *a, CardNode *b) {
    Card tmp = a->card;
    a->card = b->card;
    b->card = tmp;
}

static void swap_deck_card_with_hand(Game *game, int player, int desired_id) {
    swap_cards(find_in_deck(game, desired_id), game->players[player].hand.head);
}

static void put_card_on_top(Game *game, int desired_id) {
    swap_cards(find_in_deck(game, desired_id), game->deck.top);
}

/* Id of some deck card with the given rank (last match), or -1. */
static int deck_card_with_rank(const Game *game, int min_rank, int max_rank) {
    int found = -1;
    for (const CardNode *node = game->deck.top; node != NULL; node = node->next) {
        int rank = card_rank(node->card);
        if (rank >= min_rank && rank <= max_rank) found = node->card.id;
    }
    return found;
}

int main(void) {
    const char *names[] = {"Анна", "Борис"};
    srand(7);
    Game game = {0};
    assert(game_new(&game, names, 2) == GAME_OK);
    assert(game_validate(&game));
    assert(game.deck.count == 50);
    assert(game.players[0].hand.count == 1 && game.players[1].hand.count == 1);
    assert(game_shuffle(&game) == GAME_OK && game.current_player == 0);
    assert(game_stand(&game) == GAME_OK && game.current_player == 1);
    assert(game_stand(&game) == GAME_OK && game.phase == GAME_ROUND_OVER);
    assert(game_validate(&game));
    assert(game_next_round(&game) == GAME_OK);
    assert(game_validate(&game) && game.deck.count == 50);
    game_destroy(&game);

    /* Two equal leaders who both start this round with four wins. */
    assert(game_new(&game, names, 2) == GAME_OK);
    int rank = card_rank(game.players[0].hand.head->card);
    if (card_rank(game.players[1].hand.head->card) != rank) {
        int desired = deck_card_with_rank(&game, rank, rank);
        assert(desired >= 0);
        swap_deck_card_with_hand(&game, 1, desired);
    }
    game.players[0].wins = 4;
    game.players[1].wins = 4;
    assert(game_validate(&game));
    assert(game_stand(&game) == GAME_OK);
    assert(game_stand(&game) == GAME_OK);
    assert(game.phase == GAME_MATCH_OVER);
    assert(game.players[0].wins == 5 && game.players[1].wins == 5);
    assert(game_validate(&game));
    game_destroy(&game);

    /* Force 10 + 10 + 2 for player zero; all IDs remain unique. */
    assert(game_new(&game, names, 2) == GAME_OK);
    int ten_id = deck_card_with_rank(&game, 10, 10);
    assert(ten_id >= 0);
    swap_deck_card_with_hand(&game, 0, ten_id);
    int other_ten = deck_card_with_rank(&game, 10, 13);
    assert(other_ten >= 0);
    put_card_on_top(&game, other_ten);
    assert(game_draw(&game) == GAME_OK);
    assert(game.current_player == 1);
    assert(game_stand(&game) == GAME_OK);
    int two_id = deck_card_with_rank(&game, 2, 2);
    assert(two_id >= 0);
    put_card_on_top(&game, two_id);
    assert(game_draw(&game) == GAME_OK);
    assert(game.players[0].busted && game.players[0].hand.count == 0);
    assert(game.phase == GAME_ROUND_OVER && game.players[1].wins == 1);
    assert(game_validate(&game));
    game_destroy(&game);

    /* Player zero busts while player one is still drawing: the round ends
       at once, the survivor wins and the busted cards go to the deck bottom. */
    assert(game_new(&game, names, 2) == GAME_OK);
    int ten = deck_card_with_rank(&game, 10, 10);
    swap_deck_card_with_hand(&game, 0, ten);
    int king = deck_card_with_rank(&game, 13, 13);
    put_card_on_top(&game, king);
    assert(game_draw(&game) == GAME_OK && game.current_player == 1); /* 20 */
    int five = deck_card_with_rank(&game, 5, 5);
    put_card_on_top(&game, five);
    assert(game_draw(&game) == GAME_OK && game.current_player == 0);
    int three = deck_card_with_rank(&game, 3, 3);
    put_card_on_top(&game, three);
    assert(game_draw(&game) == GAME_OK); /* 23: bust */
    assert(game.players[0].busted && game.players[0].hand.count == 0);
    assert(game.phase == GAME_ROUND_OVER && game.players[1].wins == 1);
    assert(game.deck.count == CARD_COUNT - 2);
    int position = 0;
    for (CardNode *node = game.deck.top; node != NULL; node = node->next, ++position) {
        if (position >= CARD_COUNT - 2 - 3) {
            int id = node->card.id;
            assert(id == ten || id == king || id == three); /* bottom three */
        }
    }
    assert(game_validate(&game));
    game_destroy(&game);

    /* Exactly 21 points: the player stands automatically. */
    assert(game_new(&game, names, 2) == GAME_OK);
    int ace = deck_card_with_rank(&game, 14, 14);
    swap_deck_card_with_hand(&game, 0, ace);
    int queen = deck_card_with_rank(&game, 12, 12);
    put_card_on_top(&game, queen);
    assert(game_draw(&game) == GAME_OK);
    assert(hand_score(&game.players[0].hand) == 21 && game.players[0].standing);
    assert(game.current_player == 1);
    assert(game_stand(&game) == GAME_OK);
    assert(game.phase == GAME_ROUND_OVER && game.players[0].wins == 1);
    assert(game_best_score(&game) == 21 && game_is_round_winner(&game, 0));
    assert(!game_is_round_winner(&game, 1));
    game_destroy(&game);

    /* The upper player limit still deals one unique card to everyone. */
    const char *many_names[GAME_MAX_PLAYERS] = {
        "P1", "P2", "P3", "P4", "P5",
        "P6", "P7", "P8", "P9", "P10"
    };
    assert(game_new(&game, many_names, GAME_MAX_PLAYERS) == GAME_OK);
    assert(game.deck.count == CARD_COUNT - GAME_MAX_PLAYERS);
    for (int i = 0; i < GAME_MAX_PLAYERS; ++i) {
        assert(game.players[i].hand.count == 1);
    }
    assert(game_validate(&game));
    for (int i = 0; i < GAME_MAX_PLAYERS; ++i) {
        assert(game_stand(&game) == GAME_OK);
    }
    assert(game.phase == GAME_ROUND_OVER);
    assert(game_validate(&game));
    game_destroy(&game);

    puts("game: OK");
    return 0;
}

#include "deck.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    Deck deck = {0};
    assert(deck_init_full(&deck));
    assert(deck.count == CARD_COUNT);
    int id = 0;
    for (CardNode *node = deck.top; node != NULL; node = node->next) {
        assert(node->card.id == id++);
    }
    assert(deck.bottom->card.id == CARD_COUNT - 1);

    srand(1234);
    assert(deck_shuffle(&deck));
    int seen[CARD_COUNT] = {0};
    int count = 0;
    CardNode *last = NULL;
    for (CardNode *node = deck.top; node != NULL; node = node->next) {
        assert(card_is_valid(node->card));
        assert(!seen[node->card.id]++);
        last = node;
        ++count;
    }
    assert(count == CARD_COUNT && last == deck.bottom);

    /* Draw everything, then return two cards to the bottom. */
    CardNode *drawn[CARD_COUNT];
    for (int i = 0; i < CARD_COUNT; ++i) assert((drawn[i] = deck_draw(&deck)) != NULL);
    assert(deck.count == 0 && deck.top == NULL && deck.bottom == NULL);
    assert(deck_draw(&deck) == NULL);
    deck_put_bottom(&deck, drawn[0]);
    deck_put_bottom(&deck, drawn[1]);
    assert(deck.count == 2 && deck.top == drawn[0] && deck.bottom == drawn[1]);
    assert(deck_draw(&deck) == drawn[0]); /* the first returned is on top */
    free(drawn[0]);
    for (int i = 2; i < CARD_COUNT; ++i) free(drawn[i]);
    deck_destroy(&deck);
    deck_destroy(&deck);
    puts("deck: OK");
    return 0;
}

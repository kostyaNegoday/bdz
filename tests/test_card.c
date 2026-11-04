#include <assert.h>
#include <stdio.h>
#include "card.h"

int main(void) {
    for (int id = 0; id < CARD_COUNT; ++id) {
        Card card = { id };
        assert(card_is_valid(card));
        assert(card_rank(card) >= 2 && card_rank(card) <= 14);
        assert(card_suit(card) >= 0 && card_suit(card) < 4);
    }
    assert(!card_is_valid((Card){ -1 }));
    assert(!card_is_valid((Card){ CARD_COUNT }));
    assert(card_compare((Card){ 0 }, (Card){ 1 }) < 0);
    assert(card_compare((Card){ 0 }, (Card){ 13 }) < 0);

    CardNode *node = card_node_create((Card){ 5 });
    assert(node != NULL && node->card.id == 5 && node->next == NULL);
    node->next = card_node_create((Card){ 6 });
    assert(node->next != NULL);
    card_list_free(node);
    assert(card_node_create((Card){ CARD_COUNT }) == NULL);
    puts("card: OK");
    return 0;
}

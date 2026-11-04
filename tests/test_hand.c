#include "hand.h"
#include <assert.h>
#include <stdio.h>

int main(void) {
    Hand hand;
    hand_init(&hand);
    assert(hand_score(&hand) == 0);
    assert(hand_insert_sorted(&hand, card_node_create((Card){12}))); /* ace */
    assert(hand_insert_sorted(&hand, card_node_create((Card){7})));  /* nine */
    assert(hand_insert_sorted(&hand, card_node_create((Card){25}))); /* another ace */
    assert(hand_score(&hand) == 21);
    assert(hand_insert_sorted(&hand, card_node_create((Card){0})));  /* two */
    assert(hand_score(&hand) == 13);
    assert(hand.count == 4);
    for (CardNode *node = hand.head; node != NULL && node->next != NULL;
         node = node->next) {
        assert(card_compare(node->card, node->next->card) <= 0);
    }

    CardNode *chain = hand_take_all(&hand);
    assert(chain != NULL && hand.head == NULL && hand.count == 0);
    card_list_free(chain);

    assert(hand_insert_sorted(&hand, card_node_create((Card){10})));
    hand_clear(&hand);
    assert(hand.head == NULL && hand.count == 0);
    assert(!hand_insert_sorted(&hand, NULL));
    puts("hand: OK");
    return 0;
}

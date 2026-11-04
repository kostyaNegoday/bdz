#include "hand.h"
#include <stdlib.h>

#define ACE_RANK 14

void hand_init(Hand *hand) {
    if (hand == NULL) return;
    hand->head = NULL;
    hand->count = 0;
}

int hand_insert_sorted(Hand *hand, CardNode *node) {
    if (hand == NULL || node == NULL || !card_is_valid(node->card)) return 0;

    /* place указывает на поле, где хранится ссылка на текущий узел
       (head или next предыдущего), поэтому вставка в начало и в середину
       делается одним и тем же кодом. */
    CardNode **place = &hand->head;
    while (*place != NULL && card_compare((*place)->card, node->card) <= 0) {
        place = &(*place)->next;
    }
    node->next = *place;
    *place = node;
    ++hand->count;
    return 1;
}

int hand_score(const Hand *hand) {
    if (hand == NULL) return -1;
    int score = 0;
    int aces = 0; /* тузы, которые пока считаются за 11 */
    for (const CardNode *node = hand->head; node != NULL; node = node->next) {
        int rank = card_rank(node->card);
        if (rank == 0) return -1;
        if (rank == ACE_RANK) {
            score += 11;
            ++aces;
        } else if (rank >= 10) {
            score += 10;
        } else {
            score += rank;
        }
    }
    while (score > HAND_MAX_SCORE && aces > 0) {
        score -= 10; /* туз 11 -> 1 */
        --aces;
    }
    return score;
}

CardNode *hand_take_all(Hand *hand) {
    if (hand == NULL) return NULL;
    CardNode *chain = hand->head;
    hand_init(hand);
    return chain;
}

void hand_clear(Hand *hand) {
    if (hand == NULL) return;
    card_list_free(hand->head);
    hand_init(hand);
}

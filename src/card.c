#include "card.h"
#include <stdlib.h>

int card_is_valid(Card card) {
    return card.id >= 0 && card.id < CARD_COUNT;
}

int card_rank(Card card) {
    return card_is_valid(card) ? card.id % RANK_COUNT + 2 : 0;
}

int card_suit(Card card) {
    return card_is_valid(card) ? card.id / RANK_COUNT : -1;
}

int card_compare(Card a, Card b) {
    int rank_a = card_rank(a);
    int rank_b = card_rank(b);
    /* (x > y) - (x < y) даёт 1, 0 или -1 без риска переполнения. */
    if (rank_a != rank_b) return (rank_a > rank_b) - (rank_a < rank_b);
    return (card_suit(a) > card_suit(b)) - (card_suit(a) < card_suit(b));
}

const char *card_rank_name(Card card) {
    static const char *names[RANK_COUNT] = {
        "2", "3", "4", "5", "6", "7", "8", "9", "10", "В", "Д", "К", "Т"
    };
    return card_is_valid(card) ? names[card.id % RANK_COUNT] : "?";
}

const char *card_suit_name(Card card) {
    static const char *names[SUIT_COUNT] = { "треф", "бубен", "червей", "пик" };
    return card_is_valid(card) ? names[card_suit(card)] : "?";
}

CardNode *card_node_create(Card card) {
    if (!card_is_valid(card)) return NULL;
    CardNode *node = malloc(sizeof *node);
    if (node == NULL) return NULL;
    node->card = card;
    node->next = NULL;
    return node;
}

void card_list_free(CardNode *head) {
    while (head != NULL) {
        CardNode *next = head->next; /* запоминаем до free */
        free(head);
        head = next;
    }
}

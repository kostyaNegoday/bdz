#include "deck.h"
#include <stdlib.h>

int deck_init_full(Deck *deck) {
    if (deck == NULL || deck->top != NULL) return 0;
    for (int id = 0; id < CARD_COUNT; ++id) {
        CardNode *node = card_node_create((Card){ id });
        if (node == NULL) {
            deck_destroy(deck); /* освобождаем уже созданные узлы */
            return 0;
        }
        deck_put_bottom(deck, node);
    }
    return 1;
}

CardNode *deck_draw(Deck *deck) {
    if (deck == NULL || deck->top == NULL) return NULL;
    CardNode *node = deck->top;
    deck->top = node->next;
    if (deck->top == NULL) deck->bottom = NULL; /* взяли последнюю карту */
    node->next = NULL;
    --deck->count;
    return node;
}

void deck_put_bottom(Deck *deck, CardNode *chain) {
    if (deck == NULL) return;
    while (chain != NULL) {
        CardNode *next = chain->next;
        chain->next = NULL;
        if (deck->bottom == NULL) {
            deck->top = chain; /* колода была пуста */
        } else {
            deck->bottom->next = chain;
        }
        deck->bottom = chain;
        ++deck->count;
        chain = next;
    }
}

int deck_shuffle(Deck *deck) {
    if (deck == NULL) return 0;
    if (deck->count < 2) return 1;

    /* В списке нельзя сразу перейти к i-му элементу, поэтому собираем
       указатели на узлы во временный массив, мешаем его и связываем заново. */
    CardNode **nodes = malloc((size_t)deck->count * sizeof *nodes);
    if (nodes == NULL) return 0;
    int n = 0;
    for (CardNode *node = deck->top; node != NULL && n < deck->count; node = node->next) {
        nodes[n++] = node;
    }

    /* Каждую позицию i меняем со случайной позицией 0..i. */
    for (int i = n - 1; i > 0; --i) {
        int j = rand() % (i + 1);
        CardNode *tmp = nodes[i];
        nodes[i] = nodes[j];
        nodes[j] = tmp;
    }

    for (int i = 0; i < n - 1; ++i) nodes[i]->next = nodes[i + 1];
    nodes[n - 1]->next = NULL;
    deck->top = nodes[0];
    deck->bottom = nodes[n - 1];
    free(nodes);
    return 1;
}

void deck_destroy(Deck *deck) {
    if (deck == NULL) return;
    card_list_free(deck->top);
    *deck = (Deck){0};
}

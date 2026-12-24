#include "deck.h"
#include <stdlib.h>


//инициализация стола, функция создает колоду для конкретного стола
int deckinit(deck *deck){
    if (deck == NULL || deck->top !=NULL) return 0;
    for (int id =0; id<CARDCOUNT; ++id){
        CardNode *node = createCardNode((card){id, 0, 0});
        if (node == NULL) {
            deckdestroy(deck);
            return 0;
        }
        deckbottom(deck, node);
    }
    return 1;
}


//берет верхнюю карту из колоды и возвращает указатель на нее
CardNode *deckdraw(deck *deck) {
    if (deck == NULL ||deck->top == NULL) return NULL;
    CardNode *node = deck->top;
    deck->top = node->next;
    if (deck->top == NULL) deck->bottom = NULL;
    node->next = NULL;
    --deck->count;
    return node;
}


//функция добавляет карты в конец колоды если игрок перебрал карт
void deckbottom (deck *deck, CardNode *chain){
    if (deck == NULL) return;
    while (chain!=NULL){
        CardNode *next = chain->next;
        chain->next = NULL;
        if (deck->bottom == NULL){
            deck->top = chain;
            deck->bottom = chain;
        } else {
            deck->bottom->next = chain;
            deck->bottom = chain;
        }
        ++deck->count;
        chain = next;
    }
}



//функция перемешивает колоду
int deckshuffle(deck *deck){
    if (deck == NULL) return 0;
    if (deck->count < 2) return 1;
    CardNode **nodes = malloc((size_t)deck->count * sizeof(CardNode *));
    if (nodes == NULL) return 0;
    int n = 0;
    for (CardNode *node = deck->top; node != NULL && n<deck->count; node = node->next){
        nodes[n++] = node;
    }
    for(int i = n - 1; i > 0; --i){
        int j = rand() % (i + 1);
        CardNode *tmp = *(nodes + i);
        *(nodes + i) = *(nodes + j);
        *(nodes + j) = tmp;
    }

    for (int i = 0; i < n - 1; i++) nodes[i]->next = nodes[i+1];
    nodes[n-1]->next = NULL;
    deck->top = nodes[0];
    deck->bottom = nodes[n-1];
    free(nodes);
    return 1;
}


//функция в конце раунда очищает колоду
void deckdestroy(deck *deck){
    if (deck == NULL) return;
    freeCardNode(deck->top);
    deck->top = NULL;
    deck->bottom = NULL;
    deck->count = 0;
}

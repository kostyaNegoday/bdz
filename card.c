#include "card.h"
#include <stdlib.h>

//функция валидации карты - проверки что айдишник в нужном диапазоне
int validcard(card card) {
    return (card.id >= 0 && card.id < CARDCOUNT);
}


//функция задает карте номинал
int rank(card card) {
    if (!validcard(card)) return 0;
    return card.rank;
}


//функция задает карте масть
int suit(card card) {
    if (!validcard(card)) return -1;
    return card.suit;
}


//функция сравнивает две карты для сортировки руки
int cardsort(card c, card c1) {
    int rank1 = rank(c);
    int rank2 = rank(c1);
    if (rank1 != rank2) return (rank1>rank2) - (rank1<rank2);
    return (suit(c) > suit(c1)) - (suit(c) < suit(c1));
}


//задаем карте номинал для вывода
char *cardrankname(card card) {
    char *names[RANKCOUNT] = {"2", "3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A"};
    if (!validcard(card)) return "?";
    return names[rank(card) - 2];
}


//тоже самое но с мастью
char *cardsuitname(card card) {
    char *names[SUITCOUNT] = {"♥", "♦", "♣", "♠"};
    if (!validcard(card)) return "?";
    return names[suit(card)];
}


//функция создает односвязный нодлист в котором будет хранить все карты
CardNode *createCardNode(card card) {
    if (!validcard(card)) return NULL;
    CardNode *node = malloc(sizeof *node);
    if (node == NULL) return NULL;
    card.rank = card.id % RANKCOUNT + 2;
    card.suit = card.id / RANKCOUNT;
    node->card = card;
    node->next = NULL;
    return node;
}


//очистка нодлиста
void freeCardNode(CardNode *node) {
    while (node != NULL) {
        CardNode *next = node->next;
        free(node);
        node = next;
    }
}

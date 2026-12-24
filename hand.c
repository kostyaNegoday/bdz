#include "hand.h"
#include <stdlib.h>

//инициализация руки игрока
hand handinit(hand hand) {
    hand.head = NULL;
    hand.count = 0;
    return hand;
}

//функция добавляет карту в руку игрока но так чтобы они оставались отсортированными
int handsorted(hand *hand, CardNode *node) {
    if (hand == NULL|| node== NULL || !validcard(node->card)) return 0;
    CardNode **place = &hand->head;
    while (*place != NULL && cardsort((*place)->card, node->card) < 0) {
        place = &(*place)->next;
    }
    node ->next = *place;
    *place = node;
    ++hand->count;
    return 1;
}   


//функция возвращает общее количество очков в руке игрока
int handscore(hand *hand) {
    if (hand == NULL) return 0;
    int score = 0;
    int ace = 0;
    for (CardNode *node = hand->head; node!=NULL; node = node->next){
       int value = rank(node->card);
       if (value == 0) return -1;
       if (value == 14){
        score += 11;
        ace++;
       } else if (value >=10) {
        score +=10;
       } else {
        score+= value;
       }
    }
    while (score > 21 && ace > 0) {
        score-= 10;
        ace--;
    }
    return score;
}   


//забирает руку игрока но оставляя нодлист в памяти
CardNode *handtakeall(hand *h) {
    if (h == NULL) return NULL;
    CardNode *head = h->head;
    *h = handinit(*h);
    return head;
}


//очищает в буффере поля руки игрока
void handclear(hand *h) {
    if (h == NULL) return;
    CardNode *head = handtakeall(h);
    freeCardNode(head);
}

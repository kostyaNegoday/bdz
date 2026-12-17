#ifndef HAND
#define HAND
#include "card.h"

typedef struct {
    CardNode *head;
    int count;
} hand;

hand handinit(hand h);
int handsorted(hand *hand, CardNode *node);
int handscore(hand *hand);
CardNode *handtakeall(hand *hand);
void handclear(hand *hand);

#endif

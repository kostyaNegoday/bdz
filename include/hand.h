#ifndef GAME21_HAND_H
#define GAME21_HAND_H

#include "card.h"

#define HAND_MAX_SCORE 21 /* больше — перебор */

/* Рука игрока — список карт, всегда отсортированный по card_compare. */
typedef struct {
    CardNode *head; /* NULL — рука пуста */
    int count;
} Hand;

/* Делает руку пустой (без освобождения памяти — для новой руки). */
void hand_init(Hand *hand);

/* Вставляет готовый узел так, чтобы список остался отсортированным.
   Рука становится владельцем узла. 1 — успех, 0 — некорректный узел. */
int hand_insert_sorted(Hand *hand, CardNode *node);

/* Очки руки: 2..10 по номиналу, В/Д/К — 10, туз — 11 или 1.
   Тузы сначала считаются по 11, при переборе — по одному переводятся в 1.
   -1 для некорректной руки. */
int hand_score(const Hand *hand);

/* Забирает из руки всю цепочку узлов (рука становится пустой).
   Нужна, чтобы вернуть карты выбывшего игрока в колоду без malloc/free. */
CardNode *hand_take_all(Hand *hand);

/* Освобождает все узлы и делает руку пустой. */
void hand_clear(Hand *hand);

#endif

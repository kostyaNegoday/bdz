#ifndef GAME21_CARD_H
#define GAME21_CARD_H

#define CARD_COUNT 52 /* колода без джокеров */
#define RANK_COUNT 13 /* достоинства: 2..10, В, Д, К, Т */
#define SUIT_COUNT 4  /* масти: трефы, бубны, черви, пики */

/* Карта хранится одним числом id 0..51:
   достоинство = id % 13 (0 — двойка, 12 — туз), масть = id / 13. */
typedef struct {
    int id;
} Card;

/* Узел односвязного списка карт. Из таких узлов состоят и колода, и руки:
   когда игрок берёт карту, узел переносится из одного списка в другой. */
typedef struct CardNode {
    Card card;
    struct CardNode *next;
} CardNode;

/* 1, если id лежит в диапазоне 0..51, иначе 0. */
int card_is_valid(Card card);

/* Достоинство 2..14 (11 — валет, 12 — дама, 13 — король, 14 — туз);
   0 для некорректной карты. */
int card_rank(Card card);

/* Номер масти 0..3; -1 для некорректной карты. */
int card_suit(Card card);

/* Порядок карт в руке: сначала по достоинству, затем по масти.
   Возвращает отрицательное число, 0 или положительное, как strcmp. */
int card_compare(Card a, Card b);

/* Короткие названия для вывода ("10", "Д", "Т" ...; "треф", "пик" ...).
   Строки статические — их нельзя изменять и освобождать. */
const char *card_rank_name(Card card);
const char *card_suit_name(Card card);

/* Создаёт узел через malloc (next = NULL).
   NULL — карта некорректна или не хватило памяти. */
CardNode *card_node_create(Card card);

/* Освобождает всю цепочку узлов, начиная с head. */
void card_list_free(CardNode *head);

#endif

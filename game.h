#ifndef GAME
#define GAME
#include "deck.h"
#include "hand.h"

#define MAXSHUFFLES 2
#define MAXPLAYERS 10
#define MINPLAYERS 2
#define MAXNAME 64
#define MAXWINS 5

typedef enum {
    GAMEOK = 1,
    GAMEFAILED = 0,
    NOMEMORY = -1,
    EMPTYDECK = -2,
    SHUFFLELIMIT = -3
} gameResult;

typedef enum {
    PLAYING,
    ROUNDOVER,
    GAMEOVER
} gamePhase;

typedef struct {
    char name[MAXNAME];
    hand hand;
    int wins;
    int enough;
    int toomuch;
    int shufflesUsed;
} player;

typedef struct{
    player *players;
    int numPlayers;
    deck deck;
    gamePhase phase;
    int currentPlayer;
} game;

gameResult gameNew(game *game, char *names[], int count);
gameResult gameDraw(game *game);
gameResult gameStand(game *game);
gameResult gameShuffle(game *game);
gameResult gameNextround(game *game);
int bestScore(game *game);
int gameRoundWinner(game *game,int index);
int gameValidate(game *game);
void gameDestroy(game *game);

#endif

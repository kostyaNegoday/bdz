#include "save.h"
#include "input.h"
#include <ctype.h>
#include <stdio.h>
#include<stdlib.h>
#include <string.h>

//записывает число в файл сохранения
int writeNum(FILE *file, int number){
    return fprintf(file, "%d\n", number)>=0;

}

//читает число их файла сохранения
int readNum(FILE *file, int min, int max, int *val){
    char line[128];
    return inputReadline(file, line, (int)sizeof line) == 1 && inputParse(line,min,max,val);

}

//записывает в файл сохранения количество карт и потом айди каждой карты в нодлисте и возвращает то записался ли он корректно
int writeCardList(FILE *file, int count, CardNode *head){
    int ok = writeNum(file, count);
    for (CardNode *node = head; ok && node != NULL; node = node->next) {
        ok = writeNum(file, node->card.id);
    }
    return ok;

}


//считывает из файла сохранения то что было записано предыдущей функцией и возвращает указатель на нодлист
CardNode *readCardNode(FILE *file){
    card card;
    if(!readNum(file,0,CARDCOUNT-1, &card.id)) return NULL;
    return createCardNode(card);
}


//берет имя сохранения и собирает из него путь к файлу
int saveMakePath(char *name, char *path, char cap) {
    if (name == NULL || path == NULL || cap <= 0) return 0;
    size_t length = strlen(name);
    if (length == 0 || length >= SAVENAMECAP) return 0;
    if (sizeof SAVE_DIR - 1 + length + sizeof EXTENTION > (size_t)cap)
        return 0;
    for (size_t i = 0; i < length; ++i) {
        unsigned char ch = (unsigned char)name[i];
        if (!isalnum(ch) && ch != '_' && ch != '-') return 0;
    }
    strcpy(path, SAVE_DIR);
    strcat(path, name);
    strcat(path, EXTENTION);
    return 1;
}


/*записывает в файл сохранения все необходимые сведения об игре:
заголовок, колво игроков, кто сейчас ходит, айдишники карт в колоде,
имена игроков и айдишники карт в руке каждого на момент загрузки сохранения
*/
int saveWrite(char *path, game *game){
    size_t lengh = strlen(path);
    char *temppat = malloc(lengh+ sizeof ".tmp");
    if (temppat==NULL) return 0;
    memcpy(temppat, path, lengh);
    memcpy(temppat+lengh, ".tmp", sizeof ".tmp");

    FILE *file = fopen(temppat, "w");
    if (file == NULL){
        free(temppat);
        return 0;

    }

    int ok = fprintf(file, "GAME21 %d\n", SAVEFORMAT)>=0;
    if (ok) ok = writeNum(file, game->numPlayers);
    if (ok) ok = writeNum(file, game->phase);
    if (ok) ok = writeNum(file, game->currentPlayer);
    if (ok) ok = writeCardList(file, game->deck.count, game->deck.top);
    for (int i = 0; ok&&i<game->numPlayers;++i){
        player *player = &game->players[i];
        ok = fprintf(file, "%s\n", player->name)>=0;
        if (ok) ok = writeNum(file, player->wins);
        if (ok) ok = writeNum(file, player->enough);
        if (ok) ok = writeNum(file, player->toomuch);
        if (ok) ok= writeCardList(file, player->hand.count, player->hand.head);

    }

    if (fclose(file)!=0) ok=0;
    if(ok&&rename(temppat, path)!=0) ok = 0;
    if (!ok) remove(temppat);
    free(temppat);
    return ok;

}


/*
ссчитывает все поля из файла сохранения и выгружает их в нулевую структуру новосозданной игры
которая считается актуальной на время загрузки сохранения
*/
int saveLoad(char *path, game *g){
    if (path==NULL||g==NULL) return 0;
    FILE *file = fopen(path, "r");
    if (file ==NULL) return 0;

    game loaded = {0};
    char line[128];
    char expected[32];
    snprintf(expected, sizeof expected, "GAME21 %d", SAVEFORMAT);
    int ok = inputReadline(file, line, (int)sizeof line) == 1&&strcmp(line,expected)==0;
    if(ok) ok = readNum(file,MINPLAYERS, MAXPLAYERS, &loaded.numPlayers);
    if(ok) ok = readNum(file,PLAYING, GAMEOVER, &loaded.phase);
    if(ok) ok = readNum(file,-1, MAXPLAYERS-1, &loaded.currentPlayer);
    
    if (ok){
        loaded.players = calloc((size_t)loaded.numPlayers, sizeof *loaded.players);
        if (loaded.players==NULL) ok =0;

    }

    int deckCount = 0;
    if(ok) ok = readNum(file,0,CARDCOUNT,&deckCount);

    for (int i =0;ok&&i<deckCount;++i){
        CardNode *node = readCardNode(file);
        if(node == NULL) ok=0;
        deckbottom(&loaded.deck, node);

    }

    for (int i = 0; ok&&i<loaded.numPlayers;++i){
        player *player = &loaded.players[i];
        ok = inputReadline(file, player->name, MAXNAME)==1&&player->name[0]!='\0'&&strchr(player->name, '\r')==NULL;
        if (ok) ok = readNum(file,0,MAXWINS, &player->wins);
        if (ok) ok = readNum(file,0,1, &player->enough);
        if (ok) ok = readNum(file,0,1, &player->toomuch);
        int handCount = 0;
        if(ok) ok = readNum(file, 0,CARDCOUNT, &handCount);
        
        for (int j = 0; ok && j < handCount; ++j) {
            CardNode *node  =readCardNode(file);
            ok = handsorted(&player->hand, node);
        }



    }

    if (ok) {
        int ch;
        while ((ch = fgetc(file)) != EOF && isspace(ch)) {
        }
        if (ch != EOF) {
            fputs("В конце сохранения есть лишние символы\n", stderr);
            ok = 0;
        } else if (ferror(file)) {
            fputs("Ошибка при чтении сохранения\n", stderr);
            ok = 0;
        }
    }

    if (fclose(file)!=0) ok =0;
    if(ok) ok =gameValidate(&loaded);
    if(!ok){
        gameDestroy(&loaded);
        return 0;
    }
    gameDestroy(g);
    *g = loaded;
    return 1;
}


#include "save.h"
#include "input.h"
#include <ctype.h>
#include <stdio.h>
#include<stdlib.h>
#include <string.h>
#include <dirent.h>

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

    for (int i = 0; i < length; ++i) {
        char ch = name[i];
        int letter = (ch >= 'A' && ch <= 'Z') ||(ch >= 'a' && ch <= 'z');
        int digit = ch >= '0' && ch <= '9';
        if (!letter && !digit && ch != '_' && ch != '-') return 0;
    }
    int written = snprintf(path, (size_t)cap, "%s%s%s", SAVE_DIR, name, EXTENTION);
    return written >= 0 && written < cap;
}

int saveList(void){
    DIR *dir = opendir(SAVE_DIR);
    if (dir == NULL){
        perror("Ошибка открытия папки сохранений");
        return -1;
    }
    struct dirent *entry;
    int count = 0;
    int ext = (int)strlen(EXTENTION);
    while ((entry = readdir(dir)) != NULL){
        char *name = entry->d_name;
        int length = (int)strlen(name);
        if (length <= ext) continue;
        if (strcmp(name + length - ext, EXTENTION) != 0) continue;
        printf("%d. %.*s\n", ++count, length - ext, name);
    }
    closedir(dir);
    return count;
}

/*записывает в файл сохранения все необходимые сведения об игре:
заголовок, колво игроков, кто сейчас ходит, айдишники карт в колоде,
имена игроков и айдишники карт в руке каждого на момент загрузки сохранения
*/
char *saveWrite(char *path, game *game) {
    if (path == NULL||game==NULL) return "неверные параметры сохранения";
    FILE *file = fopen(path, "w");
    if (file == NULL) return "не удалось открыть файл для записи";

    int ok = fprintf(file, "GAME21 %d\n", SAVEFORMAT) >= 0;
    if (ok) ok = writeNum(file, game->numPlayers);
    if (ok) ok = writeNum(file, game->phase);
    if (ok) ok = writeNum(file, game->currentPlayer);
    if (ok) ok = writeCardList(file, game->deck.count, game->deck.top);

    for (int i = 0; ok && i < game->numPlayers; ++i) {
        player *player = &game->players[i];
        ok = fprintf(file, "%s\n", player->name) >= 0;
        if (ok) ok = writeNum(file, player->wins);
        if (ok) ok = writeNum(file, player->enough);
        if (ok) ok = writeNum(file, player->toomuch);
        if (ok) ok = writeNum(file, player->shufflesUsed);
        if (ok) ok = writeCardList(file, player->hand.count, player->hand.head);
    }


    if (ferror(file)) ok = 0;
    if (fclose(file) != 0) ok = 0;

    if (!ok) return "oшибка записи сохранения";
    return NULL;
}


/*
ссчитывает все поля из файла сохранения и выгружает их в нулевую структуру новосозданной игры
которая считается актуальной на время загрузки сохранения
*/
char *saveLoad(char *path, game *g){
    if (path==NULL||g==NULL) return "неверные параметры загрузки";
    FILE *file = fopen(path, "r");
    if (file ==NULL) return "не удалось открыть файл сохранения";

    game loaded = {0};
    char line[128];
    char expected[32];
    snprintf(expected, sizeof expected, "GAME21 %d", SAVEFORMAT);
    int ok = inputReadline(file, line, (int)sizeof line) == 1;
    if (ok) {
        int i = 0;
        while (line[i] == expected[i] && expected[i] != '\0') ++i;
        ok = line[i] == expected[i];
    }
    int phase;
    if (ok) ok = readNum(file, MINPLAYERS, MAXPLAYERS, &loaded.numPlayers);
    if (ok) ok = readNum(file, PLAYING, GAMEOVER, &phase);
    if (ok) loaded.phase = (gamePhase)phase;
    if (ok) ok = readNum(file, -1, MAXPLAYERS - 1, &loaded.currentPlayer);    
    if (ok) {
        loaded.players = malloc((size_t)loaded.numPlayers * sizeof *loaded.players);
        if (loaded.players == NULL) {
            ok = 0;
        } else {
            for (int i = 0; i < loaded.numPlayers; ++i) {
                loaded.players[i] = (player){0};
            }
        }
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
        ok = inputReadline(file, player->name, MAXNAME) == 1 &&
        player->name[0] != '\0';
        for (char *ch = player->name; ok && *ch != '\0'; ++ch) {
            if (*ch == '\r') ok = 0;
        }
        if (ok) ok = readNum(file,0,MAXWINS, &player->wins);
        if (ok) ok = readNum(file,0,1, &player->enough);
        if (ok) ok = readNum(file,0,1, &player->toomuch);
        if (ok) ok = readNum(file, 0, MAXSHUFFLES, &player->shufflesUsed);
        int handCount = 0;
        if(ok) ok = readNum(file, 0,CARDCOUNT, &handCount);
        
        for (int j = 0; ok && j < handCount; ++j) {
            CardNode *node  =readCardNode(file);
            ok = handsorted(&player->hand, node);
        }



    }

    if (ok) {
        if (ok) {
            char byte;
            while (fread(&byte, 1, 1, file) == 1) {
                if (!inputIsSpace(byte)) {
                    fprintf(stderr, "В конце сохранения есть лишние символы\n");
                    ok = 0;
                    break;
                }
            }
        }
    }

    char *error = NULL;
    if (ferror(file))
        error = "Ошибка чтения файла";
    if (fclose(file) != 0 && !error)
        error = "Ошибка закрытия файла";
    if (!error && (!ok || !gameValidate(&loaded)))
        error = "Не удалось загрузить данные сохранения";
    if (error){
        gameDestroy(&loaded);
        return error;
    }
    gameDestroy(g);
    *g = loaded;
    return NULL;    
}


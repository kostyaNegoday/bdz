#include "card.h"
#include "game.h"
#include "input.h"
#include "save.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//спрашивает от пользователя число на ввод, ввозвращает корректно ли оно ввелось
int askNum(int min, int max, int*ans){
    char line[128];
    for(;;){
        puts("Ваш выбор:");
        int res = inputReadline(stdin, line, (int)sizeof line);

        if (res ==0) return 0;
        if(res ==-2) {
            fprintf(stderr, "Ошибка чтения ввода\n");
            return 0;

        }
        if (res == 1&& inputParse(line, min, max,ans)) return 1;
        puts("Введите одно число из указанного диапазона");
    }
}


//спрашивает от пользователя текст на ввод, обрабатывает его, обрабатывает ошибки и возвращает флаг об успешном или не очень чтении ввода
int askText(char *pr, char *txt, int cap){
    for(;;){
        puts(pr);
        int res = inputReadline(stdin, txt, cap);
        if (res == 0) return 0;
        if (res==-2){
            fprintf(stderr, "Ошибка чтения ввода\n");
            return 0;
        }

        if (res == -1){
            fprintf(stdout, "Введите строку до %d байт без нулевых байтов\n",
                    cap - 1);
            continue;
        }

        int length = (int)strlen(txt);
        int begin = 0;
        while (begin < length && inputIsSpace(txt[begin])) ++begin;
        while (length > begin && inputIsSpace(txt[length - 1])) --length;

        txt[length] = '\0';
        if (begin == length) {
            puts("Строка не может быть пустой");
            continue;
        }
        if (begin > 0) {
            for (int i = 0; i <= length - begin; ++i) {
                txt[i] = txt[i + begin];
            }
        }
        return 1;
    }
}


//спрашивает у пользователя имя сохранения
int askSave(char *path, int cap){
    char name[SAVENAMECAP];
    for(;;){
        if(!askText("Имя сохранения (латиница, цифры, -, -)", name, (int)sizeof name)) return 0;
        if (saveMakePath(name, path, cap)) return 1;
        puts("Недопустимое имя сохранения");
    }
}

/*
функция выводит пользователю карты находящиеся у него в руке или сообщает о том что карт не осталось
*/
void showHand(hand *hand){
    if(hand->head ==NULL){
        fprintf(stdout, "Не осталось карт");
        return;
    }
    for (CardNode *node = hand->head; node!=NULL; node = node->next){
        fprintf(stdout, "%s%s", cardrankname(node->card), cardsuitname(node->card));
        if (node->next != NULL) fprintf(stdout, ", ");
    }
}


//бля если коротко то показывает состояние игры и выводит его в терминал
void showState(game *game){
    puts("\nИгра в 21");
    fprintf(stdout, "Карт в колоде %d\n", game->deck.count);
    for (int i =0;i< game->numPlayers; ++i){
        player *player = &game->players[i];
        fprintf(stdout, "%d. %s - побед: %d; рука: ",
                i + 1, player->name, player->wins);
        showHand(&player->hand);
        if(player->toomuch){
            fprintf(stdout, "  Перебор, вы выбыли!");

        } else{
            fprintf(stdout, "; очки: %d ", handscore(&player->hand));
            if (player->enough) fprintf(stdout, "; хватит");
        }
        puts("");
    }
    if (game->phase == PLAYING){
        fprintf(stdout, "Сейчас ходит: %s\n",
                game->players[game->currentPlayer].name);

    }else{
        int best = bestScore(game);
        if (best<0){
            puts("Раунд закончен без победителя");

        } else{
            fprintf(stdout, "Победители раунда набравшие %d очков: ", best);
            int first = 1;
            for (int i =0; i < game->numPlayers; ++i){
                if(gameRoundWinner(game, i)){
                    fprintf(stdout, "%s%s", first ? "" : ", ",
                            game->players[i].name);
                    first = 0;
                }
            }
            puts("");
        }

        if (game->phase == GAMEOVER){
            fprintf(stdout, "Победители матча: ");
            int first = 1;
            for (int i =0; i< game->numPlayers; ++i){
                if (game->players[i].wins >= MAXWINS){
                    fprintf(stdout, "%s%s", first ? "" : ", ",
                            game->players[i].name);
                    first = 0;
                }
            }
            puts("");
        }
    }
}


//автосохранение игры, вызывается в начале каждого раунда, после действия игрока и после создания нового матча
void autoSave(char *path, game *game){
    if(!saveWrite(path, game)){
        fprintf(stderr, "Не удалось обновить игру %s\n", path);
    }
}


//ручное сохранение игры, вызывается в моменты когда пользователь выбирает сохранить игру
void manualSave(char *path, game *game){
    if(saveWrite(path, game)){
        fprintf(stdout, "Игра сохранена в %s\n", path);
    }else{
        puts("Ошибка сохранения");
    }
}


/*
ну это вот мейн, в нем описан вообще весь пользовательский сценарий, 
действия которые игрок может делать, через мейн тут реализован весь ввод и
вывод, под которые подвязаный функции из других файлов потому что ну а зачем все пихать в один мейн 
короче вот такие дела надеюсь всем все понравилось!
*/
int main(void){
    srand(time(NULL));
    game game = {0};
    char savePath[SAVEPATHCAP];
    int saveEnabled = 0;

    for (;;){
        if (game.numPlayers == 0) {
            puts("\n Игра в 21");
            puts("1 - новый матч, 2 - згрузить сохранение, 0 - выход");
            int choice;
            if(!askNum(0,2, &choice)||choice == 0) break;
            if (choice == 2){
                if(!askSave(savePath, (int)sizeof savePath)) break;
                saveEnabled = saveLoad(savePath, &game);
                if (!saveEnabled) puts("сохранение не найдено");  
                continue;
            }

            puts("Количество игроков (2-10):");
            int count;
            if(!askNum(MINPLAYERS, MAXPLAYERS, &count)) break;
            char nameStorage[MAXPLAYERS][MAXNAME];
            char *names[MAXPLAYERS];
            int compl = 1;
            for (int i = 0; i< count; ++i){
                char prompt[64];
                snprintf(prompt, sizeof prompt, "Имя игрока %d: ", i+1);
                if(!askText(prompt, nameStorage[i], MAXNAME)){
                    compl = 0;
                    break;
                }
                names[i] = nameStorage[i];
            }
            if (!compl) break;
            puts("cохранять матч? 1 - да, 0 - игрть без сохранения");
            if (!askNum(0, 1, &saveEnabled)) break;
            if (saveEnabled && !askSave(savePath, (int)sizeof savePath)) break;
            int res = gameNew(&game, names, count);
            if(res != GAMEOK){
                puts("Не удалось создать матч");
                continue;
            }
            if (saveEnabled) autoSave(savePath, &game);
            continue;
        }


        showState(&game);
        int choice;
        if (game.phase == GAMEOVER) {
            puts("1 - новый матч, 0 - выход");
            if(!askNum(0,1, &choice)||choice == 0) break;
            gameDestroy(&game);
            continue;
        }

        if (game.phase == ROUNDOVER) {
            if (saveEnabled) {
            puts("1 - следующий раунд, 2 - сохранить игру, 0 - выход");
            } else {
                puts("1 - следующий раунд, 0 - выход");
            }
            if (!askNum(0, saveEnabled ?2:1, &choice)|| choice == 0) break;
            if (!askNum(0,2,&choice)|| choice == 0) break;
            if (choice == 2){
                manualSave(savePath, &game);
            } else if (gameNextround(&game) == GAMEOK) {
                if (saveEnabled) autoSave(savePath, &game);
            } else {
                puts("Не удалось начать следующий раунд");
            }
            continue;
        }

        puts("1 - вщять карту, 2 - хватит, 3 - перемешать, 4 - сохранить, 0 - выход");
        if(!askNum(0,4,&choice)||choice == 0) break;
        if (saveEnabled) {
        puts("1 - взять карту, 2 - хватит, 3 - перемешать, 4 - сохранить, 0 - выход");
        } else {
            puts("1 - взять карту, 2 - хватит, 3 - перемешать, 0 - выход");
        }
        if (!askNum(0, saveEnabled?4:3, &choice) ||choice == 0) break;
        if (choice == 4){
            manualSave(savePath, &game);
            continue;
        }

        int res = GAMEFAILED;
        switch (choice){
            case 1:
                res = gameDraw(&game);
                break;
            case 2:
                res = gameStand(&game);
                break;
            case 3:
                res = gameShuffle(&game);
                break;
        }
        if (res == GAMEOK){
            if (saveEnabled) autoSave(savePath, &game);
        } else if (res == NOMEMORY){
            puts("Недостаточно памяти");
        } else if (res == EMPTYDECK) {
            puts("В колоде больше нет карт");
        } else {
            puts("Этот ход сейчас недопустим");
        }


    }
    gameDestroy(&game);
    puts("Игра завершена.");



    return 0;
}


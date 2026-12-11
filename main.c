#include "card.h"
#include "game.h"
#include "input.h"
#include "save.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

//спрашивает от пользователя число на ввод, ввозвращает корректно ли оно ввелось
int askNum(int min, int max, int*ans){
    char line[128];
    for(;;){
        fputs("Ваш выбор: ", stdout);
        fflush(stdout);
        int res = inputReadline(stdin, line, (int)sizeof line);

        if (res ==0) return 0;
        if(res ==-2) {
            fputs("Ошибка чтения ввода\n", stderr);
            return 0;

        }
        if (res == 1&& inputParse(line, min, max,ans)) return 1;
        puts("Введите одно число из указанного диапазона");
    }
}


//спрашивает от пользователя текст на ввод, обрабатывает его, обрабатывает ошибки и возвращает флаг об успешном или не очень чтении ввода
int askText(char *pr, char *txt, int cap){
    for(;;){
        fputs(pr, stdout);
        fflush(stdout);
        int res = inputReadline(stdin, txt, cap);
        if (res == 0) return 0;
        if (res==-2){
            fputs("ошибка чтения ввода\n", stderr);
            return 0;
        }

        if (res == -1){
            printf("Переполнение! ввод должен быть не больше %d байт\n", cap-1);
            continue;
        }

        int lengh = (int)strlen(txt);
        int begin = 0;
        while (begin<lengh && isspace((char)txt[begin])){
            ++begin;
        }

        while (lengh>begin && isspace((char)txt[lengh-1])){
            --lengh;

        }

        txt[lengh] = '\0';
        if(begin==lengh) {
            puts("Строка не может быть пустой");
            continue;
        }
        if (begin >0) memmove(txt,txt+begin, (size_t)(lengh-begin +1));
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
        fputs("Не осталось карт", stdout);
        return;
    }
    for (CardNode *node = hand->head; node!=NULL; node = node->next){
        printf("%s%s", cardrankname(node->card), cardsuitname(node->card));
        if (node->next!=NULL) fputs(", ", stdout);
    }
}


//бля если коротко то показывает состояние игры и выводит его в терминал
void showState(game *game){
    puts("\nИгра в 21");
    printf("Карт в кололде %d\n", game->deck.count);
    for (int i =0;i< game->numPlayers; ++i){
        player *player = &game->players[i];
        printf("%d. %s - побед: %d; рука: ", i+1, player->name, player->wins);
        showHand(&player->hand);
        if(player->toomuch){
            fputs("  Перебор, вы выбыли!", stdout);

        } else{
            printf("; очки: %d ", handscore(&player->hand));
            if (player->enough) fputs("; хватит", stdout);
        }
        putchar('\n');
    }
    if (game->phase == PLAYING){
        printf("Сейчас ходит: %s\n", game->players[game->currentPlayer].name);

    }else{
        int best = bestScore(game);
        if (best<0){
            puts("Раунд закончен без победителя");

        } else{
            printf("Победители раунда набравшие %d очков: ", best);
            int first = 1;
            for (int i =0; i < game->numPlayers; ++i){
                if(gameRoundWinner(game, i)){
                    printf("%s%s", first ? "" : ", ", game->players[i].name);
                    first = 0;
                }
            }
            putchar('\n');
        }

        if (game->phase == GAMEOVER){
            printf("Победители матча: ", stdout);
            int first = 1;
            for (int i =0; i< game->numPlayers; ++i){
                if (game->players[i].wins >= MAXWINS){
                    printf("%s%s", first ? "" : ", ", game->players[i].name);
                    first = 0;
                }
            }
            putchar('\n');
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
        printf("Игра сохранена в %s\n", path);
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

    for (;;){
        if (game.numPlayers == 0) {
            puts("\n Игра в 21");
            puts("1 - новый матч, 2 - згрузить сохранение, 0 - выход");
            int choice;
            if(!askNum(0,2, &choice)||choice == 0) break;
            if (choice == 2){
                if(!askSave(savePath, (int)sizeof savePath)) break;
                if(!saveLoad(savePath, &game)) puts("Сохранение не найдено");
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
            if(!compl||!askSave(savePath, (int)sizeof savePath)) break;
            int res = gameNew(&game, names, count);
            if(res != GAMEOK){
                puts("Не удалось создать матч");
                continue;
            }
            autoSave(savePath, &game);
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
            puts("1 - следующий раунд, 2 - сохранить игру, 0 - выход");
            if (!askNum(0,2,&choice)|| choice == 0) break;
            if (choice == 2){
                manualSave(savePath, &game);
            } else if (gameNextround(&game) == GAMEOK) {
                autoSave(savePath, &game);
            } else {
                puts("Не удалось начать следующий раунд");
            }
            continue;
        }

        puts("1 - вщять карту, 2 - хватит, 3 - перемешать, 4 - сохранить, 0 - выход");
        if(!askNum(0,4,&choice)||choice == 0) break;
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
            autoSave(savePath, &game);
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


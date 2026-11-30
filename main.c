#include "card.h"
#include "game.h"
#include "input.h"
#include "save.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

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

int askSave(char *path, int cap){
    char name[SAVENAMECAP];
    for(;;){
        if(!askText("Имя сохранения (латиница, цифры, -, -)", name, (int)sizeof name)) return 0;
        if (saveMakePath(name, path, cap)) return 1;
        puts("Недопустимое имя сохранения");
    }
}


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

void showState(game *game){
    puts("\nИгра в 21");
    printf("Карт в кололде %d\n", game->deck.count);
    for (int i =0;i< game->numPlayers; ++i){
        player *player = &game->players[i];
        printf("%d. %s - побед: %d; рука: ", i+1, player->name, player->wins);
        showHand(&player->hand);
        if(player->toomuch){
            fputs("Перебор, вы выбыли!", stdout);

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
int main(void){
    printf("nachalo\n");
    return 0;
}

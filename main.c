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

int main(void){
    printf("nachalo\n");
    return 0;
}

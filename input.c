#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>


//проверка введенного символа на то является ли он пробелом
int inputIsSpace(int ch){
    return ch == ' ' || ch == '\t'||ch == '\n';
}

//проверяет ввод, записывает его в буффер и возвращает флаг о том успешно ли прошло чтение
int inputReadline(FILE *stream, char *buffer, int cap) {
    if (stream == NULL || buffer == NULL || cap < 2) {
        puts("Неверные параметры чтения строки\n");
        return -2;
    }
    int used =0;
    int tooL = 0;
    int hasNul = 0;
    char byte;

    while(fread(&byte, 1, 1, stream)==1){
        if (byte == '\n'){
            buffer[used] = '\0';
            return (tooL || hasNul) ? -1 : 1;
        }
        if (byte == '\0') hasNul = 1;
        if (used < cap-1){
            buffer[used++] = (char)byte;
        } else {
            tooL = 1;
        }
    }
    
    buffer[used] = '\0';
    return used = 0?0:-2;

}

//проверяет можно ли принять ввод цифр и возвращает прошел ли он
int inputParse(char *text, int min, int max, int *outValue){
    if (text==NULL||outValue==NULL||min>max) return 0;
    while (inputIsSpace(*text)) ++text;

    int neg = *text == '-';
    if(*text == '+'||*text=='-') ++text;
    if (*text <'0'||*text > '9') return 0;

    int num = 0;
    int lim = neg?INT_MIN: - INT_MAX;

    while (*text >= '0'&&*text <= '9'){
        int dig = *text - '0';
        if(num<lim/10) return 0;
        num *=10;
        if(num <lim+dig) return 0;
        num -= dig;
        ++text;
    }

    while (inputIsSpace(*text)) ++text;
    if(!neg) num = -num;
    if (*text != '\0'||num<min||num>max) return 0;

    *outValue = num;
    return 1;

}

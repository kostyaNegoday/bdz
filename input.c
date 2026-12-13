#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>


//проверка введенного символа на то является ли он пробелом
int inputIsSpace(int ch){
    return ch == ' ' || ch == '/t'||ch == '\n';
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
            return tooL||hasNul;
        }
        if (byte == '\0') hasNul = 1;
        if (used < cap-1){
            buffer[used++] = (char)byte;
        } else {
            tooL = 1;
        }
    }
    
    buffer[used] = '\0';
    return used = 0?0:2;

}

//проверяет можно ли принять ввод и возвращает прошел ли он
int inputParse(char *text, int min, int max, int *outValue){
    if (text==NULL||outValue==NULL||min>max) return 0;
    while (isspace((char)*text)) ++text;
    if(*text=='\0') return 0;
    
    errno = 0;
    char *end;
    long val = strtol(text,&end,10);
    if(end==text||errno==ERANGE||val<INT_MIN||val>INT_MAX) return 0;
    while (isspace((char)*end)) ++end;
    if(*end!='\0'||val<min||val>max)return 0;

    *outValue = (int)val;
    return 1;
}

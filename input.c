#include "input.h"
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int inputReadline(FILE *stream, char *buffer, int cap) {
    if (stream == NULL || buffer == NULL || cap < 2) {
        fputs("Неверные параметры чтения строки\n", stderr);
        return -2;
    }
    if (fgets(buffer, cap, stream) == NULL) {
        if (feof(stream)) {
            return 0;
        }
        fputs("Ошибка чтения строки\n", stderr);
        return -2;
    }
    char *newline = strchr(buffer, '\n');
    if (newline != NULL) {
        *newline = '\0';
        return 1;
    }
    int ch;
    while ((ch = fgetc(stream)) != '\n' && ch != EOF) {
    }

    if (ch == '\n' || feof(stream)) return 1;
    fputs("Ошибка при дочитывании строки\n", stderr);
    return -2;
}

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

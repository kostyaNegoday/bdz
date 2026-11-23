#include "save.h"
#include "input.h"
#include <ctype.h>
#include <stdio.h>
#include<stdlib.h>
#include <string.h>

int writeNum(FILE *file, int number){
    return fprintf(file, "%d\n", number)>=0;

}

int redNum(FILE *file, int min, int max, int *val){
    char line[128];
    return inputReadline(file, line, (int)sizeof line) == 1 && inputParse(line,min,max,val);

}

int writeCardList(FILE *file, int count, CardNode *head){
    int ok = writeNum(file, count);
    for (CardNode *node = head; ok && node != NULL; node = node->next) {
        ok = writeNum(file, node->card.id);
    }
    return ok;

}

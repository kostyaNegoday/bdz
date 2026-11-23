#ifndef GAME12INPUT
#define GAME12INPUT

#include <stdio.h>

int inputReadline(FILE *stream, char *buffer, int cap);
int inputParse(char *text, int min, int max, int *outValue);




#endif

#ifndef G21INPUT
#define G21INPUT
#include <stdio.h>


int inputIsSpace(int ch);
int inputReadline(FILE *stream, char *buffer, int cap);
int inputParse(char *text, int min, int max, int *outValue);

#endif

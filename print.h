#ifndef PRINT_H
#define PRINT_H

#include "string.h"

void print(String str);
void printNL(String string);
void printNumber(int number);
void printNumberNL(int number);

#define PRINT_VAR(X) do{print((String)STRING_LITERAL(#X)); print((String)STRING_LITERAL(": ")); printNumberNL((int)(X));}while(0)

#endif


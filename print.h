#ifndef PRINT_H
#define PRINT_H

#include "string.h"

void print(String str);
void printNL(String string);
void printNumber(int number);
void printNumberNL(int number);

#define PRINT_LITERAL(X) print((String)STRING_LITERAL(X))

static void printDebug(String str){
#if DEBUG
    print(str);
#endif
}

static void printDebugNumber(int number){
#if DEBUG
    printNumber(number);
#endif
}

static void printDebugNumberNL(int number){
#if DEBUG
    printNumberNL(number);
#endif
}

#define PRINT_VAR(X) do{print((String)STRING_LITERAL(#X)); print((String)STRING_LITERAL(": ")); printNumberNL((int)(X));}while(0)
#define ASSERT(X) do{if(X) {printDebug((String)STRING_LITERAL("assert: ")); printDebug((String)STRING_LITERAL(#X)); printDebug((String)STRING_LITERAL("\n"));}}while(0)

#endif


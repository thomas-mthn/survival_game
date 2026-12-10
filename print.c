#include "print.h"
#include "syscall.h"
#include "memory.h"

void print(String str){
    systemWrite(1,str.data,str.size);
}

void printNL(String string){
    print(string);
    print((String)STRING_LITERAL("\n"));
}

void printNumber(int number){
    String string = stringNumberToString(&g_arena_frame,number);
    print(string);
}

void printNumberNL(int number){
    printNumber(number);
    print(stringMake("\n"));
}

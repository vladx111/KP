#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

typedef struct
{
    int h;
    int m;
    int node;
    int objects;
    int errors;
} Event;


int main()
{
    setlocale(LC_ALL, "RUS");

    return 0;
}
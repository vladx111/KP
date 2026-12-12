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

int checkEvent(Event event);

int main()
{
    setlocale(LC_ALL, "RUS");

    Event event;

    printf("Введите событие:\n");

    scanf("%d:%d %d %d %d", &event.h, &event.m,
        &event.node, &event.objects, &event.errors);

    printf("Время: %02d:%02d\n", event.h, event.m);
    printf("Номер узла: %d\n", event.node);
    printf("Количество объектов: %d\n", event.objects);
    printf("Количество ошибок: %d\n", event.errors);



    return 0;
}
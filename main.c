#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <locale.h>

#define MAX_EVENTS 150

// Все поля одного сообщения относятся к одному узлу и моменту времени.
typedef struct
{
    int h;
    int m;
    int node;
    int objects;
    int errors;
} Event;

int checkEvent(Event event);
int readEvent(char line[], Event *event);
int timeDifference(Event first, Event last);
int shouldArchive(Event buffer[], int count);
int isDuplicate(Event a, Event b);
int filterDuplicates(Event buffer[], Event archive[], int count);
int saveBuffer(FILE *output, Event buffer[], int count);

// Обрабатывает input.txt и формирует archive.txt.
// Код 0 означает успех, код 1 сообщает об ошибке работы с файлами.
int main(void)
{
    setlocale(LC_ALL, "RUS");

    Event event;
    Event buffer[MAX_EVENTS];
    int archiveCount = 0;
    int count = 0;
    int result;
    FILE *input;
    FILE *output;
    char line[100];
    int received = 0;
    int total = 0;
    int written = 0;
    int duplicates = 0;

    input = fopen("input.txt", "r");
    if (input == NULL)
    {
        printf("Ошибка открытия файла\n");
        return 1;
    }

    // Открываем архив после проверки входного файла, чтобы при
    // отсутствии input.txt не стереть прежний результат.
    output = fopen("archive.txt", "w");
    if (output == NULL)
    {
        printf("Ошибка создания архивного файла\n");
        fclose(input);
        return 1;
    }

    while (fgets(line, 100, input) != NULL)
    {
        // Учитываем даже те строки, которые не пройдут проверку.
        received++;
        result = readEvent(line, &event);

        // Проверяем значения, только если прочитаны все пять полей.
        if (result == 5 && checkEvent(event) == 1)
        {
            if (count < MAX_EVENTS)
            {
                buffer[count] = event;
                count++;
                total++;

                // Пороги проверяем до удаления повторов.
                if (shouldArchive(buffer, count) == 1)
                {
                    archiveCount = saveBuffer(output, buffer, count);

                    if (archiveCount == -1)
                    {
                        printf("Ошибка записи в архив\n");
                        fclose(input);
                        fclose(output);
                        return 1;
                    }

                    written = written + archiveCount;

                    // Новое событие начнёт следующий период.
                    count = 0;
                }
            }
            else
            {
                printf("Буфер заполнен\n");
                break;
            }
        }
        else
        {
            printf("Ошибка ввода\n");
        }
    }

    fclose(input);

    // Сохраняем остаток, даже если пороги ещё не достигнуты.
    if (count > 0)
    {
        archiveCount = saveBuffer(output, buffer, count);

        if (archiveCount == -1)
        {
            printf("Ошибка записи в архив\n");
            fclose(output);
            return 1;
        }

        written = written + archiveCount;
    }

    // Ошибка записи может проявиться при закрытии файла.
    if (fclose(output) != 0)
    {
        printf("Ошибка сохранения архива\n");
        return 1;
    }

    // Ошибочные строки не входят в total и не считаются повторами.
    duplicates = total - written;

    printf("Получено сообщений: %d\n", received);
    printf("Записей до фильтрации: %d\n", total);
    printf("Удалено дубликатов: %d\n", duplicates);
    printf("Записано в архив: %d\n", written);

    return 0;
}

// Проверяет время и показатели события event.
// Возвращает 1 для допустимой записи и 0 при первом нарушении.
int checkEvent(Event event)
{
    if (event.h < 0 || event.h > 23)
    {
        return 0;
    }

    if (event.m < 0 || event.m > 59)
    {
        return 0;
    }

    if (event.node < 0)
    {
        return 0;
    }

    if (event.objects < 0)
    {
        return 0;
    }

    if (event.errors < 0)
    {
        return 0;
    }

    return 1;
}

// Разбирает строку line и записывает поля по адресу event.
// Результат 5 означает, что прочитаны все поля. Диапазоны
// значений отдельно проверяет checkEvent.
int readEvent(char line[], Event *event)
{
    int result;

    result = sscanf(line, "%d:%d %d %d %d",
        &event->h, &event->m, &event->node,
        &event->objects, &event->errors);

    return result;
}

// Возвращает интервал в минутах между событиями first и last.
// События идут по времени, интервал меньше суток.
int timeDifference(Event first, Event last)
{
    int time1;
    int time2;
    int difference;

    time1 = first.h * 60 + first.m;
    time2 = last.h * 60 + last.m;

    difference = time2 - time1;

    // Если время уменьшилось, учитываем переход через полночь.
    if (difference < 0)
    {
        difference = difference + 1440;
    }

    return difference;
}

// Проверяет count событий в buffer. Возвращает 1, если
// выполнены хотя бы два условия архивации, иначе 0.
int shouldArchive(Event buffer[], int count)
{
    int conditions = 0;
    int time;
    int percent;

    // У пустого буфера нет первой и последней записей.
    if (count == 0)
    {
        return 0;
    }

    time = timeDifference(buffer[0], buffer[count - 1]);

    percent = count * 100 / MAX_EVENTS;

    if (time >= 30)
    {
        conditions++;
    }

    if (count >= 100)
    {
        conditions++;
    }

    // При вместимости 150 записей порог равен 105 событиям.
    if (percent >= 70)
    {
        conditions++;
    }

    if (conditions >= 2)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

// Возвращает 1 при совпадении узла и числа объектов, иначе 0.
// Время и число ошибок не участвуют в сравнении a и b.
int isDuplicate(Event a, Event b)
{
    if (a.node == b.node && a.objects == b.objects)
    {
        return 1;
    }
    else
    {
        return 0;
    }
}

// Из count событий buffer копирует в archive первые вхождения.
// Возвращает число записей, оставшихся после отбора.
int filterDuplicates(Event buffer[], Event archive[], int count)
{
    int i, j;
    int duplicate;
    int archiveCount = 0;

    for (i = 0; i < count; i++)
    {
        duplicate = 0;

        // Сравниваем только с уже отобранными событиями.
        for (j = 0; j < archiveCount; j++)
        {
            if (isDuplicate(buffer[i], archive[j]) == 1)
            {
                duplicate = 1;
                break;
            }
        }

        if (duplicate == 0)
        {
            archive[archiveCount] = buffer[i];
            archiveCount++;
        }
    }

    return archiveCount;
}

// Сохраняет уникальные события из buffer в файл output.
// Возвращает число записанных событий или -1 при ошибке.
int saveBuffer(FILE *output, Event buffer[], int count)
{
    Event archive[MAX_EVENTS];
    int archiveCount;
    int i;

    archiveCount = filterDuplicates(buffer, archive, count);

    for (i = 0; i < archiveCount; i++)
    {
        if (fprintf(output, "%02d:%02d %02d %d %d\n",
            archive[i].h,
            archive[i].m,
            archive[i].node,
            archive[i].objects,
            archive[i].errors) < 0)
        {
            return -1;
        }
    }

    return archiveCount;
}

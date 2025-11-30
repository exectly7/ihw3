#ifndef HIVE
#define HIVE

#include <semaphore.h>

#define MAX_HONEY 30
#define WAKE_HONEY 15

struct hive {
    int honey;
    int bees;
    int stop;
    int sleep;

    sem_t access;
    sem_t free_space;
    sem_t bear;
};

void bee(struct hive* hive);
void bear(struct hive* hive);

#endif

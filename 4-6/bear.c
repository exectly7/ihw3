#include "hive.h"
#include <stdio.h>
#include <unistd.h>
#include <semaphore.h>

#define SLEEP 3

void bear(struct hive* hive) {
    printf("|BEAR %d| Started\n", getpid());
    while(1) {
        if (hive->stop) {
            printf("|BEAR %d| Stopped\n", getpid());
            return;
        }
        printf("|BEAR %d| Sleeping\n", getpid());
        hive->sleep = 1;
        if (sem_wait(&hive->bear) == -1) {
            perror("sem_wait bear");
            return;
        }
        while(1) {
            if (hive->stop) {
                printf("Bear stopped\n");
                return;
            }
            if (sem_wait(&hive->access) == -1) {
                perror("sem_wait access");
                return;
            }
            hive->sleep = 0;
            if (hive->bees < 3) {
                int taken = hive->honey;
                hive->honey = 0;
                sem_post(&hive->access);
                for (int i = 0; i < taken; ++i) {
                    if (sem_post(&hive->free_space) == -1) {
                        perror("sem_post free_space");
                    }
                }
                printf("|BEAR %d| Got %d honey\n", getpid(), taken);
                sleep(SLEEP);
                break;
            }
            sem_post(&hive->access);
            printf("|BEAR %d| Stung\n", getpid());
            sleep(SLEEP);
        }
    }
}

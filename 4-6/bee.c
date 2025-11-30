#include "hive.h"
#include <stdio.h>
#include <unistd.h>
#include <semaphore.h>
#include <stdlib.h>

#define SLEEP (double)rand() / (double)RAND_MAX * 3

void bee(struct hive* hive) {
    srand(getpid());
    printf("|BEE %d| Started\n", getpid());
    while(!hive->stop) {
        if (sem_wait(&hive->access) == -1) {
            perror("sem_wait access");
            return;
        }
        if (hive->bees != 1) {
            hive->bees--;
            printf("|BEE %d| Leaved hive, now in hive %d\n", getpid(), hive->bees);
            if (sem_post(&hive->access) == -1) {
                perror("sem_post access");
                break;
            }
        } else {
            printf("|BEE %d| Wanted to leave, but it was the last\n", getpid());
            if (sem_post(&hive->access) == -1) {
                perror("sem_post access");
                break;
            }
            sleep(SLEEP);
            continue;
        }
        if (hive->stop) {
            printf("|BEE %d| Stopped\n", getpid());
            return;
        }
        printf("|BEE %d| Collecting honey\n", getpid());
        sleep(SLEEP);
        if (hive->stop) {
            printf("|BEE %d| Stopped\n", getpid());
            break;
        }
        if (sem_wait(&hive->free_space) == -1) {
            perror("sem_wait free_space");
            return;
        }
        if (sem_wait(&hive->access) == -1) {
            perror("sem_wait access");
            return;
        }
        hive->bees++;
        hive->honey++;
        printf("|BEE %d| have returned, honey = %d, bees = %d\n", getpid(), hive->honey, hive->bees);
        if (hive->honey >= WAKE_HONEY && hive->sleep == 1) {
            if (sem_post(&hive->bear) == -1) {
                perror("sem_post bear");
            }
        }
        if (sem_post(&hive->access) == -1) {
            perror("sem_post access");
            break;
        }
        sleep(SLEEP);
    }
}

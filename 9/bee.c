#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <semaphore.h>
#include "hive.h"

#define SLEEP (double)rand() / (double)RAND_MAX * 3
#define SHARED_MEMORY "/hive"

#define SEM_ACCESS "/hive_access"
#define SEM_FREE_SPACE "/hive_free_space"
#define SEM_BEAR "/hive_bear"
#define LOG "/tmp/hive_log"


int main() {
    int fd = shm_open(SHARED_MEMORY, O_RDWR, 0666);
    if (fd == -1) {
        perror("shm_open");
        exit(1);
    }
    void* p = mmap(0, sizeof(struct hive), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
    if (p == MAP_FAILED) {
        perror("mmap");
        close(fd);
        exit(1);
    }
    close(fd);
    struct hive* hive = p;
    bee(hive);
    return 0;
}

void bee(struct hive* hive) {
    int log_fd = open(LOG, O_WRONLY | O_NONBLOCK);
    srand(getpid());
    printf("|BEE %d| Started\n", getpid());
    if (log_fd != -1) {
        dprintf(log_fd, "|BEE %d| Started\n", getpid());
    }
    sem_t* sem_access = sem_open(SEM_ACCESS, 0);
    sem_t* sem_free_space = sem_open(SEM_FREE_SPACE, 0);
    sem_t* sem_bear = sem_open(SEM_BEAR, 0);
    while(!hive->stop) {
        if (sem_wait(sem_access) == -1) {
            perror("sem_wait access");
            return;
        }
        if (hive->bees != 1) {

            hive->bees--;
            printf("|BEE %d| Leaved hive, now in hive %d\n", getpid(), hive->bees);
            if (log_fd != -1) {
                dprintf(log_fd, "|BEE %d| Leaved hive, now in hive %d\n", getpid(), hive->bees);
            }
            if (sem_post(sem_access) == -1) {
                perror("sem_post access");
                break;
            }
        } else {
            printf("|BEE %d| Wanted to leave, but it was the last\n", getpid());
            if (log_fd != -1) {
                dprintf(log_fd, "|BEE %d| Wanted to leave, but it was the last\n", getpid());
            }
            if (sem_post(sem_access) == -1) {
                perror("sem_post access");
                break;
            }
            sleep(SLEEP);
            continue;
        }
        if (hive->stop) {
            printf("|BEE %d| Stopped\n", getpid());
            if (log_fd != -1) {
                dprintf(log_fd, "|BEE %d| Stopped\n", getpid());
            }
            return;
        }
        printf("|BEE %d| Collecting honey\n", getpid());
        if (log_fd != -1) {
            dprintf(log_fd, "|BEE %d| Collecting honey\n", getpid());
        }
        sleep(SLEEP);
        if (hive->stop) {
            printf("|BEE %d| Stopped\n", getpid());
            if (log_fd != -1) {
                dprintf(log_fd, "|BEE %d| Stopped\n", getpid());
            }
            break;
        }
        if (sem_wait(sem_free_space) == -1) {
            perror("sem_weat free_space");
            return;
        }
        if (sem_wait(sem_access) == -1) {
            perror("sem_wait access");
            return;
        }
        hive->bees++;
        hive->honey++;
        printf("|BEE %d| have returned, honey = %d, bees = %d\n", getpid(), hive->honey, hive->bees);
        if (log_fd != -1) {
            dprintf(log_fd, "|BEE %d| have returned, honey = %d, bees = %d\n", getpid(), hive->honey, hive->bees);
        }
        if (hive->honey >= WAKE_HONEY && hive->sleep == 1) {
            if (sem_post(sem_bear) == -1) {
                perror("sem_post bear");
            }
        }
        if (sem_post(sem_access) == -1) {
            perror("sem_post access");
            break;
        }
        sleep(SLEEP);
    }
}

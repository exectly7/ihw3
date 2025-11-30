#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <semaphore.h>
#include "hive.h"

#define SLEEP 3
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
    bear(hive);
    return 0;
}

void bear(struct hive* hive) {
    int log_fd = open(LOG, O_WRONLY | O_NONBLOCK);
    printf("|BEAR %d| Started\n", getpid());
    if (log_fd != -1) {
        dprintf(log_fd, "|BEAR %d| Started\n", getpid());
    }
    sem_t* sem_access = sem_open(SEM_ACCESS, 0);
    sem_t* sem_free_space = sem_open(SEM_FREE_SPACE, 0);
    sem_t* sem_bear = sem_open(SEM_BEAR, 0);
    while(1) {
        if (hive->stop) {
            printf("|BEAR %d| Stopped\n", getpid());
            if (log_fd != -1) {
                dprintf(log_fd, "|BEAR %d| Stopped\n", getpid());
            }
            return;
        }
        printf("|BEAR %d| Sleeping\n", getpid());
        if (log_fd != -1) {
            dprintf(log_fd, "|BEAR %d| Sleeping\n", getpid());
        }
        hive->sleep = 1;
        if (sem_wait(sem_bear) == -1) {
            perror("sem_wait bear");
            return;
        }
        while(1) {
            if (hive->stop) {
                printf("|BEAR %d| Stopped\n", getpid());
                if (log_fd != -1) {
                    dprintf(log_fd, "|BEAR %d| Stopped\n", getpid());
                }
                return;
            }
            if (sem_wait(sem_access) == -1) {
                perror("sem_wait access");
                return;
            }
            hive->sleep = 0;
            if (hive->bees < 3) {
                int taken = hive->honey;
                hive->honey = 0;
                sem_post(sem_access);
                for (int i = 0; i < taken; ++i) {
                    if (sem_post(sem_free_space) == -1) {
                        perror("sem_post free_space");
                    }
                }
                printf("|BEAR %d| Got %d honey\n", getpid(), taken);
                if (log_fd != -1) {
                    dprintf(log_fd, "|BEAR %d| Got %d honey\n", getpid(), taken);
                }
                sleep(SLEEP);
                break;
            }
            sem_post(sem_access);
            printf("|BEAR %d| Stung\n", getpid());
            if (log_fd != -1) {
                dprintf(log_fd, "|BEAR %d| Stung\n", getpid());
            }
            sleep(SLEEP);
        }
    }
}

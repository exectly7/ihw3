#include "hive.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/semaphore.h>
#include <sys/wait.h>

#define MIN_BEES 3
#define SHARED_MEMORY "/hive"
#define SEM_ACCESS "/hive_access"
#define SEM_FREE_SPACE "/hive_free_space"
#define SEM_BEAR "/hive_bear"
#define LOG "/tmp/hive_log"


int log = 0;
struct hive* hive = NULL;
int bees_const = 0;
sem_t* sem_access = NULL;
sem_t* sem_free_space = NULL;
sem_t* sem_bear = NULL;

void finisher() {
	if (hive == NULL) {
		return;
	}
	sem_close(sem_access);
	sem_close(sem_free_space);
	sem_close(sem_bear);

	sem_unlink(SEM_ACCESS);
	sem_unlink(SEM_FREE_SPACE);
	sem_unlink(SEM_BEAR);
	munmap(hive, sizeof(struct hive));
	shm_unlink(SHARED_MEMORY);
}

void handle_sigint(int) {
	if (hive != NULL) {
		hive->stop = 1;
		for (int i = 0; i < bees_const; i++) {
			sem_post(sem_bear);
			sem_post(sem_access);
			sem_post(sem_free_space);
		}
	}
	printf("|HIVE %d| Program finished\n", getpid());
	if (log != -1) {
		dprintf(log, "|HIVE %d| Program finished\n", getpid());
	}
	finisher();
	exit(0);
}

int parse_bees(int argc, char* argv[]) {
	if (argc != 2) {
		printf("Main must the number of bees as a console argument.\n");
		exit(1);
	}
	int bees = atoi(argv[1]);
	if (bees <= MIN_BEES) {
		printf("The number of bees must be greater than %d.\n", MIN_BEES);
		exit(1);
	}
	bees_const = bees;
	return bees;
}

void create_hive(int bees_number) {
	int fd = shm_open(SHARED_MEMORY, O_CREAT | O_RDWR, 0666);
	if (fd == -1) {
		perror("shm_open");
		exit(1);
	}

	if (ftruncate(fd, sizeof(struct hive)) == -1) {
		perror("ftruncate");
		close(fd);
		exit(1);
	}

	void* p = mmap(0, sizeof(struct hive), PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (p == MAP_FAILED) {
		perror("mmap");
		close(fd);
		exit(1);
	}

	close(fd);
	hive = (struct hive*)p;
	hive->honey = 0;
	hive->bees = bees_number;
	hive->stop = 0;
	hive->sleep = 1;

	sem_access = sem_open(SEM_ACCESS, O_CREAT | O_EXCL, 0666, 1);
	sem_free_space = sem_open(SEM_FREE_SPACE,  O_CREAT | O_EXCL, 0666, MAX_HONEY);
	sem_bear = sem_open(SEM_BEAR,   O_CREAT | O_EXCL, 0666, 0);
}


int main(int argc, char* argv[]) {
	int log_fd = open(LOG, O_WRONLY | O_NONBLOCK);
	log = log_fd;
	signal(SIGINT, handle_sigint);
	int bees_number = parse_bees(argc, argv);
	create_hive(bees_number);
	printf("|HIVE %d| Program started with %d\n", getpid(), bees_number);
	if (log_fd != -1) {
		dprintf(log_fd, "|HIVE %d| Program started with %d\n", getpid(), bees_number);
	}
	while (1){}
}

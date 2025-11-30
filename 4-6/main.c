#include "hive.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <sys/wait.h>

#define MIN_BEES 3
#define SHARED_MEMORY "/hive"

struct hive* hive = NULL;

void handle_sigint(int) {
	if (hive != NULL) {
		hive->stop = 1;
		sem_post(&hive->access);
		sem_post(&hive->free_space);
		sem_post(&hive->bear);
	}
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
	if (sem_init(&hive->access, 1, 1) == -1) {
		perror("sem_init access");
		exit(1);
	}
	if (sem_init(&hive->free_space, 1, MAX_HONEY) == -1) {
        perror("sem_init free_space");
        exit(1);
	}
	if (sem_init(&hive->bear, 1, 0) == -1) {
        perror("sem_init bear");
        exit(1);
    }
}

void create_bees(int bees_number) {
	for (int i = 0; i < bees_number; ++i) {
        pid_t pid = fork();
        if (pid < 0) {
            perror("fork bee");
            exit(1);
        }
        if (pid == 0) {
            bee(hive);
            _exit(0);
        }
    }
}

void create_bear() {
    pid_t pid = fork();
	if (pid < 0) {
		perror("fork bear");
		exit(1);
	}
	if (pid == 0) {
		bear(hive);
		_exit(0);
	}
}

void finisher() {
	if (hive == NULL) {
		return;
	}
	sem_destroy(&hive->access);
	sem_destroy(&hive->free_space);
	sem_destroy(&hive->bear);
	munmap(hive, sizeof(struct hive));
	shm_unlink(SHARED_MEMORY);
}

int main(int argc, char* argv[]) {
	signal(SIGINT, handle_sigint);
	int bees_number = parse_bees(argc, argv);
	create_hive(bees_number);
	create_bees(bees_number);
	printf("|MAIN %d| Program started with %d\n", getpid(), bees_number);
	create_bear();
	while (wait(NULL) > 0) {}
	printf("|MAIN %d| Program finished\n", getpid());
	finisher();
	return 0;
}

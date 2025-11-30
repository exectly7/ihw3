#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <errno.h>

#define LOG "/tmp/hive_log"

int main(void) {;
    char buf[256];
    if (mkfifo(LOG, 0666) == -1 && errno != EEXIST) {
        perror("mkfifo");
        return 1;
    }
    printf("|OBSERVER %d| Waiting for writers on %s\n", getpid(), LOG);
    int fd = open(LOG, O_RDONLY);
    if (fd == -1) {
        perror("open fifo");
        return 1;
    }
    printf("|OBSERVER %d| Started\n", getpid());
    while (!stop) {
        ssize_t n = read(fd, buf, sizeof(buf) - 1);
        if (n > 0) {
            buf[n] = '\0';
            printf(buf);
        } else {
            printf("|OBSERVER %d| No more writers, exiting\n", getpid());
            break;
        }
    }
    close(fd);
    printf("|OBSERVER %d| Stopped\n", getpid());
    return 0;
}
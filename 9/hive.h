#ifndef HIVE
#define HIVE

#define MAX_HONEY 30
#define WAKE_HONEY 15

struct hive {
    int honey;
    int bees;
    int stop;
    int sleep;
};

void bee(struct hive* hive);
void bear(struct hive* hive);

#endif

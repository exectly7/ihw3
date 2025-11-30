all:
	gcc hive.c -o hive -pthread
	gcc bear.c -o bear -pthread
	gcc bee.c -o bee -pthread
	gcc observer.c -o observer -pthread

clean:
	rm -f hive bear bee observer

run-hive:
	./hive $(N)

run-bear:
	./bear

run-bee:
	./bee

run-observer:
	./observer

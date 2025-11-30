all:
	gcc hive.c -o hive -pthread
	gcc bear.c -o bear -pthread
	gcc bee.c -o bee -pthread

clean:
	rm -f hive bear bee

run-hive:
	./hive $(N)

run-bear:
	./bear

run-bee:
	./bee

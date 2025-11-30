all:
	gcc main.c bee.c bear.c -o hive -pthread

clean:
	rm -f hive

run: all
	./hive $(bees)
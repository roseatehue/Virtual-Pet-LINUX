# Makefile for linux-app. Owner: Person C
CC      = gcc
CFLAGS  = -Wall -Wextra -pthread
HEADERS = pet.h pet_rules.h serial.h storage.h

all: pet supervisor race_demo

pet: pet.c pet_rules.c storage.c serial.c $(HEADERS)
	$(CC) $(CFLAGS) -o pet pet.c pet_rules.c storage.c serial.c

# Person B's file
supervisor: supervisor.c
	$(CC) $(CFLAGS) -o supervisor supervisor.c

# -O0 on purpose: the optimiser could hide the race
race_demo: ../software-tests/race_demo.c
	$(CC) -Wall -O0 -pthread -o race_demo ../software-tests/race_demo.c

# Runs every automatic test
test:
	bash ../software-tests/run_tests.sh

clean:
	rm -f pet supervisor race_demo *.o

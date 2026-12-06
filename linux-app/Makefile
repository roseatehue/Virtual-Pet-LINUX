# Makefile for linux-app. Owner: Person C
CC     = gcc
CFLAGS = -Wall -Wextra -pthread

# While A and B are not done, use the stubs.
# When storage.c / serial.c are on main, change these two lines.
STORAGE = storage_stub.c
SERIAL  = serial_stub.c

all: pet

pet: pet.c $(STORAGE) $(SERIAL)
	$(CC) $(CFLAGS) -o pet pet.c $(STORAGE) $(SERIAL)

# supervisor is Person B's; uncomment when supervisor.c exists
# supervisor: supervisor.c
# 	$(CC) $(CFLAGS) -o supervisor supervisor.c

# Just checks the headers and stubs compile (works before pet.c is split)
check:
	$(CC) $(CFLAGS) -c $(STORAGE) $(SERIAL)
	@echo "SKELETON OK"
	@rm -f *.o

clean:
	rm -f pet supervisor *.o

CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra -Werror -pedantic -std=c11

all: parity_sim

parity_sim: main.c parity.c parity.h
	$(CC) $(CFLAGS) main.c parity.c -o parity_sim

run: parity_sim
	./parity_sim

clean:
	rm -f parity_sim

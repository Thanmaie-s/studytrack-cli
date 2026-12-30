CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

.PHONY: all test clean
all: studytrack

studytrack: main.c
	$(CC) $(CFLAGS) -o $@ $<

test: studytrack
	sh test.sh

clean:
	rm -f studytrack

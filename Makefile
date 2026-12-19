CFLAGS = -std=gnu11 -O2 -Wall -Wextra -Werror
PROGS = bin/anneau bin/piscine bin/ordonnancement

all: $(PROGS)

bin/%: src/%.c
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $< -pthread

test: all
	bash tests/run_tests.sh

clean:
	rm -rf bin

.PHONY: all test clean

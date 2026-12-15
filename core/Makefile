CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra

test: test_core
	./test_core

test_core: test_core.c wc_core.c wc_core.h
	$(CC) $(CFLAGS) -o $@ test_core.c wc_core.c -lm

clean:
	rm -f test_core

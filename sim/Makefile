CC ?= gcc
CFLAGS ?= -O2 -Wall -Wextra

all: host_sim
	./host_sim

host_sim: host_sim.c ../core/wc_core.c ../core/wc_core.h
	$(CC) $(CFLAGS) -o $@ host_sim.c ../core/wc_core.c -lm

clean:
	rm -f host_sim

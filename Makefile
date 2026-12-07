CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c11

queue_test: examples/queue_test.c skqueue.h
	$(CC) $(CFLAGS) -I. examples/queue_test.c -o queue_test -lpthread

test: queue_test
	./queue_test

clean:
	rm -f queue_test

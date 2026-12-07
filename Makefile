CC ?= cc
CFLAGS ?= -O2 -Wall -Wextra -Werror -std=c11
LDFLAGS ?= -lpthread

.PHONY: test clean

test: queue_test skqueue_tests
	./queue_test
	./skqueue_tests

queue_test: examples/queue_test.c skqueue.h
	$(CC) $(CFLAGS) -I. examples/queue_test.c -o queue_test $(LDFLAGS)

skqueue_tests: tests/skqueue_tests.c skqueue.h
	$(CC) $(CFLAGS) -I. tests/skqueue_tests.c -o skqueue_tests $(LDFLAGS)

clean:
	rm -f queue_test skqueue_tests *.o *.out

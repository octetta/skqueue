#define SKQUEUE_IMPLEMENTATION
#include "skqueue.h"
#include <assert.h>
#include <pthread.h>
#include <stdio.h>

static void *producer(void *arg) {
    skqueue_t *q = (skqueue_t *)arg;
    for (int i = 0; i < 50; i++) {
        skqueue_default_event_t ev = { .kind = 1, .code = (uint32_t)i };
        assert(skqueue_put_event(q, (uint64_t)(100 - i), i % 2, NULL, &ev));
    }
    return NULL;
}

static bool cancel_tag1(const skqueue_item_t *it, void *ud) {
    (void)ud;
    return it->tag == 1;
}

int main(void) {
    skqueue_t q;
    skqueue_init(&q, 256);

    pthread_t t1, t2;
    pthread_create(&t1, NULL, producer, &q);
    pthread_create(&t2, NULL, producer, &q);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    assert(skqueue_size(&q) == 100);
    int cancelled = skqueue_cancel(&q, cancel_tag1, NULL);
    assert(cancelled == 50);

    uint64_t prev_ts = 0;
    int popped = 0;
    skqueue_item_t out;
    while (skqueue_get_filtered(&q, 1000, &out)) {
        assert(out.tag == 0);
        assert(out.timestamp >= prev_ts);
        prev_ts = out.timestamp;
        popped++;
    }
    assert(popped == 50);
    skqueue_free(&q);
    printf("PASS skqueue v%s: MPSC + min-heap + cancel verified\n", SKQUEUE_VERSION);
    return 0;
}

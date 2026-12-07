#define SKQUEUE_IMPLEMENTATION
#include "skqueue.h"

#include <stdint.h>
#include <stdio.h>
#include <string.h>

#ifdef _WIN32

int main(void) {
    printf("skqueue 4-producer stress test skipped on Windows\n");
    return 0;
}

#else

#include <pthread.h>

#define PRODUCER_COUNT 4
#define EVENTS_PER_PRODUCER 400

typedef struct {
    skqueue_t *queue;
    int producer_id;
    int failures;
} producer_ctx_t;

static void *producer_main(void *arg) {
    producer_ctx_t *ctx = (producer_ctx_t *)arg;
    for (int i = 0; i < EVENTS_PER_PRODUCER; i++) {
        skqueue_default_event_t ev;
        memset(&ev, 0, sizeof(ev));
        ev.kind = (uint32_t)ctx->producer_id;
        ev.arg = i;
        uint64_t ts = (uint64_t)(i * PRODUCER_COUNT + ctx->producer_id);
        if (!skqueue_put_event(ctx->queue, ts, ctx->producer_id, NULL, &ev)) {
            ctx->failures++;
        }
    }
    return NULL;
}

int main(void) {
    skqueue_t q;
    skqueue_init(&q, PRODUCER_COUNT * EVENTS_PER_PRODUCER + 64);

    pthread_t threads[PRODUCER_COUNT];
    producer_ctx_t ctxs[PRODUCER_COUNT];
    for (int i = 0; i < PRODUCER_COUNT; i++) {
        ctxs[i].queue = &q;
        ctxs[i].producer_id = i + 1;
        ctxs[i].failures = 0;
        if (pthread_create(&threads[i], NULL, producer_main, &ctxs[i]) != 0) {
            fprintf(stderr, "FAIL: pthread_create\n");
            skqueue_free(&q);
            return 1;
        }
    }
    for (int i = 0; i < PRODUCER_COUNT; i++) {
        pthread_join(threads[i], NULL);
        if (ctxs[i].failures != 0) {
            fprintf(stderr, "FAIL: producer %d had %d enqueue failures\n", i, ctxs[i].failures);
            skqueue_free(&q);
            return 1;
        }
    }

    int count = 0;
    uint64_t prev_ts = 0;
    skqueue_item_t item;
    while (skqueue_get_filtered(&q, UINT64_MAX, &item)) {
        if (count > 0 && item.timestamp < prev_ts) {
            fprintf(stderr, "FAIL: out of order timestamp %llu < %llu\n",
                    (unsigned long long)item.timestamp, (unsigned long long)prev_ts);
            skqueue_free(&q);
            return 1;
        }
        prev_ts = item.timestamp;
        count++;
    }

    int expected = PRODUCER_COUNT * EVENTS_PER_PRODUCER;
    if (count != expected) {
        fprintf(stderr, "FAIL: expected %d items, got %d\n", expected, count);
        skqueue_free(&q);
        return 1;
    }

    skqueue_free(&q);
    printf("PASS skqueue stress: %d concurrent items sorted & drained\n", count);
    return 0;
}

#endif

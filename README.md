# skqueue — v0.1.0

Single-header C11 **lock-free MPSC ring buffer + timestamp min-heap event queue**.

## What This Is

`skqueue.h` is a zero-dependency C11 real-time event queue extracted from [`octetta/sk3`](https://github.com/octetta/sk3):
- **Lock-free multi-producer incoming ring buffer**: Any thread can call `skqueue_put_event()` concurrently using CAS without blocking.
- **Timestamp-ordered min-heap**: `skqueue_get_filtered(q, limit_ts, &out)` drains published items into a min-heap and pops events in chronological order (`timestamp`, then `id` tie-breaker).
- **Non-blocking audio-thread reads**: Uses `trylock` so the audio callback never stalls if an admin thread is inspecting (`skqueue_foreach`) or cancelling (`skqueue_cancel` tombstones / `skqueue_clear` generation bump).
- **Configurable payload**: `#define SKQUEUE_EVENT_TYPE your_struct_t` before `#include "skqueue.h"`.

## Why I'd Use It

- **Audio/sequencer safe**: Multiple UI, MIDI, or network threads can schedule future timestamped events while the audio thread pops due events without blocking.
- **Predicate cancellation**: Cancel pending notes/events by tag or voice via `skqueue_cancel()` without breaking heap invariants.

## Where octetta Uses It

- **[`octetta/sk3`](https://github.com/octetta/sk3)** (`src/vendor/skqueue/`) — Drives `sk3`'s real-time Forth/MIDI/sequencer audio command queue (`SKQUEUE_EVENT_TYPE event_t`).
- **`octetta/ksynth` / `octetta/voder2k`** — Timestamped event scheduling for synth & sequencer threads.

## Quick Example

```c
#define SKQUEUE_IMPLEMENTATION
#include "skqueue.h"
#include <stdio.h>

int main(void) {
    skqueue_t q;
    skqueue_init(&q, 64);
    skqueue_default_event_t ev1 = { .kind = 1, .code = 60 };
    skqueue_default_event_t ev2 = { .kind = 1, .code = 64 };
    skqueue_put_event(&q, 200, 0, NULL, &ev2);
    skqueue_put_event(&q, 100, 0, NULL, &ev1);

    skqueue_item_t out;
    while (skqueue_get_filtered(&q, 250, &out)) {
        printf("ts=%llu code=%u\n", (unsigned long long)out.timestamp, out.event.code);
    }
    skqueue_free(&q);
    return 0;
}
```

## Build & Test

```sh
make test
```

## License

[MIT License](LICENSE)

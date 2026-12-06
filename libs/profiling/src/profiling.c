#include "profiling/profiling.h"
#include "pico/time.h"
static struct stopwatch {
    const char *name;
    uint64_t count, total;
    uint32_t start, maximum;
} watches[PROFILING_CAPACITY];

void profiling_stopwatch_init(uint32_t id, const char *name)
{
    if (PROFILING_ENABLED && id < PROFILING_CAPACITY) watches[id] = (struct stopwatch){.name=name};
}
#if PROFILING_ENABLED
void profiling_start(uint32_t id)
{
    if (PROFILING_ENABLED && id < PROFILING_CAPACITY) watches[id].start = time_us_32();
}
void profiling_stop(uint32_t id)
{
    if (!PROFILING_ENABLED || id >= PROFILING_CAPACITY) return;
    struct stopwatch *watch = &watches[id];
    uint32_t elapsed = time_us_32() - watch->start;
    watch->count++;
    watch->total += elapsed;
    if (elapsed > watch->maximum) watch->maximum = elapsed;
}
#endif
bool profiling_get(uint32_t id, profiling_result_t *result)
{
    if (!PROFILING_ENABLED || id >= PROFILING_CAPACITY || !watches[id].name) return false;
    const struct stopwatch *watch = &watches[id];
    *result = (profiling_result_t){watch->name, watch->count,
        watch->count ? (double)watch->total / watch->count : 0, watch->maximum};
    return true;
}
void profiling_reset(void)
{
    for (unsigned i=0; i<PROFILING_CAPACITY; ++i) {
        watches[i].count = watches[i].total = watches[i].maximum = 0;
    }
}



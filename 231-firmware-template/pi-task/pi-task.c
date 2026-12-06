#include "systime/systime.h"
#include "pi-task.h"
#include "pico/time.h"
#define PI_TERMS_PER_CALL 32
static pi_state_t state;
static uint32_t index, target, elapsed_ms;
static uint64_t start_us;
static double sum;
bool pi_task_start(uint32_t terms)
{
    if (state == PI_RUNNING || !terms) return false;
    index = 0;
    sum = 0;
    target = terms;
    start_us = systime_us();
    state = PI_RUNNING;
    return true;
}
void pi_task_handle(void)
{
    if (state != PI_RUNNING) return;
    for (unsigned i = 0; i < PI_TERMS_PER_CALL && index < target; ++i, ++index)
        sum += (index % 2 ? -1.0 : 1.0) / (2.0 * index + 1.0);
    if (index == target) {
        elapsed_ms = (systime_us() - start_us) / 1000;
        state = PI_READY;
    }
}
pi_state_t pi_task_get_result(double *value, uint32_t *ms)
{
    *value = 4.0 * sum;
    *ms = elapsed_ms;
    return state;
}

#include "telemetry-task.h"
#include "platform.h"
#include "systime/systime.h"
static telemetry_task_callback_t notify;
static telemetry_state_t state;
static uint32_t period;
static uint64_t last_us;
void telemetry_task_init(telemetry_task_callback_t on_record) {
    notify = on_record;
    state = TELEMETRY_STATE_IDLE;
}
bool telemetry_task_start(uint32_t period_ms) {
    if (period_ms < 10) return false;
    period = period_ms;
    last_us = systime_us() - (uint64_t)period * 1000;
    state = TELEMETRY_STATE_RUN;
    return true;
}
void telemetry_task_stop(void) { state = TELEMETRY_STATE_IDLE; }
telemetry_state_t telemetry_task_get_state(void) { return state; }
uint32_t telemetry_task_get_period_ms(void) { return period; }
void telemetry_task_handle(void) {
    if (state != TELEMETRY_STATE_RUN || !systime_period_elapsed(&last_us, (uint64_t)period * 1000)) return;
    telemetry_record_t record = {systime_us(), platform_voltage_read(), platform_temp_read()};
    notify(&record);
}

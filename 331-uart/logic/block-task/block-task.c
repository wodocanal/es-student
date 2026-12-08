#include "block-task.h"
#include "platform.h"
static block_task_callback_t callback;
static uint32_t length;
bool block_task_start(uint32_t count, block_task_callback_t on_block) {
    if (callback || !on_block || !platform_block_start(count)) return false;
    length = count;
    callback = on_block;
    return true;
}
void block_task_handle(void) {
    if (!callback || !platform_block_done()) return;
    block_task_callback_t done = callback;
    callback = 0;
    done(platform_block_samples(), length, platform_block_time_us());
}

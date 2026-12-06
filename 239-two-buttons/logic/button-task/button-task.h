#pragma once
#include <stdbool.h>
#include <stdint.h>
typedef void (*button_callback_t)(void);
void button_task_init(unsigned id, button_callback_t on_press, button_callback_t on_long);
void button_task_handle(unsigned id);
bool button_task_is_pressed(unsigned id);
uint32_t button_task_get_press_count(unsigned id);


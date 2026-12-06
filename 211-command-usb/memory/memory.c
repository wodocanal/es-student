#include "memory.h"
#include "pico/stdlib.h"
#include <stdio.h>
extern char __flash_binary_start;
extern char __flash_binary_end;
extern char __boot2_start__;
extern char __boot2_end__;
extern char __etext;
extern char __data_start__;
extern char __data_end__;
extern char __bss_start__;
extern char __bss_end__;
extern char __HeapLimit;
extern char __StackBottom;
extern char __StackTop;

static unsigned row(const char *name, uintptr_t start, uintptr_t end)
{
    printf("%-10s 0x%08x 0x%08x %8u\n", name, (unsigned)start, (unsigned)end, (unsigned)(end-start));
    return end-start;
}
void mem_info(void)
{
    puts("area       start      end        size");
    row("flash", XIP_BASE, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    row("sram", SRAM_BASE, SRAM_BASE + 264 * 1024);
    row("rom", ROM_BASE, ROM_BASE + 16 * 1024);
    unsigned image = row("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
    unsigned free_flash = row("free", (uintptr_t)&__flash_binary_end, XIP_BASE + PICO_FLASH_SIZE_BYTES);
    unsigned boot = row("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
    unsigned text = row("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
    row("data flash", (uintptr_t)&__etext, (uintptr_t)&__etext + ((uintptr_t)&__data_end__ - (uintptr_t)&__data_start__));
    unsigned data = row("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
    unsigned bss = row("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
    unsigned heap = row("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
    unsigned stack = row("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

    puts("total");
    printf("  flash image %u = boot2 %u + text %u + data %u\n", image, boot, text, data);
    printf("  flash free %u of %u\n", free_flash, PICO_FLASH_SIZE_BYTES);
    printf("  ram used %u = data %u + bss %u\n", data+bss, data, bss);
    printf("  ram free %u for heap and %u for stack\n", heap, stack);
}

#include "command.h"
#include "device.h"
#include <stdlib.h>

int main(void);
uint32_t data_variable = 100;
uint32_t bss_variable;

void fw_info(void)
{
    uint32_t stack_variable = 1946;
    uint32_t *heap_variable = malloc(sizeof(*heap_variable));
    ++data_variable;
    ++bss_variable;
    puts("object          address     value");
    printf("main            0x%08x  0x%04x\n", (unsigned)(uintptr_t)main, *(const uint16_t *)((uintptr_t)main & ~1u));
    printf("fw_info         0x%08x  0x%04x\n", (unsigned)(uintptr_t)fw_info, *(const uint16_t *)((uintptr_t)fw_info & ~1u));
    printf("commands        0x%08x\n", (unsigned)(uintptr_t)commands);
    for (uint i=0; i<command_count; ++i)
        printf("- %-13s 0x%08x\n", commands[i].name, (unsigned)(uintptr_t)commands[i].handler);
    printf("DEVICE_PROJECT  0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_PROJECT, DEVICE_PROJECT);
    printf("DEVICE_BOARD    0x%08x  %s\n", (unsigned)(uintptr_t)DEVICE_BOARD, DEVICE_BOARD);
    printf("data_variable   0x%08x  %u\n", (unsigned)(uintptr_t)&data_variable, data_variable);
    printf("bss_variable    0x%08x  %u\n", (unsigned)(uintptr_t)&bss_variable, bss_variable);
    printf("stack_variable  0x%08x  %u\n", (unsigned)(uintptr_t)&stack_variable, stack_variable);
    if (heap_variable != NULL) {
        *heap_variable = 1951;
        printf("heap_variable   0x%08x  %u\n", (unsigned)(uintptr_t)heap_variable, *heap_variable);
        free(heap_variable);
    }
}

#include "led.h"
#include "hardware/regs/sio.h"
#define VECTOR_TABLE 0x10000100u

void boot_info(void)
{
    const uint32_t *vectors = (const uint32_t *)VECTOR_TABLE;
    uint32_t stack_top = vectors[0], reset_handler = vectors[1];
    const volatile uint32_t *gpio_in = (const volatile uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);
    uint32_t level = (*gpio_in >> led_pin()) & 1u;
    printf("vector table   0x%08x\n  stack top    0x%08x\n  reset        0x%08x\n  reset (even) 0x%08x\n", VECTOR_TABLE, stack_top, reset_handler, reset_handler & ~1u);
    printf("gpio in        0x%08x\n  led bit      %u\n  gpio_get     %u\n", (unsigned)(uintptr_t)gpio_in, level, gpio_get(led_pin()));
}

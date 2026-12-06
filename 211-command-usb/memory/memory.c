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

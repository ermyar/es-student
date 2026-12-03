#include <hardware/regs/sio.h>
#include <stdio.h>
#include <stdint.h>
#include "pico/stdlib.h"
#include "hardware/regs/addressmap.h"
#include <boards/pico.h>
#include "command.h"
#include <stdlib.h>
#include "device.h"
#include "led.h"

#define VECTOR_TABLE 0x10000100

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

static void row_begin_end(const char *name, uintptr_t start, uintptr_t end) {
  printf("%-10s 0x%08x 0x%08x %8u\n", name, (unsigned)start, (unsigned)end, (unsigned)(end - start));
}

static void row_ptr_str(const char *name, char *ptr) {
  printf("%-14s  0x%08x  %s\n", name, (unsigned)ptr, ptr);
}

static void row_ptr_hex_uint32(const char *name, uint32_t *ptr) {
  printf("%-14s  0x%08x  %u\n", name, (unsigned)ptr, *ptr);
}

static void row_ptr_hex_func(const char *name, uintptr_t func_ptr) {
  uint16_t *func_code = (uint16_t *)((uintptr_t)func_ptr & ~1u);
  printf("%-14s  0x%08x  0x%x\n", name, (unsigned)func_ptr, *func_code);
}

static void rows_command(void) {
  printf("%-14s  0x%08x\n", "commands", (unsigned) commands);

  for (int i = 0; i < command_count; ++i) {
    void *handler_code = (void*) (commands[i].handler);
    printf("- %-12s  0x%08x\n", commands[i].name, (unsigned)handler_code);
  }

}

int main(void);

void mem_info() {
  printf("area       start      end        size    \n");
  row_begin_end("flash", XIP_BASE, XIP_BASE+PICO_FLASH_SIZE_BYTES);
  row_begin_end("sram", SRAM_BASE, SRAM_END);
  row_begin_end("rom", ROM_BASE, ROM_BASE + (1<<14));
  row_begin_end("image", (uintptr_t)&__flash_binary_start, (uintptr_t)&__flash_binary_end);
  row_begin_end("free", (uintptr_t)&__flash_binary_end, XIP_BASE+PICO_FLASH_SIZE_BYTES);
  row_begin_end("boot2", (uintptr_t)&__boot2_start__, (uintptr_t)&__boot2_end__);
  row_begin_end("text", (uintptr_t)&__boot2_end__, (uintptr_t)&__etext);
  row_begin_end("data flash", (uintptr_t)&__etext, (uintptr_t)(&__etext) + (uintptr_t)(&__data_end__) - (uintptr_t)(&__data_start__));
  row_begin_end("data ram", (uintptr_t)&__data_start__, (uintptr_t)&__data_end__);
  row_begin_end("bss", (uintptr_t)&__bss_start__, (uintptr_t)&__bss_end__);
  row_begin_end("heap", (uintptr_t)&__bss_end__, (uintptr_t)&__HeapLimit);
  row_begin_end("stack", (uintptr_t)&__StackBottom, (uintptr_t)&__StackTop);

  printf("total\n");
  printf("flash image %8u = boot2 %u + text %u + data %u\n", (unsigned)((uintptr_t)(&__flash_binary_end) - (uintptr_t)(&__flash_binary_start)), (unsigned)((uintptr_t)(&__boot2_end__) - (uintptr_t)(&__boot2_start__)), (unsigned)((uintptr_t)(&__etext) - (uintptr_t)(&__boot2_end__)), (unsigned)((uintptr_t)(&__data_end__) - (uintptr_t)(&__data_start__)));
  printf("flash free  %8u of %u\n", (unsigned)(XIP_BASE+PICO_FLASH_SIZE_BYTES - (uintptr_t)(&__flash_binary_end)), PICO_FLASH_SIZE_BYTES);
  printf("ram used    %8u = data %u + bss %u\n", (unsigned)((uintptr_t)(&__bss_end__) - (uintptr_t)(&__data_start__)), (unsigned)((uintptr_t)(&__data_end__) - (uintptr_t)(&__data_start__)), (unsigned)((uintptr_t)(&__bss_end__) - (uintptr_t)(&__bss_start__)));
  printf("ram free    %8u for heap and %u for stack\n", (unsigned)((uintptr_t)(&__HeapLimit) - (uintptr_t)(&__bss_end__)), (unsigned)((uintptr_t)(&__StackTop) - (uintptr_t)(&__StackBottom)));
}

uint32_t data_variable = 100;
uint32_t bss_variable;

void fw_info() {
  data_variable++;
  bss_variable++;

  uint32_t stack_variable = 1946;
  uint32_t *heap_variable = malloc(sizeof(uint32_t));

  if (heap_variable != NULL)
  {
      *heap_variable = 1951;
  }

  uint16_t *fw_info_code = (uint16_t*) ((uintptr_t)fw_info & ~1u);

  printf("object          address     value\n");
  row_ptr_hex_func("main", (uintptr_t)main);
  row_ptr_hex_func("fw_info", (uintptr_t)fw_info);
  rows_command();
  row_ptr_str("DEVICE_PROJECT", DEVICE_PROJECT);
  row_ptr_str("DEVICE_BOARD", DEVICE_BOARD);
  row_ptr_hex_uint32("data_variable", &data_variable);
  row_ptr_hex_uint32("bss_variable", &bss_variable);
  row_ptr_hex_uint32("stack_variable", &stack_variable);
  row_ptr_hex_uint32("heap_variable", heap_variable);


  free(heap_variable);
}

void boot_info(void) {
  const uint32_t *vectors = (const uint32_t*)VECTOR_TABLE;

  uint32_t stack_top = vectors[0];
  uint32_t reset_handler = vectors[1];

  volatile uint32_t *gpio_in = (uint32_t *)(SIO_BASE + SIO_GPIO_IN_OFFSET);

  uint32_t level = (*gpio_in >> led_pin()) & 1u;

  printf("%-14s 0x%08x\n", "vector table", VECTOR_TABLE);
  printf("%-14s 0x%08x\n", "  stack top", stack_top);
  printf("%-14s 0x%08x\n", "  reset", reset_handler);
  printf("%-14s 0x%08x\n", "  reset (even)", (reset_handler&(~1u)));
  printf("%-14s 0x%08x\n", "gpio in", (unsigned) gpio_in);
  printf("%-14s %x\n", "  led bit", level);
  printf("%-14s %x\n", "  gpio_get", gpio_get(led_pin()));

}

#include "led.h"
#include "log.h"
#include <hardware/regs/addressmap.h>
#include <hardware/regs/sio.h>
#include <hardware/timer.h>
#include <pico/stdio.h>
#include <pico/time.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "device.h"
#include "memory.h"
#include "command.h"
#include "clock.h"
#include "profiling.h"

const uint BLINK_HALF_PERIOD_MS = 500;
// прикидка: за член ряда 4 операции с double, 190 + 110 + 110 = 410 тактов;
// 1 000 000 членов по 410 тактов при 125 МГц — около 3.28 с
const uint CALC_PI_TERMS = 1000000;

uint64_t last_toggle_us = 0;
int line_length = 0;
char line[BUFSIZ];

void blink(void) {
  uint64_t now_us = time_us_64();

  if (now_us >= last_toggle_us + (uint64_t)(BLINK_HALF_PERIOD_MS * 1000)) {
    last_toggle_us = now_us;
    led_toggle();
  }
}

void cmd_info(void) {
  device_info();
}

void cmd_version(void) {
  log_version();
}

void cmd_ping(void) {
  printf("pong\n");
}

void cmd_mem_info(void) {
  mem_info();
}

void cmd_fw_info(void) {
  fw_info();
}

void cmd_dev_info(void) {
  dev_info();
}

void cmd_boot_info(void) {
  boot_info();
}

void cmd_clk_info(void) {
  clk_info();
}

void cmd_uptime(void) {
  uptime();
}

volatile double pi_result;

double calc_pi(int it) {
  double sum = 0.0;
  double sign = 4.0;
  double znam = 1.0;

  for (int i = 0; i < it; ++i) {
    sum += sign / znam;
    znam += 2.0;
    sign = -sign;
  }

  return sum;
}

void cmd_calc_pi(void) {
    uint64_t start_us = time_us_64();
    pi_result = calc_pi(CALC_PI_TERMS);
    uint64_t spent_us = time_us_64() - start_us;

    printf("pi: %.8f\n", pi_result);
    printf("time: %llu ms\n", spent_us / 1000);
}

void cmd_main_time_exec(void) {
  printf("iteration avg %.2f us, max %u us\n", profiling_avg_us(), (unsigned)profiling_max_us());
}

void cmd_main_time_reset(void) {
  profiling_reset_max();
}

void cmd_clk_sys_default(void) {
  clk_sys_default();
}

void cmd_clk_sys_low(void) {
  clk_sys_low();
}

const struct command_t commands[] = {
  {"info", cmd_info},
  {"version", cmd_version},
  {"ping", cmd_ping},
  {"mem_info", cmd_mem_info},
  {"fw_info", cmd_fw_info},
  {"dev_info", cmd_dev_info},
  {"boot_info", cmd_boot_info},
  {"clk_info", cmd_clk_info},
  {"uptime", cmd_uptime},
  {"calc_pi", cmd_calc_pi},
  {"main_time_exec", cmd_main_time_exec},
  {"main_time_reset", cmd_main_time_reset},
  {"clk_sys_low", cmd_clk_sys_low},
  {"clk_sys_default", cmd_clk_sys_default}
};

const uint command_count = sizeof(commands) / sizeof(commands[0]);

void handle_command(const char* cmd) {
  for (size_t i = 0; i < command_count; ++i) {
    if (strcmp(commands[i].name, cmd) == 0) {
      if (commands[i].handler != NULL) {
        commands[i].handler();
        return;
      }
    }
  }

  LOG_ERR("unknown command: %s\n", cmd);
}

void read_line() {
  int command = getchar_timeout_us(0);

  if (command == PICO_ERROR_TIMEOUT) {
    return;
  }

  LOG_DBG("got %c\n", command);
  if (command == '\n' || command == '\r') {
    putchar('\n');
    line[line_length] = '\0';
    handle_command(line);
    line_length = 0;
    return;
  }


  if (line_length + 1 < BUFSIZ) {
    line[line_length] = command;
    line_length++;
    putchar(command);
  }
}

int main() {
  stdio_init_all();

  led_init();
  profiling_init();

  bool previous = false;
  int len = 0;

  while (1) {
    profiling_iteration();

    blink();

    read_line();
  }
}

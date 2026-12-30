#ifndef __MINI_UART_H__
#define __MINI_UART_H__

#include "drivers/gpio.h"
#include "utils/kprintf.h"
#include "drivers/cli.h"
#include "drivers/lcd.h"
#include "utils/utils.h"

void uart_init();
void uart_putc(char c);
char uart_getc();
void uart_puts(const char* str);

#endif
#ifndef TIMER_H
#define TIMER_H
#include <stdint.h>

extern volatile uint8_t g_ticks;

void    timer2_init(void);
uint8_t timer_take_seconds(void);
#endif
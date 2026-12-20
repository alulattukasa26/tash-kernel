#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>

void timer_init(uint32_t frequency);
void timer_handler_main(void);
uint32_t timer_get_ticks(void);
void sleep_ms(uint32_t ms);

#endif

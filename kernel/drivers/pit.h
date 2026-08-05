#ifndef PIT_H
#define PIT_H
#include <stdint.h>
void pit_init(void);
void sleep_poll(uint32_t ms);
#endif

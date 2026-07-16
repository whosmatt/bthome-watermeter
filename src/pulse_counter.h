#ifndef _PULSE_COUNTER_H_
#define _PULSE_COUNTER_H_

#include <cstdint>

// Load and start the ULP program. Call once per cold boot.
void pulse_counter_start(void);

// Drain the edges counted since the last call and return them as pulses.
uint32_t pulse_counter_collect(void);

#endif

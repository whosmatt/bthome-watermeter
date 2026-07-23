#ifndef _BATTERY_H_
#define _BATTERY_H_

#include <cstdint>

// Read the battery voltage in millivolts through the onboard divider.
// Returns 0 if the ADC could not be read.
uint32_t battery_read_mv(void);

#endif

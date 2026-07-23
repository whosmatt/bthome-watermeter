#ifndef _BT_H_
#define _BT_H_

#include <cstdint>

void ble_init(void);
void ble_deinit(void);

// Broadcast the total water volume as a BTHome advertisement, blocking
// for the configured advertising duration. A non-zero battery_mv adds a
// battery voltage measurement.
void ble_advertise_volume(uint64_t milliliters, uint32_t battery_mv);

#endif

#ifndef _BT_H_
#define _BT_H_

#include <cstdint>

void ble_init(void);
void ble_deinit(void);

// Broadcast the total water volume as a BTHome advertisement, blocking
// for the configured advertising duration.
void ble_advertise_volume(uint64_t milliliters);

#endif

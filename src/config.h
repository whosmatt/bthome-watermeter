#ifndef _CONFIG_H_
#define _CONFIG_H_

#include "driver/gpio.h"
#include "hal/adc_types.h"

#include <cstdint>

namespace config
{

    // The YF-B2 sensor goes on GPIO_NUM_4 (must be an RTC IO).
    constexpr gpio_num_t PULSE_GPIO = GPIO_NUM_4;

    // YF-B2 datasheet: F = 11 * Q (Hz, L/min), i.e. 660 pulses per litre.
    // Adjust after calibration.
    constexpr uint32_t PULSES_PER_LITER = 660;
    constexpr uint32_t EDGES_PER_LITER = 2 * PULSES_PER_LITER;

    // 1 ms sampling captures the sensor's maximum output of ~275 Hz.
    constexpr uint32_t ULP_SAMPLE_PERIOD_US = 1000;

    // Extra consistent samples required per edge. 0 suits the hall sensor's
    // clean output; raise for bouncy mechanical contacts.
    constexpr uint32_t ULP_DEBOUNCE_SAMPLES = 0;

    // Interval of the periodic report, regardless of flow. Keeps battery voltage updated.
    constexpr uint64_t REPORT_INTERVAL_US = 15ULL * 60 * 1000 * 1000;

    // Additionally report each time this volume has been counted. 0 disables.
    constexpr uint32_t REPORT_VOLUME_ML = 0;

    // Send a final report this many ms after flow stops. 0 disables.
    // After the final report, ULP arms the immediate report for the next flow start
    constexpr uint32_t FLOW_STOP_MS = 3000;

    // While flow continues, report every this many ms. 0 disables.
    constexpr uint32_t FLOW_PERIOD_MS = 5000;

    // Wake the CPU before the 16 bit ULP edge counter wraps.
    constexpr uint32_t ULP_EDGE_OVERFLOW_GUARD = 60000;

    // BLE advertising duration in milliseconds. 1500 is a safe starting value, decrease if your receiver window and duty cycle allow.
    constexpr uint32_t ADVERTISE_DURATION_MS = 300;

    constexpr const char *DEVICE_NAME = "Watermeter";

    // Battery voltage sensing via the onboard divider (R5, R14) on IO34.
    // Reported only on the periodic wakeup, not on flow triggered ones.
    constexpr bool BATTERY_MONITORING = true;
    constexpr adc_channel_t BATTERY_ADC_CHANNEL = ADC_CHANNEL_6; // IO34 = ADC1_CH6
    // VBAT = measured * NUM / DEN. The divider halves it (1M / 1M).
    constexpr uint32_t BATTERY_DIVIDER_NUM = 2;
    constexpr uint32_t BATTERY_DIVIDER_DEN = 1;
    // Averaged to counter the high impedance of the 1M divider.
    constexpr uint32_t BATTERY_ADC_SAMPLES = 64;

}

#endif

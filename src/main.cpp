#include "battery.h"
#include "bluetooth.h"
#include "config.h"
#include "esp_attr.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "pulse_counter.h"

#include <cinttypes>

static const char *TAG = "main";

// Survives deep sleep, resets to zero on power loss. Home Assistant
// absorbs counter resets via its total_increasing handling.
static RTC_DATA_ATTR uint64_t s_total_pulses = 0;

extern "C" void app_main(void)
{
    esp_sleep_wakeup_cause_t const cause = esp_sleep_get_wakeup_cause();
    if (cause != ESP_SLEEP_WAKEUP_ULP && cause != ESP_SLEEP_WAKEUP_TIMER)
    {
        ESP_LOGI(TAG, "Cold boot");
        pulse_counter_start();
    }

    s_total_pulses += pulse_counter_collect();
    uint64_t const total_ml = s_total_pulses * 1000ULL / config::PULSES_PER_LITER;
    ESP_LOGI(TAG, "Wakeup cause %d, total %" PRIu64 " pulses, %" PRIu64 " ml",
             cause, s_total_pulses, total_ml);

    // Battery is only sampled on the periodic and cold boot wakeups, not on
    // flow triggered ones, to keep those adverts lean.
    bool const periodic = cause != ESP_SLEEP_WAKEUP_ULP;
    uint32_t const battery_mv =
        (config::BATTERY_MONITORING && periodic) ? battery_read_mv() : 0;

    ble_init();
    ble_advertise_volume(total_ml, battery_mv);
    ble_deinit();

    ESP_LOGI(TAG, "Entering deep sleep");
    ESP_ERROR_CHECK(esp_sleep_enable_ulp_wakeup());
    ESP_ERROR_CHECK(esp_sleep_enable_timer_wakeup(config::REPORT_INTERVAL_US));
    esp_deep_sleep_start();
}

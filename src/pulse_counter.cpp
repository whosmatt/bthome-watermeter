#include "pulse_counter.h"

#include "config.h"
#include "driver/rtc_io.h"
#include "esp32/ulp.h"
#include "esp_log.h"
#include "esp_sleep.h"
#include "soc/rtc_cntl_reg.h"
#include "soc/rtc_periph.h"
#include "ulp_main.h"

#include <cassert>

extern const uint8_t ulp_main_bin_start[] asm("_binary_ulp_main_bin_start");
extern const uint8_t ulp_main_bin_end[] asm("_binary_ulp_main_bin_end");

static const char *TAG = "pulse";

static constexpr uint32_t wake_threshold_edges(void)
{
    uint64_t const volume_edges =
        static_cast<uint64_t>(config::REPORT_VOLUME_ML) * config::EDGES_PER_LITER / 1000;
    if (volume_edges > 0 && volume_edges < config::ULP_EDGE_OVERFLOW_GUARD)
    {
        return static_cast<uint32_t>(volume_edges);
    }
    return config::ULP_EDGE_OVERFLOW_GUARD;
}

static constexpr uint32_t ms_to_ticks(uint32_t ms)
{
    return ms * 1000 / config::ULP_SAMPLE_PERIOD_US;
}

void pulse_counter_start(void)
{
    ESP_ERROR_CHECK(ulp_load_binary(0, ulp_main_bin_start,
                                    (ulp_main_bin_end - ulp_main_bin_start) / sizeof(uint32_t)));

    assert(rtc_gpio_is_valid_gpio(config::PULSE_GPIO));

    ulp_debounce_counter = config::ULP_DEBOUNCE_SAMPLES;
    ulp_debounce_max_count = config::ULP_DEBOUNCE_SAMPLES;
    ulp_next_edge = 0;
    ulp_edge_count = 0;
    ulp_io_number = rtc_io_number_get(config::PULSE_GPIO);
    ulp_edge_count_to_wake_up = wake_threshold_edges();

    ulp_idle_ticks = 0;
    ulp_active_ticks = 0;
    ulp_pulse_pending = 0;
    ulp_flow_stop_ticks = ms_to_ticks(config::FLOW_STOP_MS);
    ulp_flow_period_ticks = ms_to_ticks(config::FLOW_PERIOD_MS);

    ESP_ERROR_CHECK(rtc_gpio_init(config::PULSE_GPIO));
    ESP_ERROR_CHECK(rtc_gpio_set_direction(config::PULSE_GPIO, RTC_GPIO_MODE_INPUT_ONLY));
    ESP_ERROR_CHECK(rtc_gpio_pulldown_dis(config::PULSE_GPIO));
    ESP_ERROR_CHECK(rtc_gpio_pullup_en(config::PULSE_GPIO));
    ESP_ERROR_CHECK(rtc_gpio_hold_en(config::PULSE_GPIO));

    // Remove current drain through the pull resistors of the strapping pins.
    ESP_ERROR_CHECK(rtc_gpio_isolate(GPIO_NUM_12));
    ESP_ERROR_CHECK(rtc_gpio_isolate(GPIO_NUM_15));
    esp_deep_sleep_disable_rom_logging();

    ulp_set_wakeup_period(0, config::ULP_SAMPLE_PERIOD_US);
    ESP_ERROR_CHECK(ulp_run(&ulp_entry - RTC_SLOW_MEM));

    ESP_LOGI(TAG, "ULP started: gpio %d, wake threshold %lu edges",
             config::PULSE_GPIO, static_cast<unsigned long>(wake_threshold_edges()));
}

uint32_t pulse_counter_collect(void)
{
    uint32_t const edges = ulp_edge_count & UINT16_MAX;
    // Keep an odd edge for the next collection.
    ulp_edge_count = edges & 1;

    // Clear the pending flag and timers so the next report is timed fresh.
    ulp_idle_ticks = 0;
    ulp_active_ticks = 0;
    ulp_pulse_pending = 0;

    return edges / 2;
}

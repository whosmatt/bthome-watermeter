#include "battery.h"

#include "config.h"
#include "esp_adc/adc_cali.h"
#include "esp_adc/adc_cali_scheme.h"
#include "esp_adc/adc_oneshot.h"
#include "esp_log.h"

static const char *TAG = "battery";

uint32_t battery_read_mv(void)
{
    adc_oneshot_unit_init_cfg_t unit_cfg = {};
    unit_cfg.unit_id = ADC_UNIT_1;

    adc_oneshot_unit_handle_t adc = NULL;
    if (adc_oneshot_new_unit(&unit_cfg, &adc) != ESP_OK)
    {
        ESP_LOGE(TAG, "ADC unit init failed");
        return 0;
    }

    adc_oneshot_chan_cfg_t chan_cfg = {};
    chan_cfg.atten = ADC_ATTEN_DB_11;
    chan_cfg.bitwidth = ADC_BITWIDTH_12;
    adc_oneshot_config_channel(adc, config::BATTERY_ADC_CHANNEL, &chan_cfg);

    adc_cali_line_fitting_config_t cali_cfg = {};
    cali_cfg.unit_id = ADC_UNIT_1;
    cali_cfg.atten = ADC_ATTEN_DB_11;
    cali_cfg.bitwidth = ADC_BITWIDTH_12;
    cali_cfg.default_vref = 1100;

    adc_cali_handle_t cali = NULL;
    bool const calibrated = adc_cali_create_scheme_line_fitting(&cali_cfg, &cali) == ESP_OK;

    uint32_t raw_sum = 0;
    for (uint32_t i = 0; i < config::BATTERY_ADC_SAMPLES; i++)
    {
        int raw = 0;
        if (adc_oneshot_read(adc, config::BATTERY_ADC_CHANNEL, &raw) == ESP_OK)
        {
            raw_sum += raw;
        }
    }
    int const raw_avg = static_cast<int>(raw_sum / config::BATTERY_ADC_SAMPLES);

    int measured_mv = 0;
    if (calibrated)
    {
        adc_cali_raw_to_voltage(cali, raw_avg, &measured_mv);
        adc_cali_delete_scheme_line_fitting(cali);
    }
    else
    {
        // 11 dB attenuation spans roughly 0 to 2500 mV at full scale.
        measured_mv = raw_avg * 2500 / 4095;
    }

    adc_oneshot_del_unit(adc);

    uint32_t const vbat_mv =
        static_cast<uint32_t>(measured_mv) * config::BATTERY_DIVIDER_NUM / config::BATTERY_DIVIDER_DEN;
    ESP_LOGI(TAG, "Battery %lu mV (adc %d mV, raw %d)",
             static_cast<unsigned long>(vbat_mv), measured_mv, raw_avg);
    return vbat_mv;
}

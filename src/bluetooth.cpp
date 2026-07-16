#include "bluetooth.h"

#include "bthome/advertisement.h"
#include "config.h"
#include "esp_bt.h"
#include "esp_bt_main.h"
#include "esp_gap_ble_api.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "nvs_flash.h"

#include <string>

static const char *TAG = "ble";

static RTC_DATA_ATTR uint8_t s_packet_id = 0;

static esp_ble_adv_params_t s_adv_params = {
    .adv_int_min = 0x20,
    .adv_int_max = 0x40,
    .adv_type = ADV_TYPE_NONCONN_IND,
    .own_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .peer_addr = {0},
    .peer_addr_type = BLE_ADDR_TYPE_PUBLIC,
    .channel_map = ADV_CHNL_ALL,
    .adv_filter_policy = ADV_FILTER_ALLOW_SCAN_ANY_CON_ANY,
};

void ble_init(void)
{
    // The BT controller stores its RF calibration in NVS.
    esp_err_t err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        ESP_ERROR_CHECK(nvs_flash_erase());
        err = nvs_flash_init();
    }
    ESP_ERROR_CHECK(err);

    ESP_ERROR_CHECK(esp_bt_controller_mem_release(ESP_BT_MODE_CLASSIC_BT));

    esp_bt_controller_config_t bt_cfg = BT_CONTROLLER_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_bt_controller_init(&bt_cfg));
    ESP_ERROR_CHECK(esp_bt_controller_enable(ESP_BT_MODE_BLE));

    ESP_ERROR_CHECK(esp_bluedroid_init());
    ESP_ERROR_CHECK(esp_bluedroid_enable());
}

void ble_deinit(void)
{
    ESP_ERROR_CHECK(esp_bluedroid_disable());
    ESP_ERROR_CHECK(esp_bluedroid_deinit());
    ESP_ERROR_CHECK(esp_bt_controller_disable());
    ESP_ERROR_CHECK(esp_bt_controller_deinit());
}

void ble_advertise_volume(uint64_t milliliters)
{
    ++s_packet_id;

    bthome::AdvertisementWithId advertisement(std::string(config::DEVICE_NAME), s_packet_id);
    advertisement.addMeasurement(
        bthome::Measurement(bthome::constants::ObjectId::WATER__VOLUME_LITERS, milliliters));

    ESP_LOGI(TAG, "Advertising %lu bytes, packet id %u",
             static_cast<unsigned long>(advertisement.getPayloadSize()), s_packet_id);

    ESP_ERROR_CHECK(esp_ble_gap_config_adv_data_raw(
        const_cast<uint8_t *>(advertisement.getPayload()), advertisement.getPayloadSize()));
    ESP_ERROR_CHECK(esp_ble_gap_start_advertising(&s_adv_params));

    vTaskDelay(pdMS_TO_TICKS(config::ADVERTISE_DURATION_MS));

    ESP_ERROR_CHECK(esp_ble_gap_stop_advertising());
}

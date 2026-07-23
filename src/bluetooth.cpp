#include "bluetooth.h"

#include "bthome/advertisement.h"
#include "config.h"
#include "esp_bt.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include "freertos/task.h"
#include "host/ble_gap.h"
#include "host/ble_hs.h"
#include "nimble/nimble_port.h"
#include "nimble/nimble_port_freertos.h"
#include "nvs_flash.h"

#include <string>

static const char *TAG = "ble";

static RTC_DATA_ATTR uint8_t s_packet_id = 0;

static SemaphoreHandle_t s_host_synced;

static void check(int rc, const char *op)
{
    if (rc != 0)
    {
        ESP_LOGE(TAG, "%s failed: %d", op, rc);
        abort();
    }
}

static void on_host_sync(void)
{
    xSemaphoreGive(s_host_synced);
}

static void host_task(void *)
{
    nimble_port_run();
    nimble_port_freertos_deinit();
}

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

    s_host_synced = xSemaphoreCreateBinary();

    ESP_ERROR_CHECK(nimble_port_init());
    ble_hs_cfg.sync_cb = on_host_sync;
    nimble_port_freertos_init(host_task);

    check(xSemaphoreTake(s_host_synced, pdMS_TO_TICKS(5000)) == pdTRUE ? 0 : -1, "host sync");
}

void ble_deinit(void)
{
    if (nimble_port_stop() == 0)
    {
        ESP_ERROR_CHECK(nimble_port_deinit());
    }
}

void ble_advertise_volume(uint64_t milliliters, uint32_t battery_mv)
{
    ++s_packet_id;

    // BTHome requires object ids in ascending order: packet id (0x00),
    // voltage (0x0C), water (0x4F).
    bthome::AdvertisementWithId advertisement(std::string(config::DEVICE_NAME), s_packet_id);
    if (battery_mv > 0)
    {
        advertisement.addMeasurement(bthome::Measurement(
            bthome::constants::ObjectId::VOLTAGE_PRECISE__ELECTRIC_POTENTIAL_VOLT,
            static_cast<uint64_t>(battery_mv)));
    }
    advertisement.addMeasurement(
        bthome::Measurement(bthome::constants::ObjectId::WATER__VOLUME_LITERS, milliliters));

    ble_gap_adv_params adv_params = {};
    adv_params.conn_mode = BLE_GAP_CONN_MODE_NON;
    adv_params.disc_mode = BLE_GAP_DISC_MODE_GEN;
    adv_params.itvl_min = 0x20;
    adv_params.itvl_max = 0x40;

    ESP_LOGI(TAG, "Advertising %lu bytes, packet id %u",
             static_cast<unsigned long>(advertisement.getPayloadSize()), s_packet_id);

    check(ble_gap_adv_set_data(advertisement.getPayload(), advertisement.getPayloadSize()),
          "adv set data");
    check(ble_gap_adv_start(BLE_OWN_ADDR_PUBLIC, NULL, BLE_HS_FOREVER, &adv_params, NULL, NULL),
          "adv start");

    vTaskDelay(pdMS_TO_TICKS(config::ADVERTISE_DURATION_MS));

    check(ble_gap_adv_stop(), "adv stop");
}

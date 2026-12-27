#include <stdint.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_err.h"
#include "esp_log.h"
#include "nrf24_diag.h"

static const char *TAG = "NRF24_DIAG";

enum
{
    PIN_SCK = 12,
    PIN_MISO = 13,
    PIN_MOSI = 11,
    NRF1_CE = 4,
    NRF1_CSN = 5,
    NRF2_CE = 6,
    NRF2_CSN = 7,
};

typedef struct
{
    int number;
    gpio_num_t ce;
    int csn;
    spi_device_handle_t dev;
} radio_t;

static radio_t radios[] = {
    {.number = 1, .ce = NRF1_CE, .csn = NRF1_CSN},
    {.number = 2, .ce = NRF2_CE, .csn = NRF2_CSN},
};

static int read_register(void *ctx, uint8_t reg, uint8_t *value)
{
    radio_t *radio = ctx;
    spi_transaction_t t = {
        .flags = SPI_TRANS_USE_TXDATA | SPI_TRANS_USE_RXDATA,
        .length = 16,
        .tx_data = {(uint8_t)(reg & 0x1f), 0xff},
    };
    esp_err_t err = spi_device_transmit(radio->dev, &t);
    if (err == ESP_OK)
        *value = t.rx_data[1];
    return err;
}

static void check_radio(radio_t *radio)
{
    if (!radio->dev)
        return;
    nrf24_snapshot_t s = {0};
    int io_error = 0;
    nrf24_diag_result_t result = nrf24_diag_read(read_register, radio, &s, &io_error);
    if (result == NRF24_DIAG_IO_ERROR)
    {
        ESP_LOGE(TAG, "Radio %d: SPI transfer failed: %s", radio->number,
                 esp_err_to_name((esp_err_t)io_error));
        return;
    }

    ESP_LOGI(TAG, "Radio %d CE=%d CSN=%d: STATUS=%02X CONFIG=%02X "
                  "SETUP_AW=%02X RF_CH=%02X RF_SETUP=%02X FIFO_STATUS=%02X",
             radio->number, (int)radio->ce, radio->csn,
             s.status, s.config, s.setup_aw, s.rf_ch, s.rf_setup, s.fifo_status);
    if (result == NRF24_DIAG_OK)
    {
        ESP_LOGI(TAG, "Radio %d: plausible register response (SPI only)", radio->number);
    }
    else
    {
        ESP_LOGW(TAG, "Radio %d: invalid register response; check wiring and power",
                 radio->number);
    }
}

void app_main(void)
{
    /* This application never asserts CE or writes radio registers. */
    gpio_config_t ce_conf = {
        .pin_bit_mask = (1ULL << NRF1_CE) | (1ULL << NRF2_CE),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_ENABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    ESP_ERROR_CHECK(gpio_config(&ce_conf));
    ESP_ERROR_CHECK(gpio_set_level(NRF1_CE, 0));
    ESP_ERROR_CHECK(gpio_set_level(NRF2_CE, 0));

    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_SCK,
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_DISABLED));

    unsigned attached = 0;
    for (unsigned i = 0; i < sizeof(radios) / sizeof(radios[0]); ++i)
    {
        spi_device_interface_config_t cfg = {
            .clock_speed_hz = 4000000,
            .mode = 0,
            .spics_io_num = radios[i].csn,
            .queue_size = 1,
        };
        esp_err_t err = spi_bus_add_device(SPI2_HOST, &cfg, &radios[i].dev);
        if (err != ESP_OK)
        {
            radios[i].dev = NULL;
            ESP_LOGE(TAG, "Radio %d: attach failed: %s", radios[i].number, esp_err_to_name(err));
        }
        else
        {
            ++attached;
        }
    }
    if (!attached)
    {
        ESP_LOGE(TAG, "No SPI devices attached");
        ESP_ERROR_CHECK(spi_bus_free(SPI2_HOST));
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(200));
    ESP_LOGI(TAG, "Dual radio read-only diagnostics; no RF transmission requested");
    for (;;)
    {
        for (unsigned i = 0; i < sizeof(radios) / sizeof(radios[0]); ++i)
        {
            check_radio(&radios[i]);
        }
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

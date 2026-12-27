#include <stdio.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "driver/spi_master.h"
#include "driver/gpio.h"
#include "esp_log.h"

#define TAG "NRF24_TEST"

// Shared ESP32-S3 SPI2 (FSPI) pins
#define PIN_SCK 12
#define PIN_MISO 13
#define PIN_MOSI 11

// Separate CE / CSN pins
#define NRF1_CE 17
#define NRF1_CSN 18

#define NRF2_CE 6
#define NRF2_CSN 7

// nRF24L01+ SPI read register command & common registers
#define R_REGISTER 0x00
#define REG_CONFIG 0x00
#define REG_RF_CH 0x05
#define REG_RF_SETUP 0x06
#define REG_STATUS 0x07

static esp_err_t nrf24_read_reg(spi_device_handle_t dev, uint8_t reg, uint8_t *status, uint8_t *val)
{
    uint8_t tx[2] = {(uint8_t)(R_REGISTER | (reg & 0x1F)), 0xFF};
    uint8_t rx[2] = {0, 0};

    spi_transaction_t t = {
        .length = 16,
        .tx_buffer = tx,
        .rx_buffer = rx,
    };

    esp_err_t ret = spi_device_transmit(dev, &t);
    if (ret == ESP_OK)
    {
        if (status)
            *status = rx[0];
        if (val)
            *val = rx[1];
    }
    return ret;
}

static void check_radio(const char *name, spi_device_handle_t dev)
{
    uint8_t status = 0, config = 0, rf_ch = 0, rf_setup = 0;

    nrf24_read_reg(dev, REG_CONFIG, &status, &config);
    nrf24_read_reg(dev, REG_RF_CH, NULL, &rf_ch);
    nrf24_read_reg(dev, REG_RF_SETUP, NULL, &rf_setup);

    ESP_LOGI(TAG, "[%s] STATUS=0x%02X CONFIG=0x%02X RF_CH=0x%02X RF_SETUP=0x%02X",
             name, status, config, rf_ch, rf_setup);

    if (status == 0x00 || status == 0xFF)
    {
        ESP_LOGE(TAG, "[%s] FAILED - check MISO/MOSI/SCK, CSN, and 3.3V power", name);
    }
    else
    {
        ESP_LOGI(TAG, "[%s] OK - SPI communication working!", name);
    }
}

void app_main(void)
{
    // Hold CE low on both modules during init
    gpio_config_t ce_conf = {
        .pin_bit_mask = (1ULL << NRF1_CE) | (1ULL << NRF2_CE),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE,
    };
    gpio_config(&ce_conf);
    gpio_set_level(NRF1_CE, 0);
    gpio_set_level(NRF2_CE, 0);

    // Initialize shared SPI bus
    spi_bus_config_t buscfg = {
        .sclk_io_num = PIN_SCK,
        .mosi_io_num = PIN_MOSI,
        .miso_io_num = PIN_MISO,
        .quadwp_io_num = -1,
        .quadhd_io_num = -1,
        .max_transfer_sz = 32,
    };
    ESP_ERROR_CHECK(spi_bus_initialize(SPI2_HOST, &buscfg, SPI_DMA_CH_AUTO));

    // Attach Module 1 (CSN = GPIO 5)
    spi_device_interface_config_t dev1cfg = {
        .clock_speed_hz = 4 * 1000 * 1000, // 4 MHz (safe on breadboards)
        .mode = 0,
        .spics_io_num = NRF1_CSN,
        .queue_size = 2,
    };
    spi_device_handle_t nrf1;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev1cfg, &nrf1));

    // Attach Module 2 (CSN = GPIO 7)
    spi_device_interface_config_t dev2cfg = {
        .clock_speed_hz = 4 * 1000 * 1000,
        .mode = 0,
        .spics_io_num = NRF2_CSN,
        .queue_size = 2,
    };
    spi_device_handle_t nrf2;
    ESP_ERROR_CHECK(spi_bus_add_device(SPI2_HOST, &dev2cfg, &nrf2));

    vTaskDelay(pdMS_TO_TICKS(200));

    ESP_LOGI(TAG, "--- Testing nRF24L01+ Modules ---");
    check_radio("Radio 1 (CE=4 CSN=5)", nrf1);
    check_radio("Radio 2 (CE=6 CSN=7)", nrf2);
}
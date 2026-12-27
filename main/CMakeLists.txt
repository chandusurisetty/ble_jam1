idf_component_register(SRCS "ble_jam1.c" "nrf24_diag.c"
                       INCLUDE_DIRS "."
                       PRIV_REQUIRES esp_driver_spi esp_driver_gpio)

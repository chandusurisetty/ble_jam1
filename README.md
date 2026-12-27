# ESP32-S3 dual nRF24L01+ diagnostics

An ESP-IDF application for read-only SPI health checks on two external nRF24L01+ modules. Both CE lines remain low; no radio-register writes or RF transmit modes are implemented. The ESP32-S3's native Bluetooth LE radio is separate from these modules; this application does not implement BLE scanning or Bluetooth packet capture.

## Wiring

| Signal | ESP32-S3 |
|---|---:|
| SCK (shared) | 12 |
| MOSI (shared) | 11 |
| MISO (shared) | 13 |
| Radio 1 CE / CSN | 17 / 18 |
| Radio 2 CE / CSN | 6 / 7 |
| VCC (both) | 3.3 V |
| GND (both) | GND |

Radio 1 uses 17/18 as defined in the original source on main, not 4/5 as stated by its outdated comments. Verify the physical wiring before flashing. Use stable 3.3 V power, local decoupling and common ground. For a defined CE state during ESP32 reset, use external pull-down resistors.

## Build and monitor

The tracked sdkconfig identifies ESP-IDF 6.2.0 and ESP32-S3; use your matching ESP-IDF environment. Example (adapt the serial port):

```sh
idf.py -B build-diagnostics build
idf.py -B build-diagnostics -p /dev/ttyACM0 flash monitor
```

The fresh build directory avoids stale absolute paths in the previously tracked build directory. UART0 is configured as the primary console at 115200 baud; USB Serial/JTAG is the secondary console. Use the serial interface that matches your board and connection.

The firmware reports register snapshots every five seconds, distinguishing SPI transfer errors from implausible register responses. A successful snapshot is not proof of RF performance, device identity, or independent physical chip select wiring.

## Host tests

```sh
gcc -std=c11 -Wall -Wextra -Werror -Imain main/nrf24_diag.c tests/test_nrf24_diag.c -o /tmp/test_nrf24_diag
/tmp/test_nrf24_diag
```

Tests cover plausible reset values, all-zero and all-one reads, reserved bits, invalid address width, transfer errors at every read position, and invalid arguments.

## Hardware acceptance checklist

- Confirm both CE/CSN pairs match the table; check power and common ground.
- Verify each radio reports a plausible snapshot.
- Power down, unplug one module, then power up; verify that module is flagged and the other remains plausible. Repeat for the other module. Floating MISO may need board-level diagnosis.
- Observe CE with a logic analyzer: both must remain low throughout monitoring.
- Confirm expected SPI mode, chip selects and no errors during a five-minute run.

## References

- Nordic Semiconductor nRF24L01+ Product Specification, register map.
- ESP-IDF SPI Master driver documentation.

Generated files already tracked in Git are left intact; .gitignore prevents newly generated files from being accidentally added, but does not untrack existing files.

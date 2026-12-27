#ifndef NRF24_DIAG_H
#define NRF24_DIAG_H

#include <stdint.h>

typedef struct {
    uint8_t status, config, setup_aw, rf_ch, rf_setup, fifo_status;
} nrf24_snapshot_t;

typedef enum {
    NRF24_DIAG_OK = 0,
    NRF24_DIAG_INVALID_RESPONSE,
    NRF24_DIAG_IO_ERROR
} nrf24_diag_result_t;

/* The reader returns zero on success; it must not modify radio registers. */
typedef int (*nrf24_read_fn)(void *ctx, uint8_t reg, uint8_t *value);

nrf24_diag_result_t nrf24_diag_read(nrf24_read_fn read, void *ctx,
                                   nrf24_snapshot_t *snapshot, int *io_error);
#endif

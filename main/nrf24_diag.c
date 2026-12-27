#include "nrf24_diag.h"
#include <stddef.h>

nrf24_diag_result_t nrf24_diag_read(nrf24_read_fn read, void *ctx,
                                   nrf24_snapshot_t *snapshot, int *io_error)
{
    if (io_error) *io_error = 0;
    if (!read || !snapshot) return NRF24_DIAG_INVALID_RESPONSE;

    /* Publish a snapshot only once every transfer has succeeded. */
    nrf24_snapshot_t s = {0};
    struct { uint8_t reg; uint8_t *value; } fields[] = {
        {0x07, &s.status}, {0x00, &s.config}, {0x03, &s.setup_aw},
        {0x05, &s.rf_ch}, {0x06, &s.rf_setup}, {0x17, &s.fifo_status},
    };
    for (size_t i = 0; i < sizeof(fields) / sizeof(fields[0]); ++i) {
        int err = read(ctx, fields[i].reg, fields[i].value);
        if (err) {
            if (io_error) *io_error = err;
            return NRF24_DIAG_IO_ERROR;
        }
    }
    *snapshot = s;

    /* Plausibility checks, not proof of RF operation or chip identity. */
    if ((s.status & 0x80) || (s.config & 0x80) ||
        s.setup_aw < 1 || s.setup_aw > 3 ||
        (s.rf_ch & 0x80) || (s.rf_setup & 0x40) ||
        (s.fifo_status & 0x8c)) {
        return NRF24_DIAG_INVALID_RESPONSE;
    }
    return NRF24_DIAG_OK;
}

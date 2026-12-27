#include "nrf24_diag.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

typedef struct {
    uint8_t regs[32];
    int fail_at;
    int calls;
} mock_t;

static int read_mock(void *ctx, uint8_t reg, uint8_t *value)
{
    mock_t *m = ctx;
    ++m->calls;
    if (m->calls == m->fail_at) return -42;
    *value = m->regs[reg];
    return 0;
}

static mock_t valid_mock(void)
{
    mock_t m = {0};
    m.regs[0x07] = 0x0e;
    m.regs[0x00] = 0x08;
    m.regs[0x03] = 0x03;
    m.regs[0x05] = 0x02;
    m.regs[0x06] = 0x0f;
    m.regs[0x17] = 0x11;
    return m;
}

int main(void)
{
    nrf24_snapshot_t s = {0};
    int err = 0;
    mock_t m = valid_mock();
    assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_OK);
    assert(m.calls == 6 && err == 0 && s.status == 0x0e && s.setup_aw == 3);

    m = valid_mock();
    m.regs[0x07] = 0; /* STATUS zero alone is not sufficient to reject a chip. */
    assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_OK);

    memset(&m, 0, sizeof(m));
    assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_INVALID_RESPONSE);
    memset(m.regs, 0xff, sizeof(m.regs));
    assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_INVALID_RESPONSE);

    const uint8_t regs[] = {0x07, 0x00, 0x03, 0x05, 0x06, 0x17};
    const uint8_t bad[] = {0x80, 0x80, 0x04, 0x80, 0x40, 0x08};
    for (unsigned i = 0; i < sizeof(regs); ++i) {
        m = valid_mock();
        m.regs[regs[i]] = bad[i];
        assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_INVALID_RESPONSE);
    }

    for (int i = 1; i <= 6; ++i) {
        m = valid_mock();
        m.fail_at = i;
        s.status = 0xa5;
        assert(nrf24_diag_read(read_mock, &m, &s, &err) == NRF24_DIAG_IO_ERROR);
        assert(err == -42 && m.calls == i && s.status == 0xa5);
    }
    assert(nrf24_diag_read(NULL, &m, &s, &err) == NRF24_DIAG_INVALID_RESPONSE);
    assert(nrf24_diag_read(read_mock, &m, NULL, &err) == NRF24_DIAG_INVALID_RESPONSE);

    puts("All nRF24 diagnostic tests passed.");
    return 0;
}

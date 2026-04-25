/**
 * @file hal.c
 * @brief HAL implementation - simulates hardware peripherals in software
 *
 * GPIO registers are modeled as volatile uint32_t bitmasks.
 * ADC returns synthetic sensor values with realistic noise.
 * Timer tracks a monotonic tick counter for scheduling.
 */
#include "hal.h"
#include <stdlib.h>
#include <string.h>
#include <time.h>

/* ---- Simulated peripheral registers ---- */
static volatile uint32_t gpio_regs[4]               = {0};
static volatile uint32_t uart_config                 = 0;
static volatile uint32_t sim_tick                    = 0;
static volatile uint32_t wdt_timeout                 = 0;
static volatile uint32_t wdt_last_feed               = 0;
static volatile bool     wdt_enabled                 = false;

/* ================================================================
 *  GPIO - Simulated direction / output / input registers
 * ================================================================ */

hal_status_t hal_gpio_init(void) {
    memset((void *)gpio_regs, 0, sizeof(gpio_regs));
    return HAL_OK;
}

hal_status_t hal_gpio_set_direction(uint8_t pin, bool output) {
    if (pin >= GPIO_PIN_MAX) return HAL_ERROR;
    if (output)
        gpio_regs[GPIO_REG_DIR] |=  (1U << pin);
    else
        gpio_regs[GPIO_REG_DIR] &= ~(1U << pin);
    return HAL_OK;
}

hal_status_t hal_gpio_write(uint8_t pin, bool state) {
    if (pin >= GPIO_PIN_MAX) return HAL_ERROR;
    if (!(gpio_regs[GPIO_REG_DIR] & (1U << pin))) return HAL_ERROR;
    if (state)
        gpio_regs[GPIO_REG_OUT] |=  (1U << pin);
    else
        gpio_regs[GPIO_REG_OUT] &= ~(1U << pin);
    return HAL_OK;
}

bool hal_gpio_read(uint8_t pin) {
    if (pin >= GPIO_PIN_MAX) return false;
    if (!(gpio_regs[GPIO_REG_DIR] & (1U << pin))) {
        return (rand() % 100) < 5;         /* simulate noisy input */
    }
    return (gpio_regs[GPIO_REG_OUT] & (1U << pin)) != 0;
}

/* ================================================================
 *  ADC - Synthetic sensor readings with noise and drift
 * ================================================================ */

hal_status_t hal_adc_init(void) {
    srand((unsigned int)time(NULL));
    return HAL_OK;
}

uint16_t hal_adc_read(uint8_t channel) {
    if (channel >= ADC_CHANNEL_MAX) return 0;

    int16_t noise = (int16_t)((rand() % 201) - 100);
    int32_t value;

    switch (channel) {
        case ADC_CHANNEL_TEMP:
            /* Baseline ~3000, sawtooth drift crosses threshold periodically */
            value = 2900 + (int32_t)(sim_tick % 600) - 100 + noise;
            break;
        case ADC_CHANNEL_HUMIDITY:
            value = 2500 + (int32_t)(sim_tick % 300) - 150 + noise;
            break;
        case ADC_CHANNEL_VOLTAGE:
            value = 3300 + noise / 10;
            break;
        default:
            value = 0;
            break;
    }

    if (value < 0)             value = 0;
    if (value > ADC_MAX_VALUE) value = ADC_MAX_VALUE;
    return (uint16_t)value;
}

/* ================================================================
 *  UART - Stub transmit / receive (data goes to protocol layer)
 * ================================================================ */

hal_status_t hal_uart_init(uint8_t baud_config) {
    uart_config = baud_config;
    return HAL_OK;
}

hal_status_t hal_uart_send_byte(uint8_t byte) {
    (void)byte;
    return HAL_OK;
}

hal_status_t hal_uart_send(const uint8_t *data, uint16_t len) {
    if (!data || len == 0) return HAL_ERROR;
    for (uint16_t i = 0; i < len; i++)
        hal_uart_send_byte(data[i]);
    return HAL_OK;
}

int16_t hal_uart_recv_byte(void) {
    return -1;  /* no incoming data in this simulation */
}

/* ================================================================
 *  Timer - Monotonic millisecond tick counter
 * ================================================================ */

hal_status_t hal_timer_init(void) {
    sim_tick = 0;
    return HAL_OK;
}

uint32_t hal_timer_get_tick_ms(void) {
    return sim_tick;
}

void hal_timer_delay_ms(uint32_t ms) {
    sim_tick += ms;
}

void hal_timer_tick(uint32_t ms) {
    sim_tick += ms;
}

/* ================================================================
 *  Watchdog - Software watchdog that tracks feed interval
 * ================================================================ */

hal_status_t hal_wdt_init(uint32_t timeout_ticks) {
    wdt_timeout   = timeout_ticks;
    wdt_last_feed = sim_tick;
    wdt_enabled   = true;
    return HAL_OK;
}

hal_status_t hal_wdt_feed(void) {
    if (!wdt_enabled) return HAL_ERROR;
    wdt_last_feed = sim_tick;
    return HAL_OK;
}

bool hal_wdt_has_expired(void) {
    if (!wdt_enabled) return false;
    return (sim_tick - wdt_last_feed) > wdt_timeout;
}

uint32_t hal_wdt_get_remaining(void) {
    if (!wdt_enabled) return 0;
    uint32_t elapsed = sim_tick - wdt_last_feed;
    return (elapsed >= wdt_timeout) ? 0 : (wdt_timeout - elapsed);
}

/**
 * @file hal.h
 * @brief Hardware Abstraction Layer for simulated embedded platform
 *
 * Abstracts GPIO, ADC, UART, Timer, and Watchdog peripherals.
 * In this simulation, peripheral registers are modeled as volatile
 * memory-mapped arrays, mimicking real hardware behavior.
 */
#ifndef HAL_H
#define HAL_H

#include <stdint.h>
#include <stdbool.h>

/* ---- Simulated register base addresses ---- */
#define GPIO_BASE_ADDR  0x40000000UL
#define ADC_BASE_ADDR   0x40001000UL
#define UART_BASE_ADDR  0x40002000UL
#define TIM_BASE_ADDR   0x40003000UL
#define WDT_BASE_ADDR   0x40004000UL

/* ---- GPIO definitions ---- */
#define GPIO_PIN_LED_STATUS   0
#define GPIO_PIN_LED_ALERT    1
#define GPIO_PIN_BUTTON       2
#define GPIO_PIN_MAX          8

/* GPIO register offsets */
#define GPIO_REG_DIR    0   /* Direction: 0=input, 1=output */
#define GPIO_REG_OUT    1   /* Output data register */
#define GPIO_REG_IN     2   /* Input data register  */

/* ---- ADC definitions ---- */
#define ADC_CHANNEL_TEMP      0
#define ADC_CHANNEL_HUMIDITY  1
#define ADC_CHANNEL_VOLTAGE   2
#define ADC_CHANNEL_MAX       4
#define ADC_RESOLUTION_BITS   12
#define ADC_MAX_VALUE         ((1 << ADC_RESOLUTION_BITS) - 1)

/* ---- UART definitions ---- */
#define UART_BAUD_9600    0
#define UART_BAUD_115200  1

/* ---- Watchdog definitions ---- */
#define WDT_TIMEOUT_TICKS  500

/* ---- HAL return codes ---- */
typedef enum {
    HAL_OK = 0,
    HAL_ERROR,
    HAL_BUSY,
    HAL_TIMEOUT
} hal_status_t;

/* ---- GPIO ---- */
hal_status_t hal_gpio_init(void);
hal_status_t hal_gpio_set_direction(uint8_t pin, bool output);
hal_status_t hal_gpio_write(uint8_t pin, bool state);
bool         hal_gpio_read(uint8_t pin);

/* ---- ADC ---- */
hal_status_t hal_adc_init(void);
uint16_t     hal_adc_read(uint8_t channel);

/* ---- UART ---- */
hal_status_t hal_uart_init(uint8_t baud_config);
hal_status_t hal_uart_send_byte(uint8_t byte);
hal_status_t hal_uart_send(const uint8_t *data, uint16_t len);
int16_t      hal_uart_recv_byte(void);

/* ---- Timer ---- */
hal_status_t hal_timer_init(void);
uint32_t     hal_timer_get_tick_ms(void);
void         hal_timer_delay_ms(uint32_t ms);
void         hal_timer_tick(uint32_t ms);   /* advance simulation clock */

/* ---- Watchdog ---- */
hal_status_t hal_wdt_init(uint32_t timeout_ticks);
hal_status_t hal_wdt_feed(void);
bool         hal_wdt_has_expired(void);
uint32_t     hal_wdt_get_remaining(void);

#endif /* HAL_H */

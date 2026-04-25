/**
 * @file app.c
 * @brief Application layer - wires together all firmware components
 *
 * Defines the system state machine, sensor pipeline, protocol
 * transmission, and watchdog servicing tasks.
 */
#include "app.h"
#include "hal.h"
#include "ring_buffer.h"
#include "state_machine.h"
#include "protocol.h"
#include "crc8.h"
#include "log.h"
#include <string.h>
#include <stdio.h>

#define TAG "APP"

/* ---- Static data ---- */
static app_context_t app_ctx;

/* Sensor ring buffer */
#define SENSOR_BUF_SLOTS  32
static sensor_reading_t sensor_storage[SENSOR_BUF_SLOTS];
static ring_buffer_t    sensor_rb;

/* Protocol */
static proto_parser_t proto_parser;

/* State machine */
static state_machine_t sys_sm;

/* ================================================================
 *  State callbacks
 * ================================================================ */

static void on_enter_init(void *ctx) {
    (void)ctx;
    LOG_I(TAG, ">> State: INIT");
}
static void on_enter_idle(void *ctx) {
    (void)ctx;
    LOG_I(TAG, ">> State: IDLE");
}
static void on_enter_monitoring(void *ctx) {
    (void)ctx;
    LOG_I(TAG, ">> State: MONITORING - sensors active");
    hal_gpio_write(GPIO_PIN_LED_STATUS, true);
}
static void on_enter_alert(void *ctx) {
    app_context_t *a = (app_context_t *)ctx;
    a->alert_count++;
    LOG_W(TAG, ">> State: ALERT  (total alerts: %u)", a->alert_count);
    hal_gpio_write(GPIO_PIN_LED_ALERT, true);
}
static void on_exit_alert(void *ctx) {
    (void)ctx;
    hal_gpio_write(GPIO_PIN_LED_ALERT, false);
    LOG_I(TAG, "   Alert cleared");
}
static void on_enter_fault(void *ctx) {
    (void)ctx;
    LOG_E(TAG, ">> State: FAULT");
}

static bool guard_threshold(void *ctx) {
    return ((app_context_t *)ctx)->threshold_exceeded;
}
static bool guard_clear(void *ctx) {
    return !((app_context_t *)ctx)->threshold_exceeded;
}

/* ---- State / transition tables ---- */

static const sm_state_def_t sys_states[] = {
    [SYS_STATE_INIT]       = { on_enter_init,       NULL,           "INIT"       },
    [SYS_STATE_IDLE]       = { on_enter_idle,        NULL,           "IDLE"       },
    [SYS_STATE_MONITORING] = { on_enter_monitoring,  NULL,           "MONITORING" },
    [SYS_STATE_ALERT]      = { on_enter_alert,       on_exit_alert,  "ALERT"      },
    [SYS_STATE_FAULT]      = { on_enter_fault,       NULL,           "FAULT"      },
};

static const sm_transition_t sys_transitions[] = {
    /* from                 event                to                   guard              action */
    { SYS_STATE_INIT,       SYS_EVT_INIT_DONE,  SYS_STATE_IDLE,       NULL,              NULL },
    { SYS_STATE_IDLE,       SYS_EVT_START,       SYS_STATE_MONITORING, NULL,              NULL },
    { SYS_STATE_MONITORING, SYS_EVT_THRESHOLD,   SYS_STATE_ALERT,      guard_threshold,   NULL },
    { SYS_STATE_ALERT,      SYS_EVT_CLEAR,       SYS_STATE_MONITORING, guard_clear,       NULL },
    { SYS_STATE_ALERT,      SYS_EVT_FAULT,       SYS_STATE_FAULT,      NULL,              NULL },
    { SYS_STATE_MONITORING, SYS_EVT_FAULT,       SYS_STATE_FAULT,      NULL,              NULL },
    { SYS_STATE_FAULT,      SYS_EVT_RESET,       SYS_STATE_INIT,       NULL,              NULL },
};

/* ================================================================
 *  app_init
 * ================================================================ */

void app_init(void) {
    memset(&app_ctx, 0, sizeof(app_ctx));

    rb_init(&sensor_rb, sensor_storage,
            sizeof(sensor_reading_t), SENSOR_BUF_SLOTS);

    proto_parser_init(&proto_parser);

    sm_init(&sys_sm,
            sys_states,       sizeof(sys_states)       / sizeof(sys_states[0]),
            sys_transitions,  sizeof(sys_transitions)  / sizeof(sys_transitions[0]),
            SYS_STATE_INIT, &app_ctx);

    /* INIT -> IDLE -> MONITORING */
    sm_process_event(&sys_sm, SYS_EVT_INIT_DONE);
    sm_process_event(&sys_sm, SYS_EVT_START);

    LOG_I(TAG, "App ready  |  sensor buffer slots: %u",
          (unsigned)rb_free_space(&sensor_rb));
}

/* ================================================================
 *  Tasks (registered with scheduler in main.c)
 * ================================================================ */

void task_sensor_read(void *ctx) {
    (void)ctx;

    sensor_reading_t r;
    r.temperature  = hal_adc_read(ADC_CHANNEL_TEMP);
    r.humidity     = hal_adc_read(ADC_CHANNEL_HUMIDITY);
    r.timestamp_ms = hal_timer_get_tick_ms();

    if (!rb_push(&sensor_rb, &r)) {
        sensor_reading_t discard;
        rb_pop(&sensor_rb, &discard);
        rb_push(&sensor_rb, &r);
        LOG_W(TAG, "Sensor buffer full - oldest discarded");
    }

    app_ctx.last_temp     = r.temperature;
    app_ctx.last_humidity = r.humidity;
    app_ctx.readings_count++;
}

void task_monitor(void *ctx) {
    (void)ctx;

    sm_state_t cur = sm_get_state(&sys_sm);

    app_ctx.threshold_exceeded =
        (app_ctx.last_temp > TEMP_THRESHOLD_HIGH) ||
        (app_ctx.last_humidity > HUMIDITY_THRESHOLD);

    if (cur == SYS_STATE_MONITORING && app_ctx.threshold_exceeded)
        sm_process_event(&sys_sm, SYS_EVT_THRESHOLD);
    else if (cur == SYS_STATE_ALERT && !app_ctx.threshold_exceeded)
        sm_process_event(&sys_sm, SYS_EVT_CLEAR);

    /* Periodic status line */
    if (app_ctx.readings_count > 0 && app_ctx.readings_count % 10 == 0) {
        LOG_D(TAG, "temp=%u  hum=%u  buf=%u/%u  state=%s",
              app_ctx.last_temp, app_ctx.last_humidity,
              (unsigned)rb_count(&sensor_rb), SENSOR_BUF_SLOTS,
              sm_get_state_name(&sys_sm));
    }
}

void task_comm(void *ctx) {
    (void)ctx;

    sensor_reading_t r;
    if (!rb_pop(&sensor_rb, &r))
        return;

    /* Serialize sensor data: temp(2) + humidity(2) + timestamp(4) = 8 bytes */
    uint8_t payload[8];
    payload[0] = (uint8_t)(r.temperature  >> 8);
    payload[1] = (uint8_t)(r.temperature  & 0xFF);
    payload[2] = (uint8_t)(r.humidity     >> 8);
    payload[3] = (uint8_t)(r.humidity     & 0xFF);
    payload[4] = (uint8_t)(r.timestamp_ms >> 24);
    payload[5] = (uint8_t)(r.timestamp_ms >> 16);
    payload[6] = (uint8_t)(r.timestamp_ms >>  8);
    payload[7] = (uint8_t)(r.timestamp_ms & 0xFF);

    uint8_t  frame[PROTO_MAX_FRAME];
    uint16_t flen = proto_build_frame(CMD_SENSOR_DATA, payload, 8,
                                      frame, sizeof(frame));
    if (flen == 0) return;

    hal_uart_send(frame, flen);

    /* ---- Loopback self-test: parse the frame we just built ---- */
    proto_parser_t lp;
    proto_parser_init(&lp);
    bool parsed = false;
    for (uint16_t i = 0; i < flen; i++) {
        if (proto_parser_feed(&lp, frame[i])) { parsed = true; break; }
    }

    if (parsed) {
        proto_frame_t rx;
        proto_parser_get_frame(&lp, &rx);
        uint16_t rx_temp = (uint16_t)((rx.payload[0] << 8) | rx.payload[1]);
        if (rx_temp != r.temperature)
            LOG_E(TAG, "Loopback FAIL: sent %u got %u", r.temperature, rx_temp);
    } else {
        LOG_E(TAG, "Loopback parse failed!");
    }

    /* Periodic status frame */
    if (app_ctx.readings_count % 20 == 0) {
        uint8_t sp[4];
        sp[0] = sm_get_state(&sys_sm);
        sp[1] = (uint8_t)(app_ctx.alert_count & 0xFF);
        sp[2] = (uint8_t)(rb_count(&sensor_rb) & 0xFF);
        sp[3] = hal_wdt_get_remaining() > 0 ? 1 : 0;

        uint8_t sf[PROTO_MAX_FRAME];
        uint16_t slen = proto_build_frame(CMD_SYSTEM_STATUS, sp, 4,
                                          sf, sizeof(sf));
        if (slen > 0) {
            hal_uart_send(sf, slen);
            LOG_I(TAG, "TX status  state=%s  alerts=%u  wdt=%s",
                  sm_get_state_name(&sys_sm),
                  app_ctx.alert_count,
                  sp[3] ? "OK" : "EXPIRED");
        }
    }
}

void task_watchdog(void *ctx) {
    (void)ctx;
    if (hal_wdt_has_expired()) {
        LOG_E(TAG, "** WATCHDOG EXPIRED ** system would reset");
        sm_process_event(&sys_sm, SYS_EVT_FAULT);
    } else {
        hal_wdt_feed();
    }
}

void task_heartbeat(void *ctx) {
    (void)ctx;
    static bool led = false;
    led = !led;
    hal_gpio_write(GPIO_PIN_LED_STATUS, led);
}

const app_context_t *app_get_context(void) {
    return &app_ctx;
}

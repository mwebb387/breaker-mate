#include "status/status_indicator.h"

#include <stdint.h>

#include "pico/cyw43_arch.h"
#include "pico/status_led.h"
#include "pico/time.h"

#define FAILURE_ON_MS 200u
#define FAILURE_OFF_MS 800u
#define FATAL_ON_MS 100u
#define FATAL_OFF_MS 100u

static bool s_initialized;
static status_indicator_state_t s_state = STATUS_INDICATOR_OFF;
static bool s_led_on;
static absolute_time_t s_next_toggle;

static void indicator_write(bool led_on) {
    s_led_on = led_on;
    (void)status_led_set_state(led_on);
}

bool status_indicator_init(void) {
    if (!status_led_init_with_context(cyw43_arch_async_context())) {
        return false;
    }

    s_initialized = true;
    s_state = STATUS_INDICATOR_OFF;
    indicator_write(false);
    return true;
}

void status_indicator_set(status_indicator_state_t state) {
    s_state = state;
    if (!s_initialized) {
        return;
    }

    switch (state) {
    case STATUS_INDICATOR_READY:
        indicator_write(true);
        break;
    case STATUS_INDICATOR_FAILURE:
        indicator_write(true);
        s_next_toggle = make_timeout_time_ms(FAILURE_ON_MS);
        break;
    case STATUS_INDICATOR_FATAL:
        indicator_write(true);
        s_next_toggle = make_timeout_time_ms(FATAL_ON_MS);
        break;
    case STATUS_INDICATOR_OFF:
    default:
        indicator_write(false);
        break;
    }
}

void status_indicator_tick(void) {
    if (!s_initialized) {
        return;
    }
    if (s_state != STATUS_INDICATOR_FAILURE && s_state != STATUS_INDICATOR_FATAL) {
        return;
    }
    if (!time_reached(s_next_toggle)) {
        return;
    }

    if (s_led_on) {
        uint32_t off_ms = (s_state == STATUS_INDICATOR_FAILURE) ? FAILURE_OFF_MS : FATAL_OFF_MS;
        indicator_write(false);
        s_next_toggle = make_timeout_time_ms(off_ms);
    } else {
        uint32_t on_ms = (s_state == STATUS_INDICATOR_FAILURE) ? FAILURE_ON_MS : FATAL_ON_MS;
        indicator_write(true);
        s_next_toggle = make_timeout_time_ms(on_ms);
    }
}

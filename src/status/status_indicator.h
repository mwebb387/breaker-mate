#ifndef BREAKERMATE_STATUS_STATUS_INDICATOR_H
#define BREAKERMATE_STATUS_STATUS_INDICATOR_H

#include <stdbool.h>

/*
 * Onboard LED state machine.
 *
 * The Pico 2 W LED is driven through the CYW43 radio, so initialization must
 * happen after cyw43_arch_init(). If the LED cannot be initialized the rest of
 * the firmware still runs; callers should treat the failure as non-fatal.
 */

typedef enum {
    STATUS_INDICATOR_OFF = 0,
    STATUS_INDICATOR_READY,
    STATUS_INDICATOR_FAILURE,
    STATUS_INDICATOR_FATAL,
} status_indicator_state_t;

/* Initialize the LED. Returns false if the LED is unavailable. */
bool status_indicator_init(void);

/* Select a pattern and apply it immediately. */
void status_indicator_set(status_indicator_state_t state);

/* Advance blinking patterns. Call regularly from the main loop. */
void status_indicator_tick(void);

#endif

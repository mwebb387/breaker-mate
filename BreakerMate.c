#include <stdbool.h>
#include <stdint.h>

#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

#include "net/ap.h"
#include "net/http_server.h"
#include "status/status_indicator.h"

/*
 * BreakerMate entry point.
 *
 * The radio and lwIP run in poll mode. Everything - association, DHCP, TCP and
 * the HTTP server - is serviced from this single loop so there is one owner of
 * every connection slot and no locking is required.
 */

#define RETRY_DELAY_MS 2000u
#define MAIN_LOOP_DELAY_MS 1u

int main(void) {
    stdio_init_all();

    bool http_running = false;
    absolute_time_t next_attempt = get_absolute_time();

    for (;;) {
        cyw43_arch_poll();
        status_indicator_tick();

        if (!http_running && time_reached(next_attempt)) {
            ap_status_t ap_status = ap_start();
            if (ap_status == AP_STATUS_OK) {
                if (http_server_start()) {
                    http_running = true;
                    status_indicator_set(STATUS_INDICATOR_READY);
                } else {
                    // The radio is up but the page cannot be served. Keep
                    // blinking so the failure is visible while retrying.
                    status_indicator_set(STATUS_INDICATOR_FATAL);
                }
            } else {
                status_indicator_set(STATUS_INDICATOR_FAILURE);
            }

            if (!http_running) {
                next_attempt = make_timeout_time_ms(RETRY_DELAY_MS);
            }
        }

        if (http_running) {
            http_server_tick();
        }

        sleep_ms(MAIN_LOOP_DELAY_MS);
    }
}

#include <stdbool.h>
#include <stdint.h>

#include "pico/cyw43_arch.h"
#include "pico/stdlib.h"

#include "config/network_config.h"
#include "log/log.h"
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
#define STATUS_LOG_INTERVAL_MS 30000u

static const char *ap_status_name(ap_status_t status) {
    switch (status) {
    case AP_STATUS_OK:
        return "ok";
    case AP_STATUS_WIFI_INIT_FAILED:
        return "radio init failed";
    case AP_STATUS_CONFIG_INVALID:
        return "invalid configuration";
    case AP_STATUS_FORCED_FAILURE:
        return "forced failure";
    default:
        return "unknown";
    }
}

int main(void) {
    log_init();
    log_info("BreakerMate starting");

    bool http_running = false;
    absolute_time_t next_attempt = get_absolute_time();
    absolute_time_t next_status_log = make_timeout_time_ms(STATUS_LOG_INTERVAL_MS);

    for (;;) {
        // The CYW43 async context only exists after cyw43_arch_init() (run by
        // ap_start). Polling before that dereferences a NULL context.
        if (ap_radio_ready()) {
            cyw43_arch_poll();
        }
        status_indicator_tick();

        if (!http_running && time_reached(next_attempt)) {
            ap_status_t ap_status = ap_start();
            log_info("access-point start: %s", ap_status_name(ap_status));

            if (ap_status == AP_STATUS_OK) {
                if (http_server_start()) {
                    http_running = true;
                    status_indicator_set(STATUS_INDICATOR_READY);
                    log_info("ready: join Wi-Fi '%s' and open the device address",
                             NETWORK_CONFIG_SSID);
                } else {
                    // The radio is up but the page cannot be served. Keep
                    // blinking so the failure is visible while retrying.
                    status_indicator_set(STATUS_INDICATOR_FATAL);
                    log_error("HTTP server did not start; retrying");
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

        if (time_reached(next_status_log)) {
            log_info("status: http=%s clients=%u", http_running ? "up" : "down",
                     http_server_active_connections());
            next_status_log = make_timeout_time_ms(STATUS_LOG_INTERVAL_MS);
        }

        sleep_ms(MAIN_LOOP_DELAY_MS);
    }
}

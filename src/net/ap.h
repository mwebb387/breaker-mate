#ifndef BREAKERMATE_NET_AP_H
#define BREAKERMATE_NET_AP_H

/*
 * CYW43 access-point lifecycle.
 *
 * ap_start() initializes the radio once, brings up the open access point, and
 * starts the DHCP server. It is safe to call repeatedly: a successful access
 * point is not re-created. ap_stop() disables the access point but keeps the
 * radio initialized so the status LED remains usable.
 */

typedef enum {
    AP_STATUS_OK = 0,
    AP_STATUS_WIFI_INIT_FAILED,
    AP_STATUS_CONFIG_INVALID,
    AP_STATUS_FORCED_FAILURE,
} ap_status_t;

ap_status_t ap_start(void);
void ap_stop(void);

#endif

#include "net/ap.h"

#include <stdbool.h>
#include <stdint.h>

#include "lwip/ip4_addr.h"
#include "pico/cyw43_arch.h"

#include "config/network_config.h"
#include "dhcpserver.h"
#include "log/log.h"
#include "status/status_indicator.h"

static bool s_wifi_initialized;
static bool s_ap_enabled;
static dhcp_server_t s_dhcp_server;

static bool ap_address_is_private(void) {
    uint32_t address = NetworkConfig.ap_address;
    uint8_t first = (uint8_t)(address >> 24);
    uint8_t second = (uint8_t)(address >> 16);

    if (first == 10u) {
        return true;
    }
    if (first == 192u && second == 168u) {
        return true;
    }
    if (first == 172u && second >= 16u && second <= 31u) {
        return true;
    }
    return false;
}

static void ap_log_address(void) {
    uint32_t address = NetworkConfig.ap_address;
    log_info("access point '%s' is up at %u.%u.%u.%u", NetworkConfig.ssid,
             (unsigned)(address >> 24), (unsigned)((address >> 16) & 0xffu),
             (unsigned)((address >> 8) & 0xffu), (unsigned)(address & 0xffu));
}

static void ap_start_dhcp_server(void) {
    ip4_addr_t gateway;
    ip4_addr_t netmask;

    ip4_addr_set_u32(&gateway, PP_HTONL(NetworkConfig.ap_address));
    ip4_addr_set_u32(&netmask, PP_HTONL(NetworkConfig.netmask));
    dhcp_server_init(&s_dhcp_server, &cyw43_state.netif[CYW43_ITF_AP], &gateway, &netmask);
    log_info("DHCP server handing out %u lease(s) from .%u",
             (unsigned)NetworkConfig.dhcp_lease_count, (unsigned)NetworkConfig.dhcp_first_lease);
}

ap_status_t ap_start(void) {
    if (!s_wifi_initialized) {
        log_info("initialising CYW43 radio");
        if (cyw43_arch_init() != 0) {
            log_error("cyw43_arch_init failed");
            return AP_STATUS_WIFI_INIT_FAILED;
        }
        s_wifi_initialized = true;
        log_info("CYW43 radio ready");
        // The LED lives on the wireless chip, so this can only be attempted
        // after the radio is initialized. It is not required for operation.
        if (!status_indicator_init()) {
            log_warn("status LED unavailable; continuing without it");
        } else {
            log_info("status LED ready");
        }
    }

    if (!ap_address_is_private()) {
        log_error("access-point address is not in a private range");
        return AP_STATUS_CONFIG_INVALID;
    }

#if defined(BREAKERMATE_FORCE_AP_FAILURE) && BREAKERMATE_FORCE_AP_FAILURE
    log_warn("BREAKERMATE_FORCE_AP_FAILURE is set; simulating startup failure");
    return AP_STATUS_FORCED_FAILURE;
#endif

    if (!s_ap_enabled) {
        log_info("enabling open access point '%s'", NetworkConfig.ssid);
        cyw43_arch_enable_ap_mode(NetworkConfig.ssid, NULL, 0);
        ap_start_dhcp_server();
        s_ap_enabled = true;
        ap_log_address();
    }

    return AP_STATUS_OK;
}

bool ap_radio_ready(void) {
    return s_wifi_initialized;
}

void ap_stop(void) {
    if (!s_ap_enabled) {
        return;
    }

    dhcp_server_deinit(&s_dhcp_server);
    cyw43_arch_disable_ap_mode();
    s_ap_enabled = false;
    log_info("access point stopped");
}

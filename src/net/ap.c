#include "net/ap.h"

#include <stdbool.h>
#include <stdint.h>

#include "lwip/ip4_addr.h"
#include "pico/cyw43_arch.h"

#include "config/network_config.h"
#include "dhcpserver.h"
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

static void ap_start_dhcp_server(void) {
    ip4_addr_t gateway;
    ip4_addr_t netmask;

    ip4_addr_set_u32(&gateway, PP_HTONL(NetworkConfig.ap_address));
    ip4_addr_set_u32(&netmask, PP_HTONL(NetworkConfig.netmask));
    dhcp_server_init(&s_dhcp_server, &cyw43_state.netif[CYW43_ITF_AP], &gateway, &netmask);
}

ap_status_t ap_start(void) {
    if (!s_wifi_initialized) {
        if (cyw43_arch_init() != 0) {
            return AP_STATUS_WIFI_INIT_FAILED;
        }
        s_wifi_initialized = true;
        // The LED lives on the wireless chip, so this can only be attempted
        // after the radio is initialized. It is not required for operation.
        (void)status_indicator_init();
    }

    if (!ap_address_is_private()) {
        return AP_STATUS_CONFIG_INVALID;
    }

#if defined(BREAKERMATE_FORCE_AP_FAILURE) && BREAKERMATE_FORCE_AP_FAILURE
    return AP_STATUS_FORCED_FAILURE;
#endif

    if (!s_ap_enabled) {
        cyw43_arch_enable_ap_mode(NetworkConfig.ssid, NULL, 0);
        ap_start_dhcp_server();
        s_ap_enabled = true;
    }

    return AP_STATUS_OK;
}

void ap_stop(void) {
    if (!s_ap_enabled) {
        return;
    }

    dhcp_server_deinit(&s_dhcp_server);
    cyw43_arch_disable_ap_mode();
    s_ap_enabled = false;
}

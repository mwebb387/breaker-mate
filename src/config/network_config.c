#include "config/network_config.h"

#include "pico/cyw43_arch.h"

const network_config_t NetworkConfig = {
    .ssid = NETWORK_CONFIG_SSID,
    .ap_address = CYW43_DEFAULT_IP_AP_ADDRESS,
    .netmask = CYW43_DEFAULT_IP_MASK,
    .http_port = NETWORK_CONFIG_HTTP_PORT,
    .dhcp_first_lease = NETWORK_CONFIG_DHCP_FIRST_LEASE,
    .dhcp_lease_count = NETWORK_CONFIG_DHCP_LEASE_COUNT,
};

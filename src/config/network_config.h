#ifndef BREAKERMATE_CONFIG_NETWORK_CONFIG_H
#define BREAKERMATE_CONFIG_NETWORK_CONFIG_H

#include <stdint.h>

/*
 * Build-time network configuration.
 *
 * The values come from CMake cache variables (see CMakeLists.txt) and are
 * validated here at compile time where C permits. The access-point address and
 * netmask are configured through CYW43_DEFAULT_IP_AP_ADDRESS and
 * CYW43_DEFAULT_IP_MASK respectively; see src/net/ap.c.
 *
 * These values are not secrets: the network is open by design in this version.
 */

#ifndef BREAKERMATE_SSID
#define BREAKERMATE_SSID "BreakerMate"
#endif

#ifndef BREAKERMATE_HTTP_PORT
#define BREAKERMATE_HTTP_PORT 80
#endif

#ifndef BREAKERMATE_DHCP_FIRST_LEASE
#define BREAKERMATE_DHCP_FIRST_LEASE 2
#endif

#ifndef BREAKERMATE_DHCP_LEASE_COUNT
#define BREAKERMATE_DHCP_LEASE_COUNT 8
#endif

#define NETWORK_CONFIG_SSID BREAKERMATE_SSID
#define NETWORK_CONFIG_HTTP_PORT ((uint16_t)BREAKERMATE_HTTP_PORT)
#define NETWORK_CONFIG_DHCP_FIRST_LEASE ((uint8_t)BREAKERMATE_DHCP_FIRST_LEASE)
#define NETWORK_CONFIG_DHCP_LEASE_COUNT ((uint8_t)BREAKERMATE_DHCP_LEASE_COUNT)

typedef struct {
    const char *ssid;
    uint32_t ap_address;
    uint32_t netmask;
    uint16_t http_port;
    uint8_t dhcp_first_lease;
    uint8_t dhcp_lease_count;
} network_config_t;

/* The single, immutable configuration used by the firmware. */
extern const network_config_t NetworkConfig;

_Static_assert(sizeof(NETWORK_CONFIG_SSID) > 1, "SSID must not be empty");
_Static_assert(sizeof(NETWORK_CONFIG_SSID) - 1 <= 32, "SSID must fit the 32-byte Wi-Fi limit");
_Static_assert(BREAKERMATE_HTTP_PORT > 0 && BREAKERMATE_HTTP_PORT <= 65535,
               "HTTP port must be in the range 1-65535");
_Static_assert(BREAKERMATE_DHCP_FIRST_LEASE >= 2 && BREAKERMATE_DHCP_FIRST_LEASE <= 254,
               "The first DHCP lease must be in the range 2-254");
_Static_assert(BREAKERMATE_DHCP_LEASE_COUNT >= 1 && BREAKERMATE_DHCP_LEASE_COUNT <= 253,
               "The DHCP lease count must be in the range 1-253");
_Static_assert((unsigned)BREAKERMATE_DHCP_FIRST_LEASE + (unsigned)BREAKERMATE_DHCP_LEASE_COUNT -
                       1u <=
                   254u,
               "DHCP lease range must fit inside the subnet");

#endif

# Generated Cmake Pico project file

cmake_minimum_required(VERSION 3.13)

set(CMAKE_C_STANDARD 11)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Initialise pico_sdk from installed location
# (note this can come from environment, CMake cache etc)

# == DO NOT EDIT THE FOLLOWING LINES for the Raspberry Pi Pico VS Code Extension to work ==
if(WIN32)
    set(USERHOME $ENV{USERPROFILE})
else()
    set(USERHOME $ENV{HOME})
endif()
set(sdkVersion 2.3.1)
set(toolchainVersion 15_2_Rel1)
set(picotoolVersion 2.3.1)
set(picoVscode ${USERHOME}/.pico-sdk/cmake/pico-vscode.cmake)
if (EXISTS ${picoVscode})
    include(${picoVscode})
endif()
# ====================================================================================
set(PICO_BOARD pico2_w CACHE STRING "Board type")

# ---------------------------------------------------------------------------
# BreakerMate configuration. These are the documented build-time knobs; the
# defaults are the values required by the feature specification. They are not
# secrets and are compiled into the firmware.
# ---------------------------------------------------------------------------
set(BREAKERMATE_SSID "BreakerMate" CACHE STRING "Wi-Fi network name (open network)")
set(BREAKERMATE_AP_ADDRESS "192.168.4.1" CACHE STRING "Access point IPv4 address")
set(BREAKERMATE_HTTP_PORT "80" CACHE STRING "HTTP listening port")
set(BREAKERMATE_DHCP_FIRST_LEASE "2" CACHE STRING "Last octet of the first DHCP lease")
set(BREAKERMATE_DHCP_LEASE_COUNT "8" CACHE STRING "Number of DHCP leases")
option(BREAKERMATE_FORCE_AP_FAILURE "Force access-point startup failure for LED testing" OFF)

# Pull in Raspberry Pi Pico SDK (must be before project)
include(pico_sdk_import.cmake)

project(BreakerMate C CXX ASM)

# Initialise the Raspberry Pi Pico SDK
pico_sdk_init()

# lwIP and the CYW43 driver are compiled as part of this executable by the Pico
# SDK, so the project's strict warning flags are applied per source file below
# rather than to the whole target. That keeps third-party code out of the gate.
add_executable(BreakerMate
        BreakerMate.c
        lib/dhcpserver/dhcpserver.c
        src/config/network_config.c
        src/http/http_request.c
        src/http/http_response.c
        src/log/log.c
        src/net/ap.c
        src/net/http_server.c
        src/status/status_indicator.c
)

set(BREAKERMATE_PROJECT_SOURCES
        BreakerMate.c
        src/config/network_config.c
        src/http/http_request.c
        src/http/http_response.c
        src/log/log.c
        src/net/ap.c
        src/net/http_server.c
        src/status/status_indicator.c
)
set_source_files_properties(${BREAKERMATE_PROJECT_SOURCES} PROPERTIES
        COMPILE_OPTIONS "-Wall;-Wextra;-Werror;-Wshadow;-Wconversion"
)

pico_set_program_name(BreakerMate "BreakerMate")
pico_set_program_version(BreakerMate "0.1")

# USB CDC is the diagnostic console. UART is left off because the Pico 2 W
# debug connector is not part of the supported setup.
pico_enable_stdio_uart(BreakerMate 0)
pico_enable_stdio_usb(BreakerMate 1)

# Project-only warning gates, applied to the sources listed above.
target_compile_definitions(BreakerMate PRIVATE
        BREAKERMATE_SSID="${BREAKERMATE_SSID}"
        BREAKERMATE_HTTP_PORT=${BREAKERMATE_HTTP_PORT}
        BREAKERMATE_DHCP_FIRST_LEASE=${BREAKERMATE_DHCP_FIRST_LEASE}
        BREAKERMATE_DHCP_LEASE_COUNT=${BREAKERMATE_DHCP_LEASE_COUNT}
        PICO_STACK_SIZE=0x1000
        # Give a serial terminal up to 3 s to attach so early boot logs are seen.
        PICO_STDIO_USB_CONNECT_WAIT_TIMEOUT_MS=3000
)

if (BREAKERMATE_FORCE_AP_FAILURE)
    target_compile_definitions(BreakerMate PRIVATE BREAKERMATE_FORCE_AP_FAILURE=1)
endif()

# Set the access-point address from the documented cache variable.
pico_configure_ip4_address(BreakerMate PRIVATE
        CYW43_DEFAULT_IP_AP_ADDRESS "${BREAKERMATE_AP_ADDRESS}"
)

target_include_directories(BreakerMate PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}
        ${CMAKE_CURRENT_LIST_DIR}/src
        ${CMAKE_CURRENT_LIST_DIR}/lib/dhcpserver
)

target_link_libraries(BreakerMate
        pico_stdlib
        pico_cyw43_arch_lwip_poll
        pico_status_led
)

pico_add_extra_outputs(BreakerMate)

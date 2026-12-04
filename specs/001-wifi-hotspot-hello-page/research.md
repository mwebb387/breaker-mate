# Research: Pico Wi-Fi Hotspot with Hello World Page

All technical unknowns from the plan's Technical Context are resolved below.
Decisions were checked against the installed Pico SDK 2.3.1 headers and the
upstream `pico-examples` access-point example.

## 1. Access-point mode and open security

- **Decision**: Initialize with `cyw43_arch_init()`, then call
  `cyw43_arch_enable_ap_mode("BreakerMate", NULL, 0)`.
- **Rationale**: Passing a `NULL` password makes `cyw43_arch_enable_ap_mode`
  select `CYW43_AUTH_OPEN` internally (verified in `cyw43_arch.c`), which is the
  specified open network. No auth constant needs to be maintained by our code.
- **Alternatives**: Passing a password with `CYW43_AUTH_WPA2_AES_PSK` (rejected:
  spec explicitly says open for now); driving `cyw43_wifi_ap_set_*` directly
  (rejected: duplicates SDK behavior and adds failure paths).

## 2. Device address

- **Decision**: Set `CYW43_DEFAULT_IP_AP_ADDRESS` to `192.168.4.1` through
  `pico_configure_ip4_address(BreakerMate PRIVATE CYW43_DEFAULT_IP_AP_ADDRESS
  192.168.4.1)`; keep the default `/24` mask.
- **Rationale**: `192.168.4.1` is already the CYW43 default
  (`cyw43_config.h`), matches the Raspberry Pi access-point example, and avoids
  the `192.168.0.x`/`192.168.1.x` ranges used by most home routers.
- **Alternatives**: `192.168.0.1` or `192.168.1.1` (rejected: collision risk);
  `10.0.0.1` (rejected: possible VPN route conflict); runtime address
  configuration (rejected: out of scope and adds persistence).

## 3. DHCP server

- **Decision**: Vendor the MIT-licensed MicroPython DHCP server used by the
  upstream Pico access-point example into `lib/dhcpserver/`, set
  `DHCPS_BASE_IP` to `2` and `DHCPS_MAX_IP` to `8`, and initialize it against
  the AP netif with the gateway and mask.
- **Rationale**: The Pico SDK and lwIP provide a DHCP client but not a server.
  The MicroPython implementation is small, proven, and already used by
  `pico-examples`. Eight leases cover the four-client requirement with headroom,
  and the range `.2`-`.9` sits inside the specified `.2`-`.254` pool.
- **Alternatives**: Writing a DHCP server (rejected: large surface, high risk);
  static client configuration (rejected: violates FR-004); an external DHCP
  service (rejected: violates the self-contained requirement).

## 4. lwIP integration mode

- **Decision**: Link `pico_cyw43_arch_lwip_poll` and call `cyw43_arch_poll()`
  from the main loop, sleeping 1 ms between iterations.
- **Rationale**: Poll mode keeps every lwIP callback on core 0 in a single
  context, so no locking or cross-context ownership rules are needed. This fits
  Principle IV's determinism requirement and keeps the design simple.
- **Alternatives**: `pico_cyw43_arch_lwip_threadsafe_background` (rejected:
  requires `cyw43_arch_lwip_begin/end` around main-context calls and introduces
  background-context ownership); FreeRTOS (rejected: unnecessary for one
  blocking-free workload); bare-metal busy loop (rejected: wastes power and CPU).

## 5. HTTP server

- **Decision**: Implement a minimal HTTP/1.1 server on the lwIP raw TCP API
  (`tcp_new`, `tcp_bind`, `tcp_listen`, `tcp_accept`, `tcp_recv`), with a pure C
  request parser and response builder in `src/http/`.
- **Rationale**: The built-in `pico_lwip_http` server keeps request handling
  inside lwIP and generated file-system data, which cannot be unit-tested on the
  host. A raw-TCP adapter plus pure parser/builder satisfies Principle III and
  keeps the response under our control.
- **Alternatives**: `pico_lwip_http` with a generated content module (rejected:
  untestable request handling, heavier configuration); a full third-party server
  (rejected: unnecessary size and dependency).

## 6. Connection and buffer limits

- **Decision**: Four connection slots, each with a static 2048-byte receive
  buffer and a 5-second header deadline; one static 512-byte response buffer
  reused after the request is parsed; requests without `\r\n\r\n` within 2048
  bytes are rejected with `431` and the connection is closed.
- **Rationale**: Four concurrent clients are required. 512 bytes proved too small:
  mobile browsers (client hints, long User-Agent, Accept headers) routinely
  exceed it, so 2048 bytes is used. Idle connections that send nothing before
  the deadline (browser preconnects) are closed silently, because answering
  them with `431` hands the stale error to the browser's next request. A shared response buffer is safe
  because poll-mode callbacks are serialized and `tcp_write` copies the data.
  The deadline prevents idle or stalled clients from holding every slot.
- **Alternatives**: Dynamic per-connection buffers (rejected: post-init heap);
  larger buffers (rejected: unnecessary RAM); keep-alive (rejected: one request
  per connection is simpler and sufficient for a static page); no deadline
  (rejected: slow clients can exhaust the four slots).

## 7. Response policy

- **Decision**: Support `GET` and `HEAD`; `GET|HEAD /` returns `200` with
  `text/html; charset=utf-8`; any other path returns `404`; other methods return
  `405` with `Allow: GET, HEAD`; malformed request lines return `400`. Always
  send `Connection: close` and close after the response.
- **Rationale**: Covers browsers and command-line checks with the smallest
  correct state machine. `HEAD` costs little and avoids surprising clients.
- **Alternatives**: GET only (rejected: `HEAD` is trivial and expected);
  keep-alive (rejected: complexity without user value here); redirect unknown
  paths to `/` (rejected: spec requires a clear not-found result).

## 8. Static response content

- **Decision**: Store the page as a `static const char[]` in
  `src/http/http_response.c` (or a small `web_page.h`) with a complete HTML
  document whose body contains `Hello World`; serve a second static document for
  `404`.
- **Rationale**: Keeps flash usage tiny, removes runtime file I/O, and makes the
  exact body available to host tests.
- **Alternatives**: Generated file-system image via `pico_set_lwip_httpd_content`
  (rejected with the lwIP server); building the body at runtime (rejected:
  unnecessary CPU and buffers).

## 9. Configuration

- **Decision**: Define defaults in CMake cache variables (`BREAKERMATE_SSID`,
  `BREAKERMATE_AP_ADDRESS`, `BREAKERMATE_HTTP_PORT`,
  `BREAKERMATE_DHCP_FIRST_LEASE`, `BREAKERMATE_DHCP_LEASE_COUNT`)
  and pass them to the target with `target_compile_definitions`. The checked-in
  defaults are the specified values; they are not secrets.
- **Rationale**: Satisfies FR-011 (changeable at build time without editing
  application logic) and Principle V (no hidden configuration in source).
- **Alternatives**: A checked-in config header only (rejected: requires editing
  source); runtime provisioning (rejected: out of scope).

## 10. Stack, warnings, and analysis

- **Decision**: Set `PICO_STACK_SIZE` to `0x1000` (4 KB, the size of the
  `SCRATCH_Y` region the SDK uses for the main stack); compile project sources
  with `-Wall -Wextra -Werror -Wshadow -Wconversion`; run `clang-format` and
  `cppcheck` in CI; keep third-party SDK/lwIP sources on their own flags.
- **Rationale**: The 2 KB SDK default leaves little room for lwIP callbacks and
  formatting. The RP2350 linker script places the main stack in the 4 KB
  `SCRATCH_Y` region, so 8 KB overflows it; 4 KB is the largest value that links
  without a custom memory map and is a small fraction of the 520 KB SRAM. Strict
  warnings and analysis are Principle III gates. `-Wconversion` catches integer
  truncation in parser lengths and DHCP arithmetic.
- **Alternatives**: Keeping 2 KB (rejected: risk of stack overflow in TCP
  callbacks); 8 KB (rejected: does not fit `SCRATCH_Y` without a custom linker
  script); enabling conversion warnings globally (rejected: SDK and lwIP are
  third-party and would flood the build).

## 11. Failure observability

- **Decision**: Use `pico_status_led` for the onboard LED: solid on when the AP
  is up, a repeating short-blink pattern when initialization fails, and a fast
  blink on a fatal runtime error. Optional debug logging is compiled out by
  default. A compile-time `BREAKERMATE_FORCE_AP_FAILURE` option (default off)
  lets the failure path be exercised on target without faulty hardware. Startup
  failure is retried every 2 seconds while the failure pattern is shown.
- **Rationale**: FR-013 requires an observable failure without depending on a
  serial console; the status LED works with no host attached. Logging remains
  available for development but is not the only signal. A bounded retry keeps the
  device self-recovering without a watchdog.
- **Alternatives**: Serial logging only (rejected: violates the constitution's
  observability rule and FR-013); no indication (rejected: silently unhealthy);
  physically damaging the radio to test the failure path (rejected: absurd and
  destructive).

# Implementation Plan: Pico Wi-Fi Hotspot with Hello World Page

**Branch**: `001-wifi-hotspot-hello-page` | **Date**: 2026-12-03 | **Spec**: [spec.md](./spec.md)

**Input**: Feature specification from `/specs/001-wifi-hotspot-hello-page/spec.md`

## Summary

Turn the Pico 2 W into an open Wi-Fi access point named `BreakerMate` at
`192.168.4.1`, hand out addresses from `192.168.4.2` upward with a small DHCP
server, and serve a static "Hello World" page on TCP port 80. The work is split
into a thin hardware layer (CYW43 access point + lwIP plumbing), a pure C HTTP
request/response core that is unit-tested on the host, and a minimal raw-TCP
adapter. No persistent storage, no internet uplink, no TLS.

## Technical Context

**Language/Version**: C11

**Primary Dependencies**: Pico SDK 2.3.1 (`pico_cyw43_arch_lwip_poll`,
`pico_stdlib`, `pico_status_led`), bundled lwIP 2.x raw API, CYW43 driver, and a
vendored MIT-licensed MicroPython DHCP server (`lib/dhcpserver/`)

**Storage**: None. Configuration is compiled in from CMake cache variables.

**Testing**: Host-side C11 tests built with CTest and the native compiler; static
analysis with `cppcheck`/`clang-tidy`; on-target acceptance run per quickstart.

**Target Platform**: Raspberry Pi Pico 2 W (`PICO_BOARD=pico2_w`, RP2350, dual
Cortex-M33/RISC-V, 520 KB SRAM, 4 MB flash, CYW43439 radio), arm-none-eabi GCC
15_2_Rel1, single-core operation on core 0.

**Project Type**: Embedded firmware, single project with a host-test companion
build.

**Performance Goals**: Hello World page returned in < 100 ms on the local link
(spec allows < 5 s); four simultaneous clients; 100 consecutive reloads with no
failure; cold-start discoverability within 30 s.

**Constraints**: No heap allocation by application code after initialization;
HTTP request buffer 2048 bytes; response buffer 512 bytes; HTTP request headers
larger than the buffer are rejected with `431`; static page under 256 bytes;
per-core stack set to 4 KB (the full `SCRATCH_Y` region on RP2350); firmware
image and static RAM to be measured and recorded during implementation (budget:
<= 1.5 MB flash of 4 MB, <= 64 KB static RAM of 520 KB). A diagnostic CMake option
`BREAKERMATE_FORCE_AP_FAILURE` (default `OFF`) forces access-point startup to
fail so the LED failure pattern can be verified on target. No hardware watchdog
is enabled in v1: the main loop has no unbounded blocking waits, lwIP services its
own timeouts from the poll loop, and access-point startup retries every 2 s with a
visible failure indication. This is recorded as accepted scope, not an oversight.

**Scale/Scope**: One access point, four concurrent TCP connections, eight DHCP
leases, one static page, two response codes plus error codes.

## Constitution Check

*GATE: Must pass before Phase 0 research. Re-check after Phase 1 design.*

| Principle | Gate | Result |
|-----------|------|--------|
| I. Clarity | Small functions, explicit flow, fixed-width types | PASS |
| II. Modularity | Hardware only in `src/net/`; pure logic tested separately | PASS |
| III. Tests | `-Werror`, host tests, analysis, on-target procedure | PASS |
| IV. Resources | Static buffers, no post-init heap, 4 KB stack | PASS |
| V. Docs/Style | `clang-format`, naming, header comments, README | PASS |

Gate detail:

- Principle I: parser/builder functions stay under 50 lines and five parameters;
  no function-like macros for control flow.
- Principle II: application and HTTP logic depend only on the pure `src/http/`
  API; lwIP is confined to `src/net/http_server.c`.
- Principle III: parser and response builder are host-tested; the quickstart
  defines on-target checks; a CI task covers host tests and analysis.
- Principle IV: all application buffers are static; lwIP uses its own static
  pools with `MEM_LIBC_MALLOC=0`; poll mode keeps callbacks on core 0.
- Principle V: `.clang-format` is added, public headers are documented, and the
  README documents the SSID, address, and LED states.

No violations require justification except the vendored third-party DHCP server,
documented below.

## Project Structure

### Documentation (this feature)

```text
specs/001-wifi-hotspot-hello-page/
├── plan.md              # This file
├── research.md          # Phase 0 output
├── data-model.md        # Phase 1 output
├── quickstart.md        # Phase 1 output
├── contracts/
│   └── http.md          # Phase 1 output: HTTP wire contract
├── checklists/
│   └── requirements.md  # From /speckit.specify
└── tasks.md             # Phase 2 output (/speckit.tasks, not created here)
```

### Source Code (repository root)

```text
BreakerMate.c                 # main: init sequence, poll loop, status LED
src/
├── config/
│   └── network_config.h      # Compile-time SSID, address, DHCP range, port
├── http/
│   ├── http_request.h/.c     # Pure request-line parser (host-tested)
│   └── http_response.h/.c    # Pure bounded response builder (host-tested)
├── net/
│   ├── ap.h/.c               # CYW43 access-point setup + status
│   └── http_server.h/.c      # lwIP raw-TCP adapter, connection slots
└── status/
    └── status_indicator.h/.c # Onboard LED patterns for success/failure

lib/
└── dhcpserver/
    ├── dhcpserver.h/.c       # Vendored MIT MicroPython DHCP server
    └── LICENSE.micropython   # Upstream license text

tests/
├── CMakeLists.txt            # Native host build + CTest registration
├── support/test_assert.h     # Minimal assertion helpers
└── unit/
    ├── test_http_request.c
    └── test_http_response.c

README.md                     # Network name, address, build/run instructions
.clang-format                 # Style automation
.github/workflows/ci.yml      # Host tests + formatting + static analysis
```

**Structure Decision**: Single firmware project with a small `src/http/` core
that is free of Pico SDK and lwIP headers so it can be compiled natively for
tests. `src/net/` and `src/status/` are the only places that touch the SDK, the
radio, lwIP, and the LED; this satisfies Principle II without introducing a
separate library project.

## Measured Resource Use

Measured on 2026-12-03 with a Release build (`arm-none-eabi-size`):

| Region | Bytes | Budget |
|--------|-------|--------|
| `text` (flash) | 336,072 | <= 1.5 MB |
| `data` (initialized RAM) | 0 | <= 64 KB |
| `bss` (zeroed RAM) | 27,024 | <= 64 KB |
| `BreakerMate.bin` | 329,932 | <= 1.5 MB |

The increase from the pre-logging build (320,732 B text / 25,152 B bss) is the
USB CDC stdio stack and the logging module.

The linker accepted the 4 KB `PICO_STACK_SIZE`; an 8 KB value overflows the
4 KB `SCRATCH_Y` region on RP2350.

## Complexity Tracking

- **Vendored DHCP server** — The SDK ships no DHCP server, and clients need
  automatic addressing (FR-004). Writing one from scratch is more code and risk
  than the proven MIT implementation. It lives in `lib/` and is excluded from
  project formatting and static analysis.
- **lwIP static memory pools** — The stack requires its pools for TCP. Disabling
  lwIP memory removes TCP, so `MEM_LIBC_MALLOC=0` keeps allocation off the C heap
  and confines it to initialization.

## Post-Design Constitution Re-Check

- All hardware access is behind `src/net/ap.c` and `src/net/http_server.c`.
- All request/response decisions are pure functions with host tests.
- Every buffer is a fixed-size static array with a documented limit.
- Every lwIP/SDK call is checked; error paths close the connection or retry.
- No secrets exist because the network is open; the SSID and address are plain
  configuration values.
- Result: PASS. No new violations introduced by the design.

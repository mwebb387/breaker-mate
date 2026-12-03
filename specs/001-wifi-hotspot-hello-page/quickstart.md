# Quickstart: Pico Wi-Fi Hotspot with Hello World Page

This guide builds, tests, flashes, and validates the feature end to end. It is
the runnable companion to [spec.md](./spec.md), [plan.md](./plan.md), and the
[HTTP contract](./contracts/http.md).

## Prerequisites

- Raspberry Pi Pico 2 W board and a USB data cable.
- Pico SDK 2.3.1 and the matching toolchain already installed by the Pico VS Code
  extension (default location `~/.pico-sdk`).
- CMake 3.13+, Ninja, and a native C compiler for the host tests.
- A phone or laptop with Wi-Fi and a browser; `curl` is useful for scripted checks.

## Environment

```bash
export PICO_SDK_PATH="$HOME/.pico-sdk/sdk/2.3.1"
export PICO_TOOLCHAIN_PATH="$HOME/.pico-sdk/toolchain/15_2_Rel1"
export PATH="$HOME/.pico-sdk/toolchain/15_2_Rel1/bin:$HOME/.pico-sdk/picotool/2.3.1/picotool:$HOME/.pico-sdk/ninja/v1.13.2:$PATH"
```

## Build the Firmware

```bash
cmake -S . -B build -G Ninja
cmake --build build
```

Expected artifacts: `build/BreakerMate.elf`, `build/BreakerMate.uf2`, and a
warning-free build. Any compiler warning is a build failure (`-Werror`).

## Run the Host Tests

The HTTP core has no Pico SDK dependency, so it builds with the native compiler.

```bash
cmake -S tests -B build-host -G Ninja
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

Expected: all tests pass. Covered cases include valid `GET`/`HEAD`, query-string
handling, unknown paths, unsupported methods, malformed request lines, partial
requests, oversized headers, response length correctness, and truncation
reporting.

## Run the Quality Gates

```bash
clang-format --dry-run --Werror BreakerMate.c src/**/*.c src/**/*.h
cppcheck --enable=warning,style,performance,portability --error-exitcode=1 \
  --suppress=missingIncludeSystem -I src src BreakerMate.c
```

Expected: no formatting diffs and no static-analysis findings in project code.
Third-party code under `lib/` and the Pico SDK are excluded.

## Flash the Board

1. Unplug the board, hold `BOOTSEL`, plug in USB, then release. A `RP2350` mass
   storage volume appears.
2. Copy the firmware:

```bash
cp build/BreakerMate.uf2 /Volumes/RP2350/
```

3. The board reboots automatically. The onboard LED turns solid when the access
   point is up.

## Watch the Serial Log

The firmware enables USB CDC stdio and logs startup, AP state, DHCP range, HTTP
clients and requests, timeouts, and a 30-second status line. Open the port after
flashing:

```bash
# macOS: the port appears as /dev/tty.usbmodem*
screen /dev/tty.usbmodem1101 115200
# Linux: /dev/ttyACM0; exit screen with Ctrl-A then K
```

Healthy startup ends with `ready: join Wi-Fi 'BreakerMate' ...` followed by
`HTTP server listening on port 80`. If the radio or AP fails, the log names the
failing step; the firmware retries every 2 seconds.

## On-Target Validation

Run these checks in order. Each row maps to a requirement or success criterion
from the spec.

| # | Check | Steps | Expected | Maps to |
|---|-------|-------|----------|---------|
| 1 | Cold-start discoverability | Power-cycle, scan Wi-Fi on a phone | `BreakerMate` visible within 30 s | FR-001, FR-002, SC-001 |
| 2 | Open join | Select `BreakerMate` | Joins with no passphrase | FR-003 |
| 3 | Automatic addressing | Open client network details | Client has `192.168.4.2`-`192.168.4.9`, gateway `192.168.4.1` | FR-004, SC-006 |
| 4 | Hello World page | Browse to `http://192.168.4.1` | Page shows `Hello World` within 5 s | FR-005, FR-006, FR-007, SC-002, SC-003 |
| 5 | Reload stability | Reload the page 100 times, or `for i in $(seq 100); do curl -fsS http://192.168.4.1/ >/dev/null; done` | All requests succeed | FR-010, SC-005 |
| 6 | Unknown path | `curl -i http://192.168.4.1/missing` | `404 Not Found`, connection closes cleanly | FR-008 |
| 7 | HEAD support | `curl -I http://192.168.4.1/` | `200 OK`, correct `Content-Length`, no body | Contract |
| 8 | Unsupported method | `curl -i -X POST http://192.168.4.1/` | `405 Method Not Allowed` with `Allow: GET, HEAD` | Contract |
| 9 | Four clients | Connect four devices, load the page on each | All four connected and served; no client dropped | FR-009, SC-004 |
| 10 | Extra client | Connect a fifth device | Existing clients unaffected; extra connection refused | FR-009, edge case |
| 11 | Reconnect | Toggle Wi-Fi off/on on one client | Reconnects and loads the page within 30 s | FR-010, SC-008 |
| 12 | Restart stability | Power-cycle the board three times | Same SSID and `192.168.4.1` after each boot | FR-005, edge case |
| 13 | 24-hour soak | Leave powered with periodic reloads for 24 h | Network discoverable and page reachable | SC-007 |
| 14 | Failure signal | Build with `-DBREAKERMATE_FORCE_AP_FAILURE=ON`, flash, observe LED | Repeating failure blink, no false "healthy" indication | FR-013 |

## Resource Budget Check

```bash
arm-none-eabi-size build/BreakerMate.elf
```

Record the `text`, `data`, and `bss` figures in the implementation notes. The
plan's budget is <= 1.5 MB flash and <= 64 KB static RAM; a result over budget
requires redesign, not acceptance.

## Troubleshooting

| Symptom | Likely Cause | Action |
|---------|--------------|--------|
| LED never turns solid | AP initialization failed | Confirm the board is a Pico 2 W and the CYW43 firmware is present; check the failure blink and optional debug log |
| `BreakerMate` visible but page does not load | Client has no address or stale network settings | Rejoin the network; confirm the client gateway is `192.168.4.1` |
| Page loads on one device but not another | Client using an old saved profile for `BreakerMate` | Forget the network and rejoin |
| `404` on the root address | Browser requested an unexpected path or the listener is not on port 80 | Try `curl -i http://192.168.4.1/` and confirm the request target |
| Firmware build fails on warnings | New code violates the warning gate | Fix the warning; do not suppress it |

## Definition of Done for This Guide

- Firmware builds warning-free and the UF2 is produced.
- Host tests pass under CTest.
- Formatting and static analysis are clean.
- On-target checks 1-14 pass, with the 24-hour soak recorded.
- Resource figures are recorded and within budget.

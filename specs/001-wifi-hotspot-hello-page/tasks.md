---
description: "Task list for Pico Wi-Fi Hotspot with Hello World Page"
---

# Tasks: Pico Wi-Fi Hotspot with Hello World Page

**Input**: Design documents from `/specs/001-wifi-hotspot-hello-page/`

**Prerequisites**: `plan.md`, `spec.md`, `research.md`, `data-model.md`,
`contracts/http.md`, `quickstart.md`

**Tests**: Host tests are REQUIRED by the project constitution (Principle III),
even though the feature spec did not request TDD. Test tasks below cover all
host-testable logic; hardware behavior is verified on target via the quickstart.

**Organization**: Tasks are grouped by user story so each story can be
implemented, tested, and validated independently.

## Format: `[ID] [P?] [Story] Description`

- **[P]**: Can run in parallel (different files, no dependency on an incomplete task)
- **[Story]**: Which user story the task belongs to (US1, US2, US3)
- Every task includes an exact file path

## Phase 1: Setup (Shared Infrastructure)

**Purpose**: Project scaffolding, build configuration, and test harness

- [X] T001 [P] Add `.clang-format` at the repository root with the project's C11 style (4-space indent, 100-column limit, pointer alignment) per constitution Principle V
- [X] T002 Create the directory skeleton `src/config/`, `src/http/`, `src/net/`, `src/status/`, `lib/dhcpserver/`, `tests/unit/`, `tests/support/`, `scripts/`, and `.github/workflows/`
- [X] T003 Update `CMakeLists.txt` below the generated block: add the source list, link `pico_cyw43_arch_lwip_poll`, `pico_stdlib`, and `pico_status_led`, set `PICO_STACK_SIZE` to `0x1000` (4 KB, the `SCRATCH_Y` ceiling), add `-Wall -Wextra -Werror -Wshadow -Wconversion` to project sources only, and add the `BREAKERMATE_*` cache variables (including `BREAKERMATE_FORCE_AP_FAILURE`)
- [X] T004 [P] Add `src/lwipopts.h` with `NO_SYS 1`, `MEM_LIBC_MALLOC 0`, bounded `MEM_SIZE`/`MEMP_NUM_TCP_PCB`/`PBUF_POOL_SIZE`, and `LWIP_SOCKET 0`/`LWIP_NETCONN 0`, then expose `src/` as an include directory in `CMakeLists.txt`
- [X] T005 [P] Add `tests/CMakeLists.txt` and `tests/support/test_assert.h` with a native C11 test harness, `enable_testing()`, and a helper that compiles a test file plus selected `src/http/` sources with `-Wall -Wextra -Werror`; test targets are registered as their tests are added

**Checkpoint**: The tree configures, and the host test target exists.

---

## Phase 2: Foundational (Blocking Prerequisites)

**Purpose**: Configuration and status infrastructure shared by every story

**⚠️ CRITICAL**: No user story work begins until this phase is complete.

- [X] T006 [P] Create `src/config/network_config.h` mapping the CMake definitions to constants, including `NetworkConfig.ssid`, `NetworkConfig.ap_address`, `NetworkConfig.netmask`, `NetworkConfig.dhcp_first_lease`, `NetworkConfig.dhcp_lease_count`, and `NetworkConfig.http_port` exactly as defined in `data-model.md`
- [X] T007 [P] Create `src/status/status_indicator.h` and `src/status/status_indicator.c` with documented states: solid on for AP ready, repeating short-blink for startup failure, fast blink for fatal runtime error; use `pico_status_led` and the CYW43 async context

**Checkpoint**: Configuration and LED status APIs are available; story work can begin.

---

## Phase 3: User Story 1 - Join the Device's Wi-Fi Network (Priority: P1) 🎯 MVP

**Goal**: The board boots into an open access point named `BreakerMate`, hands out
addresses automatically, and reports failures through the LED.

**Independent Test**: Power-cycle the board, join `BreakerMate` from a phone, and
confirm the client receives an address in `192.168.4.2`-`192.168.4.9` with gateway
`192.168.4.1`.

### Implementation for User Story 1

- [X] T008 [US1] Vendor the MIT-licensed MicroPython DHCP server into `lib/dhcpserver/dhcpserver.h`, `lib/dhcpserver/dhcpserver.c`, and `lib/dhcpserver/LICENSE.micropython`; set `DHCPS_BASE_IP` to `2` and keep the lease table sized by `DhcpLease.mac`/`DhcpLease.expiry` from `data-model.md`
- [X] T009 [US1] Implement `src/net/ap.h` and `src/net/ap.c`: initialize CYW43, call `cyw43_arch_enable_ap_mode` with a `NULL` password for an open network, initialize the DHCP server against the AP netif, and return a typed status instead of exiting on failure
- [X] T010 [US1] Replace the demo loop in `BreakerMate.c` with the AP startup sequence, the 2-second retry on failure, `cyw43_arch_poll()` in the main loop, and the status-indicator calls for ready/failure states
- [ ] T011 [US1] Validate checks 1-3 in `specs/001-wifi-hotspot-hello-page/quickstart.md` on target and record the observed SSID, client address, and gateway in the feature notes

**Checkpoint**: US1 is independently demonstrable: the network is joinable and clients get addresses.

---

## Phase 4: User Story 2 - View the Hello World Page (Priority: P1) 🎯 MVP

**Goal**: A connected browser at `http://192.168.4.1` receives the static page
containing `Hello World`, unknown paths get `404`, and `HEAD`/unsupported methods
follow the HTTP contract.

**Independent Test**: Join `BreakerMate`, browse to `http://192.168.4.1`, see
`Hello World`; run `curl -i http://192.168.4.1/missing` and confirm `404`.

### Tests for User Story 2 (REQUIRED by constitution)

> Write these tests first and confirm they fail before implementing T014/T015.

- [X] T012 [P] [US2] Add parser tests in `tests/unit/test_http_request.c` (registered in `tests/CMakeLists.txt`) covering valid `GET`/`HEAD`, query-string stripping, unknown paths, unsupported methods, malformed request lines, partial requests, and 64-byte path overflow for `HttpRequest.method`, `HttpRequest.path`, `HttpRequest.version`, and `HttpRequest.complete` in `data-model.md`
- [X] T013 [P] [US2] Add builder tests in `tests/unit/test_http_response.c` (registered in `tests/CMakeLists.txt`) covering `200`/`404`/`400`/`405`/`431`, `Content-Length` correctness, `Cache-Control: no-store`, `Allow` on `405`, and buffer-truncation reporting for `HttpResponse.status`, `HttpResponse.body`, and `HttpResponse.body_length` in `data-model.md`

### Implementation for User Story 2

- [X] T014 [US2] Implement `src/http/http_request.h` and `src/http/http_request.c` as pure C11 (no SDK/lwIP includes), resolving the parser behavior and constraints defined for `HttpRequest.method`, `HttpRequest.path`, `HttpRequest.version`, and `HttpRequest.complete` in `data-model.md`
- [X] T015 [US2] Implement `src/http/http_response.h` and `src/http/http_response.c` with the static Hello World and 404 bodies, bounded formatting, and status/header rules from `contracts/http.md`, resolving `HttpResponse.status`, `HttpResponse.body`, and `HttpResponse.body_length` from `data-model.md`
- [X] T016 [US2] Implement `src/net/http_server.h` and `src/net/http_server.c` as the lwIP raw-TCP adapter: listen on port 80, maintain four static slots with `TcpConnection.state`, `TcpConnection.pcb`, `TcpConnection.buffer`, `TcpConnection.used`, and `TcpConnection.remote_ip` from `data-model.md`, and route complete requests through T014/T015
- [X] T017 [US2] Start the HTTP server from `BreakerMate.c` after the AP is ready, and stop/retry it consistently with the AP status
- [ ] T018 [US2] Validate checks 4-8 in `specs/001-wifi-hotspot-hello-page/quickstart.md` on target, including the root page, 100 reloads, missing path, `HEAD`, and `POST`

**Checkpoint**: US1 and US2 together satisfy the original request: join the network and see the page.

---

## Phase 5: User Story 3 - Reliable Everyday Operation (Priority: P2)

**Goal**: The hotspot and page survive stalled clients, reconnects, restarts, and
long runtimes, and failures are visible.

**Independent Test**: Connect/disconnect four clients repeatedly, leave one client
stalled mid-request, power-cycle the board, and run a 24-hour reload soak while
confirming the page stays reachable.

### Implementation for User Story 3

- [X] T019 [US3] Add the 5-second header deadline and graceful slot-exhaustion handling in `src/net/http_server.c`, resolving `TcpConnection.deadline` and the `TcpConnection.state` transitions in `data-model.md`; close the new connection without disturbing active slots
- [X] T020 [US3] Harden `src/net/ap.c` and `BreakerMate.c` for reconnect and restart behavior: keep the AP address stable, reuse DHCP leases where possible, and retry startup without rebooting
- [X] T021 [P] [US3] Add `scripts/verify_hotspot.sh` that checks the root page, a 100-request reload loop, missing paths, `HEAD`, `POST`, and four parallel clients against `http://192.168.4.1`, exiting non-zero on any mismatch
- [ ] T022 [US3] Validate checks 9-14 in `specs/001-wifi-hotspot-hello-page/quickstart.md`, including four clients, extra-client refusal, reconnect, restart, the 24-hour soak, and the forced-failure LED pattern using `-DBREAKERMATE_FORCE_AP_FAILURE=ON`

**Checkpoint**: All three stories pass independently; the feature is reliable enough for everyday use.

---

## Phase 6: Polish & Cross-Cutting Concerns

**Purpose**: Documentation, CI, and release gates

- [X] T023 [P] Update `README.md` with the `BreakerMate` SSID, `http://192.168.4.1`, the open-network warning, LED meanings, build commands, host-test commands, and configuration overrides
- [X] T024 [P] Add `.github/workflows/ci.yml` running host tests via CTest, `clang-format --dry-run --Werror`, and `cppcheck` on project sources (excluding `lib/` and the SDK)
- [X] T025 Run the quality gates from `quickstart.md` (`clang-format`, `cppcheck`, host tests, clean firmware build) and fix every finding
- [X] T026 Measure firmware size with `arm-none-eabi-size build/BreakerMate.elf`, record `text`/`data`/`bss` in `specs/001-wifi-hotspot-hello-page/plan.md`, and confirm the <= 1.5 MB flash / <= 64 KB static RAM budget
- [ ] T027 Run the complete validation in `specs/001-wifi-hotspot-hello-page/quickstart.md` once more on a clean build and close the feature

---

## Dependencies & Execution Order

### Phase Dependencies

- **Setup (Phase 1)**: No dependencies; can start immediately.
- **Foundational (Phase 2)**: Depends on Setup; blocks all user stories.
- **US1 (Phase 3)**: Depends on Foundational. No dependency on US2/US3.
- **US2 (Phase 4)**: Depends on Foundational and needs the AP from US1 to reach the page on target.
- **US3 (Phase 5)**: Depends on US1 and US2 code being present.
- **Polish (Phase 6)**: Depends on all stories.

### Within Each User Story

- Tests (US2) are written first and must fail before T014/T015.
- Parser/builder (T014/T015) before the adapter (T016).
- Adapter before wiring into `BreakerMate.c` (T017).
- On-target validation last (T011, T018, T022).

### Parallel Opportunities

- Setup: T001, T004, and T005 can run in parallel; T002/T003 are sequential-ish
  because CMake refers to the created tree.
- Foundational: T006 and T007 touch different files and can run in parallel.
- US2: T012 and T013 (tests) are parallel; after they fail, T014 and T015 are
  parallel; T016 follows both.
- US3: T021 (script) is independent of T019/T020 and can run in parallel.
- Polish: T023 and T024 are parallel; T025-T027 are sequential.

## Parallel Example: User Story 2

```text
# Write both test files together:
Task: "Add parser tests in tests/unit/test_http_request.c"
Task: "Add builder tests in tests/unit/test_http_response.c"

# Then implement the two pure modules together:
Task: "Implement src/http/http_request.h and src/http/http_request.c"
Task: "Implement src/http/http_response.h and src/http/http_response.c"

# Then the adapter that depends on both:
Task: "Implement src/net/http_server.h and src/net/http_server.c"
```

## Implementation Strategy

### MVP First (User Stories 1 + 2)

Both P1 stories are needed for the original request. US1 alone is a network-only
checkpoint; the smallest useful demo is US1 + US2: join `BreakerMate` and see
`Hello World` at `http://192.168.4.1`.

1. Complete Setup and Foundational phases.
2. Complete US1 and validate the join flow.
3. Complete US2 and validate the page.
4. **STOP and DEMO** the working hotspot and page.
5. Then complete US3 and the Polish gates.

### Incremental Delivery

1. Setup + Foundational → build and test infrastructure ready.
2. US1 → joinable open network, addresses handed out (demo 1).
3. US2 → Hello World page, 404/HEAD/method handling (demo 2, MVP complete).
4. US3 → deadlines, reconnect, restart, soak, failure LED (demo 3).
5. Polish → CI, docs, resource budget, final quickstart pass.

### Parallel Team Strategy

1. One developer completes Setup and Foundational.
2. Then: Developer A takes US1, Developer B takes US2's pure parser/builder and
   tests, Developer C prepares the US3 verification script.
3. Integrate after T016, then run US3 and Polish together.

## Notes

- `[P]` tasks touch different files and have no incomplete-task dependency.
- Third-party code in `lib/dhcpserver/` is excluded from formatting and analysis.
- The constitution's warning gate is part of every build task; never suppress a
  warning to pass.
- Commit after each task or logical group and keep the spec/plan in sync.

## Deferred On-Target Validation

No Pico 2 W was attached during implementation, so T011, T018, T022, and T027
remain unchecked. The host-testable behaviour, formatting, static analysis, and a
clean firmware build all pass locally. When hardware is available:

1. Flash `build/BreakerMate.uf2` and run checks 1-14 in
   `specs/001-wifi-hotspot-hello-page/quickstart.md`.
2. Run `./scripts/verify_hotspot.sh` after joining `BreakerMate`.
3. Build with `-DBREAKERMATE_FORCE_AP_FAILURE=ON` to confirm the failure LED.
4. Check off T011, T018, T022, and T027 with the observed SSID, client address,
   gateway, and timings recorded here.

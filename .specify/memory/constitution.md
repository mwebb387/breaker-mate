<!--
Sync Impact Report
==================
Version change: none (unratified template) -> 1.0.0
Modified principles: n/a (initial adoption)
Added sections:
  - Core Principles I-V
  - Embedded Platform Constraints
  - Development Workflow & Quality Gates
  - Governance
Removed sections: none
Templates requiring updates: none (dependent templates read this file at runtime)
Deferred TODOs: none
-->

# BreakerMate Constitution

BreakerMate is firmware for the Raspberry Pi Pico 2 W (RP2350, dual-core, 520 KB SRAM,
4 MB flash, CYW43439 wireless) written in C11 against the Pico SDK. This constitution
governs how that firmware is written, reviewed, and maintained. Every principle is
declarative and must be enforceable in review.

## Core Principles

### I. Clarity Over Cleverness

Firmware outlives the person who wrote it; readability is a functional requirement.

- Every file, function, type, and macro MUST have a single, stated purpose in its name.
- Functions MUST fit on one screen (target <= 50 lines) and take <= 5 parameters; beyond
  that, introduce a documented struct or split the function.
- Nesting MUST NOT exceed three levels; use early returns and guard clauses.
- Control flow MUST be explicit. Macros MUST NOT hide branches, loops, returns, or
  side effects. Object-like constants are preferred over function-like macros; use
  `static inline` functions when behavior is needed.
- Types MUST be explicit and fixed-width from `<stdint.h>`/`<stdbool.h>` for anything
  crossing a module boundary; `int` is acceptable only for local arithmetic.
- `const` correctness MUST be applied to pointer parameters and read-only globals.
- Compiler warnings MUST NOT be suppressed to make code "work"; fix the cause or
  document a narrowly scoped, reviewed exception.

**Rationale**: Embedded defects are expensive to reproduce and diagnose on target.
Readable code is the cheapest defect-prevention tool available.

### II. Modular Boundaries with Narrow Interfaces

Hardware coupling is the main source of untestable firmware; it MUST be quarantined.

- Each module MUST expose a single public header (`foo.h`) and keep everything else
  `static` or in `foo_internal.h`. Internal symbols MUST NOT leak.
- Headers MUST be self-contained: they compile alone, include what they use, and use
  include guards or `#pragma once`.
- Hardware access (GPIO, I2C, SPI, ADC, timers, Wi-Fi) MUST be reached through a
  thin driver/abstraction layer that the application logic depends on. Application
  modules MUST NOT call Pico SDK hardware APIs directly.
- Peripheral drivers MUST accept their dependencies (bus handles, config, callbacks)
  as parameters rather than reading hidden globals, so host-side tests can substitute
  fakes. Global mutable state MUST be minimized and justified.
- Shared data crossing cores, ISRs, or the network MUST have a single documented
  owner and a documented synchronization strategy (queue, mutex, atomic, or critical
  section). Ad-hoc `volatile` flags MUST NOT be used as synchronization.
- Public APIs MUST be stable within a minor version; breaking changes require the
  governance process below.

**Rationale**: Narrow, injected interfaces let most logic be compiled and tested on
the host without hardware, and let drivers be replaced when the board changes.

### III. Verified by Tests and Static Analysis (NON-NEGOTIABLE)

A feature is not complete because it compiles and runs once on a desk.

- The build MUST be warning-clean with `-Wall -Wextra -Werror` (plus
  `-Wshadow -Wconversion` where practical). A warning-free build is a merge gate.
- Static analysis (`clang-tidy` and/or `cppcheck`) MUST run in CI and MUST be clean
  for new or changed code, or every finding MUST be justified in review.
- Non-hardware logic (parsing, state machines, protocol framing, calculations,
  validation) MUST be unit-tested on the host with a native compiler. Tests MUST be
  deterministic, isolated, and runnable with a single documented command.
- Every bug fix MUST add a regression test when the code path is host-testable.
- Hardware-dependent behavior MUST have a documented on-target verification
  procedure (steps, expected result) that a second person can execute.
- Tests MUST NOT be deleted or weakened to make a change pass; test changes are
  reviewed with the same rigor as production code.

**Rationale**: Host tests and static analysis catch the majority of defects before
they consume scarce on-target debugging time.

### IV. Deterministic Resource Discipline

The target has fixed memory and must run indefinitely without degrading.

- Dynamic allocation MUST NOT occur after initialization. Prefer static or
  caller-provided buffers. Any heap use MUST be justified, bounded, and documented.
- Buffers MUST be explicitly bounded; APIs that write to caller buffers MUST take a
  length and MUST report truncation. Unbounded `strcpy`, `sprintf`, and friends are
  prohibited in favor of bounded equivalents with checked results.
- Stack usage MUST fit the configured per-core stack budget; large buffers MUST be
  `static` or global, never stack-allocated. Stack sizes MUST be documented in the
  build configuration.
- Every fallible call (SDK, I/O, allocation, parse) MUST have its return value
  checked or explicitly, visibly discarded with a comment explaining why it is safe.
- Loops in the main path MUST make progress; blocking waits MUST have a documented
  timeout and a defined failure behavior. Watchdog and recovery behavior MUST be
  documented for long-running operations.
- ISRs MUST be short, non-blocking, and delegate work to the main loop or a queue.
  Shared state rules from Principle II apply without exception.
- New features MUST state their flash, RAM, and CPU-budget impact in the plan; a
  feature that cannot fit within budget MUST be redesigned, not squeezed in.

**Rationale**: Firmware that leaks, overflows, or blocks will fail in the field where
it cannot be debugged.

### V. Documentation, Style, and Traceability

Maintainability depends on consistent, recorded decisions.

- Formatting MUST be automated (`clang-format` with a committed `.clang-format`);
  reviews MUST NOT debate style. Naming MUST follow one documented convention across
  the codebase (`snake_case` functions/variables, `UPPER_SNAKE_CASE` macros,
  `*_t` typedefs, module prefix on public symbols).
- Every public function, type, and module MUST have a header comment stating purpose,
  parameters, return values, ownership/lifetime rules, and error behavior. Comments
  MUST explain *why*, not restate *what*.
- Non-obvious design decisions, hardware constraints, timing assumptions, and
  workarounds MUST be captured in the spec or a nearby `NOTE:` comment with the
  reason and the conditions under which it can be removed.
- Changes MUST be small and reviewable; commits MUST have a clear message describing
  behavior change and rationale.
- User-visible behavior changes MUST update the relevant spec, README, or changelog
  in the same change.
- Dead code, commented-out blocks, and unused configuration MUST be deleted, not kept
  "for later". Version control is the archive.

**Rationale**: Consistent style and recorded rationale let a new maintainer change
the firmware safely without reverse-engineering intent.

## Embedded Platform Constraints

- Language: C11, compiled with the Pico SDK 2.3.1 toolchain (GCC 15_2_Rel1) for
  `PICO_BOARD=pico2_w`. C++ MUST NOT be introduced without a constitution amendment.
- The generated CMake block in `CMakeLists.txt` MUST NOT be edited; project changes
  go below it and are kept reproducible from a clean build directory.
- Builds MUST fail on warning regression. Release builds MUST be reproducible from
  the committed tree plus the pinned SDK, and MUST record the firmware version
  (`pico_set_program_version`).
- Logging/telemetry MUST be behind a compile-time level and MUST NOT block the main
  loop in release builds. Debug output MUST NOT be the only observability mechanism.
- Secrets (Wi-Fi credentials, keys) MUST NOT be committed or baked into source;
  they belong in untracked configuration or provisioning flows.
- Electrical safety: code MUST NOT drive pins or peripherals in ways that exceed the
  documented limits of the board or attached hardware; such limits MUST be stated in
  the driver header.

## Development Workflow & Quality Gates

Work proceeds through Spec Kit: specify, plan, tasks, implement. Each stage inherits
these gates.

1. **Before implementation**: the plan MUST name the modules, their interfaces, host
   tests, and resource budget impact (Principle IV).
2. **During implementation**: code is written to the gates in Principles I, II, and V;
   tests accompany host-testable logic (Principle III).
3. **Before review**: clean build with `-Werror`, static analysis clean, host tests
   passing, and on-target verification steps documented.
4. **Review**: the reviewer MUST verify the checklist above and MUST reject changes
   that bypass a gate without recorded justification. Complexity MUST be justified;
   the simpler design wins when trade-offs are otherwise equal.
5. **Before release**: full clean build, on-target smoke test, version recorded, and
   changelog updated.

## Governance

This constitution supersedes conflicting local conventions and ad-hoc practice.

- **Amendments**: proposed as a documented change to this file, stating the principle
  affected, the reason, and the migration impact on existing code. Amendments require
  maintainer approval before merge.
- **Versioning**: semantic versioning of this document. MAJOR for principle removal
  or redefinition, MINOR for a new principle or materially expanded guidance, PATCH
  for clarification or wording. The version line below is authoritative.
- **Compliance**: every plan, task list, and review MUST check compliance with these
  principles. A deviation MUST be recorded as a justified exception in the plan or
  review, with an owner and a removal condition.
- **Conflict resolution**: when principles conflict under a deadline, the resolution
  and the accepted debt MUST be written down; undocumented debt is not permitted.
- **Review cadence**: this constitution is reviewed when a new board revision, major
  dependency update, or repeated class of defect appears.

**Version**: 1.0.0 | **Ratified**: 2026-12-03 | **Last Amended**: 2026-12-03

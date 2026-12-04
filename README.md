# BreakerMate

BreakerMate turns a Raspberry Pi Pico 2 W into a small, open Wi-Fi hotspot that
serves a static "Hello World" page. Power the board, join the `BreakerMate`
network from a phone or laptop, and open <http://192.168.4.1>.

This is a demonstration device, not a secure access point.

## What it does

- Broadcasts an **open** Wi-Fi network named `BreakerMate` (no password).
- Runs a DHCP server that hands out addresses from `192.168.4.2` upward.
- Listens on TCP port 80 at `192.168.4.1` and serves a small HTML page.
- Answers `GET` and `HEAD` for `/`, returns `404` for other paths, and `405`
  with `Allow: GET, HEAD` for unsupported methods.
- Closes every connection after one request and limits clients to four
  simultaneous connections.
- Uses the onboard LED to show whether the access point started, and a USB
  serial console for detailed startup and request logs.

## Security warning

The network is open by design: anyone within radio range can join it and reach
the page. Do not use this firmware on a network that carries private data, and
do not treat it as a production access point. There is no HTTPS, authentication,
or persistent configuration.

## Hardware and software

| Item | Value |
|------|-------|
| Board | Raspberry Pi Pico 2 W (`pico2_w`) |
| SDK | Raspberry Pi Pico SDK 2.3.1 |
| Language | C11 |
| Network stack | lwIP in `NO_SYS`/poll mode |
| Default address | `192.168.4.1/24` |
| Default SSID | `BreakerMate` |

## Build

Install the Pico SDK and toolchain, then point CMake at them:

```sh
export PICO_SDK_PATH="$HOME/.pico-sdk/sdk/2.3.1"
cmake -S . -B build -G Ninja
cmake --build build
```

The flashable image is `build/BreakerMate.uf2`. Hold `BOOTSEL` while plugging in
the board, then copy the file to the mounted `RP2350` drive.

### Configuration overrides

The defaults can be changed at configure time. Each value is compiled into the
firmware; there is no runtime settings page.

```sh
cmake -S . -B build \
  -DBREAKERMATE_SSID="BreakerMate" \
  -DBREAKERMATE_AP_ADDRESS="192.168.4.1" \
  -DBREAKERMATE_HTTP_PORT=80 \
  -DBREAKERMATE_DHCP_FIRST_LEASE=2 \
  -DBREAKERMATE_DHCP_LEASE_COUNT=8
```

| Cache variable | Default | Meaning |
|----------------|---------|---------|
| `BREAKERMATE_SSID` | `BreakerMate` | Open-network name, at most 32 bytes |
| `BREAKERMATE_AP_ADDRESS` | `192.168.4.1` | Access-point IPv4 address |
| `BREAKERMATE_HTTP_PORT` | `80` | HTTP listening port |
| `BREAKERMATE_DHCP_FIRST_LEASE` | `2` | Last octet of the first lease |
| `BREAKERMATE_DHCP_LEASE_COUNT` | `8` | Number of DHCP leases |
| `BREAKERMATE_FORCE_AP_FAILURE` | `OFF` | Test-only AP startup failure |

If the address is outside a private range, or the lease range overflows the
subnet, the board reports the configuration failure through the LED and keeps
retrying instead of serving traffic.

## Host tests

The HTTP parser and response builder have no Pico SDK or lwIP dependencies, so
they build and run on the development machine:

```sh
cmake -S tests -B build-host
cmake --build build-host
ctest --test-dir build-host --output-on-failure
```

The tests use only a C11 compiler and CMake.

## Serial log

The firmware exposes a USB CDC serial console. It logs the radio startup, AP
state, DHCP range, every HTTP client and request, timeouts, and a status line
every 30 seconds. This is the fastest way to see why the network or page is not
working.

Open the port after plugging the board in. The device name varies by OS:

| OS | Port |
|----|------|
| macOS | `/dev/tty.usbmodem*` |
| Linux | `/dev/ttyACM*` |
| Windows | a `COM` port in Device Manager |

```sh
# macOS (replace with the port that appears)
screen /dev/tty.usbmodem1101 115200

# Linux
screen /dev/ttyACM0 115200

# Exit screen with Ctrl-A then K
```

`picocom`, `minicom`, and the Arduino/VS Code serial monitors also work. The
baud rate is ignored by USB CDC but is conventionally set to 115200.

Boot output looks like this when everything works:

```text
[info] BreakerMate starting
[info] initialising CYW43 radio
[info] CYW43 radio ready
[info] status LED ready
[info] access-point start: ok
[info] enabling open access point 'BreakerMate'
[info] DHCP server handing out 8 lease(s) from .2
[info] access point 'BreakerMate' is up at 192.168.4.1
[info] HTTP server listening on port 80
[info] ready: join Wi-Fi 'BreakerMate' and open the device address
```

If the radio or access point cannot start, the log says which step failed and
the retry is attempted every 2 seconds.

## Verify a running board

After joining the network, run the smoke test from the repository root:

```sh
./scripts/verify_hotspot.sh
```

It checks the root page, a 100-request reload loop, a missing path, `HEAD`,
`POST`, and four parallel clients against `http://192.168.4.1`. Pass a different
base URL as the first argument if the address was changed at build time.

## LED meanings

| Pattern | Meaning |
|---------|---------|
| Solid on | Access point is up and the HTTP listener is running |
| 200 ms on / 800 ms off | Startup failure (configuration or AP setup); retries every 2 s |
| 100 ms fast blink | Fatal runtime error (the HTTP listener could not start) |

The LED is driven through the CYW43 radio, so a failure to initialize the radio
itself cannot be shown on the LED.

## Resource budget

- Main-thread stack: 4 KB, placed in `SCRATCH_Y` by the Pico SDK.
- lwIP static pools: 4 KB heap (`MEM_SIZE`), five TCP PCBs, eight packet
  buffers. No application heap allocation after initialization.
- HTTP state: four 2048-byte connection buffers plus one 512-byte response
  buffer.
- Firmware flash target: well under 1.5 MB; static RAM target: under 64 KB.

## Layout

```text
BreakerMate.c          Startup, AP retry, and poll loop
src/config/            Compile-time network configuration
src/http/              Pure host-testable request parser and response builder
src/net/               CYW43 access point and lwIP HTTP server
src/status/            Onboard LED state machine
src/lwipopts.h         Bounded lwIP configuration
lib/dhcpserver/        Vendored MIT MicroPython DHCP server
tests/                 Native unit tests
scripts/               On-target verification script
```

## Non-goals

No HTTPS, WebSockets, keep-alive, request bodies, forms, directory serving,
authentication, or configuration persistence. The page is intentionally static.

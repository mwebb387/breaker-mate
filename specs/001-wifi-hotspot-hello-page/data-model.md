# Data Model: Pico Wi-Fi Hotspot with Hello World Page

The feature has no persistent storage. All state is either compile-time
configuration, fixed-size buffers, or short-lived connection state. There is no
heap allocation by application code after initialization.

## Compile-Time Configuration

**Entity: NetworkConfig** — supplied through CMake cache variables and compiled
into the firmware.

| Field | Type | Default | Rules |
|-------|------|---------|-------|
| `ssid` | string (<= 32 bytes) | `"BreakerMate"` | Non-empty; Wi-Fi SSID length limit; not a secret |
| `ap_address` | IPv4 address | `192.168.4.1` | Private address; stable across restarts |
| `netmask` | IPv4 address | `255.255.255.0` | Defines the `192.168.4.0/24` network |
| `dhcp_first_lease` | uint8 (last octet) | `2` | Must be > 1 and leave room for `dhcp_lease_count` |
| `dhcp_lease_count` | uint8 | `8` | 1-254; must not exceed the address pool |
| `http_port` | uint16 | `80` | Fixed for this version; no TLS |

Validation: startup rejects an empty SSID, an address outside the private
ranges, or a lease range that overflows the address pool, and reports the
failure through the status LED. These are compile-time constants, so a bad value
is caught on the first boot rather than at runtime.

## HTTP Request

**Entity: HttpRequest** — the parsed form of one client request.

| Field | Type | Rules |
|-------|------|-------|
| `method` | enum: `GET`, `HEAD`, `OTHER` | Uppercase comparison; other methods are answered with `405` |
| `path` | fixed `char[64]` | Starts with `/`; query string ignored; longer paths give 404 |
| `version` | enum: `HTTP_1_0`, `HTTP_1_1`, `UNKNOWN` | Unknown versions are answered with `400` |
| `complete` | bool | True only when the header terminator was seen |

Lifecycle: created empty → bytes appended to the connection buffer → parsed once
when `\r\n\r\n` is present → consumed to build a response → discarded when the
connection closes.

Validation rules:

- The request line must contain exactly three space-separated tokens.
- The method token is at most 8 bytes; longer tokens are `OTHER`.
- The path token is copied up to 63 bytes; overflow is a parse error (`400`) so
  that a long path cannot silently alias `/`.
- A request that exceeds the 2048-byte receive buffer before the terminator is
  rejected with `431`.
- A request with no valid request line is rejected with `400`.

## HTTP Response

**Entity: HttpResponse** — a status and a static body.

| Field | Type | Rules |
|-------|------|-------|
| `status` | enum: `200`, `400`, `404`, `405`, `431` | One of the documented statuses |
| `body` | `const char *` | Points to static flash data; never NULL |
| `body_length` | size_t | 0 for responses with no body |

Derived values: `Content-Type` is always `text/html; charset=utf-8` for `200` and
`404`; `Content-Length` is the body length; `Connection: close` is always sent.
`405` responses add `Allow: GET, HEAD` and a small plain-text body.

## TCP Connection Slot

**Entity: TcpConnection** — one of four fixed slots in `src/net/http_server.c`.

| Field | Type | Rules |
|-------|------|-------|
| `state` | enum: `FREE`, `READING`, `CLOSING` | `FREE` slots may be assigned to a new client |
| `pcb` | `struct tcp_pcb *` | NULL when `FREE`; owned by the slot |
| `buffer` | `char[2048]` | Static; reused; never handed to another slot |
| `used` | size_t | 0 <= used <= 2048 |
| `deadline` | monotonic timestamp | Set on accept; a slot still `READING` after 5 s is closed |
| `remote_ip` | IPv4 address | For diagnostic logging only |

State transitions:

```text
FREE --accept--> READING --complete request--> CLOSING --sent/aborted--> FREE
READING --buffer full / parse error--> CLOSING
READING --client abort/error--> FREE
CLOSING --close/abort--> FREE
```

Rules:

- At most four slots may be `READING` or `CLOSING` at once.
- A new connection when all slots are occupied is closed immediately; existing
  slots are untouched (spec edge case: refuse extra clients gracefully).
- A slot returns to `FREE` only after `tcp_close` or `tcp_abort` and after the
  callback no longer references it.
- No slot is accessed from an interrupt or a second core; poll mode guarantees
  single-context ownership.

## DHCP Lease

**Entity: DhcpLease** — owned by the vendored `lib/dhcpserver` module.

| Field | Type | Rules |
|-------|------|-------|
| `mac` | 6 bytes | Client hardware address; identifies the lease |
| `expiry` | uint16 (minutes) | Lease lifetime managed by the library |

The lease table is static (`DHCPS_MAX_IP` = 8). Addresses are assigned from
`192.168.4.2` upward. When the table is full, new clients receive no lease until
an entry expires; the access point and existing connections are unaffected.

## Relationships

- One **NetworkConfig** produces one access point and one HTTP listener.
- One **TcpConnection** holds at most one **HttpRequest** and produces at most
  one **HttpResponse**.
- **DhcpLease** entries are independent of HTTP connections; a client may hold a
  lease without ever opening the page.

## What Is Not Modeled

No user accounts, sessions, cookies, or request bodies. `POST`, `PUT`, and other
body-bearing methods are rejected before any body is read. No configuration is
persisted; changing the SSID or address requires a rebuild.

# HTTP Contract: BreakerMate Hotspot

The device exposes exactly one network service: an HTTP/1.x server on TCP port
80 at `192.168.4.1`. There is no TLS, authentication, DNS, or other port. This
contract is the acceptance boundary for the on-target checks in
[quickstart.md](../quickstart.md).

## Listener

| Property | Value |
|----------|-------|
| Address | `192.168.4.1` |
| Port | `80` |
| Protocol | HTTP/1.0 and HTTP/1.1 over plain TCP |
| Concurrent connections | 4 |
| Requests per connection | 1 (`Connection: close`) |
| Maximum request headers | 2048 bytes including the blank line |
| Supported methods | `GET`, `HEAD` |

## Request Rules

- The request line MUST have the form `METHOD SP request-target SP HTTP-version`.
- Only the request line and the header terminator are interpreted. Header values
  (including `Host`) are ignored, but the terminator `CRLF CRLF` MUST arrive
  within the 2048-byte limit.
- The query string is removed from the request target before matching; `/?x=1`
  is treated as `/`.
- Request bodies are not read. Body-bearing methods are rejected with `405`.
- A client that sends a partial request (fewer than 2048 bytes, no terminator) is closed with
  `431` after a short read timeout (the connection is not held open forever).
- A connection that sends no bytes before the read timeout (for example a
  browser preconnect socket) is closed without a response.

## Responses

Every response includes:

```text
HTTP/1.1 <status> <reason>\r\n
Content-Type: <type>\r\n
Content-Length: <byte count of body>\r\n
Cache-Control: no-store\r\n
Connection: close\r\n
\r\n
<body>
```

`HEAD` returns the same status and headers as `GET` for the same target, with no
body.

### Routing Table

| Method | Target | Status | Body |
|--------|--------|--------|------|
| `GET` | `/` | `200 OK` | Static HTML page containing the text `Hello World` |
| `HEAD` | `/` | `200 OK` | None |
| `GET` | Any other target (including `/favicon.ico`) | `404 Not Found` | HTML not-found page |
| `HEAD` | Any other target | `404 Not Found` | None |
| Any | Any | `405 Method Not Allowed` with `Allow: GET, HEAD` | Short plain-text message |
| Malformed request line | Any | `400 Bad Request` | Short plain-text message |
| Missing terminator within 2048 bytes | Any | `431 Request Header Fields Too Large` | Short plain-text message |

### `200 OK` Example

```text
HTTP/1.1 200 OK\r\n
Content-Type: text/html; charset=utf-8\r\n
Content-Length: 137\r\n
Cache-Control: no-store\r\n
Connection: close\r\n
\r\n
<!doctype html>
<html lang="en">
<head><meta charset="utf-8"><title>BreakerMate</title></head>
<body><h1>Hello World</h1></body>
</html>
```

The exact byte count is computed from the served body; the body above is
illustrative. The only required visible text is `Hello World`.

### `404 Not Found` Example

```text
HTTP/1.1 404 Not Found\r\n
Content-Type: text/html; charset=utf-8\r\n
Content-Length: 137\r\n
Cache-Control: no-store\r\n
Connection: close\r\n
\r\n
<!doctype html>
<html lang="en">
<head><meta charset="utf-8"><title>Not Found</title></head>
<body><h1>404 Not Found</h1></body>
</html>
```

### `405 Method Not Allowed` Example

```text
HTTP/1.1 405 Method Not Allowed\r\n
Content-Type: text/plain; charset=utf-8\r\n
Content-Length: 19\r\n
Allow: GET, HEAD\r\n
Cache-Control: no-store\r\n
Connection: close\r\n
\r\n
Method Not Allowed\n
```

## Non-Goals

- No HTTPS, HTTP/2, WebSockets, or keep-alive.
- No request bodies, forms, uploads, or query parameters.
- No directory serving, redirects, or content negotiation.
- No authentication; the network is open in this version.
- No `Server` or date headers; responses stay deterministic and small.

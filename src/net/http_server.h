#ifndef BREAKERMATE_NET_HTTP_SERVER_H
#define BREAKERMATE_NET_HTTP_SERVER_H

#include <stdbool.h>

/*
 * Minimal HTTP/1.x server on the lwIP raw TCP API.
 *
 * The listener accepts at most four simultaneous connections. Each connection
 * has a static 512-byte receive buffer and a five-second deadline for the
 * complete header block. Exactly one request is served per connection; the
 * server always sends Connection: close.
 *
 * All functions must be called from the same context that drives
 * cyw43_arch_poll(); no locking is used or required.
 */

/* Start listening on the configured HTTP port. Returns false on failure. */
bool http_server_start(void);

/* Stop listening and abort every active connection. */
void http_server_stop(void);

/* Close connections that exceeded the header deadline. Call each main loop. */
void http_server_tick(void);

/* Number of connection slots currently in use (0 to 4). */
unsigned http_server_active_connections(void);

#endif

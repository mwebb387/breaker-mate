#include "net/http_server.h"

#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "lwip/err.h"
#include "lwip/ip_addr.h"
#include "lwip/pbuf.h"
#include "lwip/tcp.h"
#include "pico/time.h"

#include "config/network_config.h"
#include "http/http_request.h"
#include "http/http_response.h"
#include "log/log.h"

#define HTTP_SERVER_MAX_CONNECTIONS 4
#define HTTP_SERVER_REQUEST_CAPACITY 2048
#define HTTP_SERVER_RESPONSE_CAPACITY 512
#define HTTP_SERVER_HEADER_TIMEOUT_MS 5000
#define HTTP_SERVER_LISTEN_BACKLOG 4

typedef enum {
    CONNECTION_FREE = 0,
    CONNECTION_READING,
    CONNECTION_CLOSING,
} connection_state_t;

typedef struct {
    connection_state_t state;
    struct tcp_pcb *pcb;
    char buffer[HTTP_SERVER_REQUEST_CAPACITY];
    size_t used;
    absolute_time_t deadline;
    ip_addr_t remote_ip;
} http_connection_t;

static http_connection_t s_connections[HTTP_SERVER_MAX_CONNECTIONS];
static struct tcp_pcb *s_listener;
static char s_response_buffer[HTTP_SERVER_RESPONSE_CAPACITY];

static err_t server_accept(void *arg, struct tcp_pcb *new_pcb, err_t err);
static err_t connection_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err);
static void connection_error(void *arg, err_t err);

static const char *method_name(http_method_t method) {
    switch (method) {
    case HTTP_METHOD_GET:
        return "GET";
    case HTTP_METHOD_HEAD:
        return "HEAD";
    default:
        return "OTHER";
    }
}

static http_connection_t *connection_allocate(void) {
    for (size_t i = 0u; i < HTTP_SERVER_MAX_CONNECTIONS; ++i) {
        if (s_connections[i].state == CONNECTION_FREE) {
            return &s_connections[i];
        }
    }
    return NULL;
}

static void connection_reset(http_connection_t *conn) {
    conn->state = CONNECTION_FREE;
    conn->pcb = NULL;
    conn->used = 0u;
}

static void connection_detach_callbacks(struct tcp_pcb *pcb) {
    tcp_arg(pcb, NULL);
    tcp_recv(pcb, NULL);
    tcp_err(pcb, NULL);
    tcp_poll(pcb, NULL, 0);
    tcp_sent(pcb, NULL);
}

/* Close gracefully. Returns true when the pcb had to be aborted instead. */
static bool connection_finish(http_connection_t *conn) {
    struct tcp_pcb *pcb = conn->pcb;
    connection_reset(conn);
    if (pcb == NULL) {
        return false;
    }

    connection_detach_callbacks(pcb);
    if (tcp_close(pcb) != ERR_OK) {
        tcp_abort(pcb);
        return true;
    }
    return false;
}

/* Abort immediately. Returns true because the pcb is always aborted. */
static bool connection_abort(http_connection_t *conn) {
    struct tcp_pcb *pcb = conn->pcb;
    connection_reset(conn);
    if (pcb != NULL) {
        connection_detach_callbacks(pcb);
        tcp_abort(pcb);
    }
    return true;
}

static bool connection_send(http_connection_t *conn, const char *data, size_t length) {
    if (conn->pcb == NULL || length == 0u || length > 0xffffu) {
        return false;
    }

    err_t err = tcp_write(conn->pcb, data, (u16_t)length, TCP_WRITE_FLAG_COPY);
    if (err != ERR_OK) {
        return false;
    }
    return tcp_output(conn->pcb) == ERR_OK;
}

/* Send one response and release the connection. Returns true if aborted. */
static bool connection_respond(http_connection_t *conn, const http_response_t *response,
                               bool include_body) {
    size_t length =
        http_response_format(response, include_body, s_response_buffer, sizeof(s_response_buffer));
    if (length == 0u || !connection_send(conn, s_response_buffer, length)) {
        return connection_abort(conn);
    }
    return connection_finish(conn);
}

static err_t server_accept(void *arg, struct tcp_pcb *new_pcb, err_t err) {
    (void)arg;

    if (err != ERR_OK || new_pcb == NULL) {
        if (new_pcb != NULL) {
            tcp_abort(new_pcb);
        }
        return ERR_ABRT;
    }

    http_connection_t *conn = connection_allocate();
    if (conn == NULL) {
        log_warn("no free HTTP connection slot; rejecting %s", ipaddr_ntoa(&new_pcb->remote_ip));
        tcp_abort(new_pcb);
        return ERR_ABRT;
    }

    log_info("HTTP client connected: %s", ipaddr_ntoa(&new_pcb->remote_ip));

    conn->state = CONNECTION_READING;
    conn->pcb = new_pcb;
    conn->used = 0u;
    conn->deadline = make_timeout_time_ms(HTTP_SERVER_HEADER_TIMEOUT_MS);
    ip_addr_copy(conn->remote_ip, new_pcb->remote_ip);

    tcp_arg(new_pcb, conn);
    tcp_recv(new_pcb, connection_recv);
    tcp_err(new_pcb, connection_error);
    tcp_nagle_disable(new_pcb);

    return ERR_OK;
}

static err_t connection_recv(void *arg, struct tcp_pcb *pcb, struct pbuf *p, err_t err) {
    http_connection_t *conn = arg;
    if (conn == NULL) {
        if (p != NULL) {
            pbuf_free(p);
        }
        return ERR_OK;
    }
    if (err != ERR_OK) {
        if (p != NULL) {
            pbuf_free(p);
        }
        connection_abort(conn);
        return ERR_ABRT;
    }
    if (p == NULL) {
        return connection_finish(conn) ? ERR_ABRT : ERR_OK;
    }

    for (const struct pbuf *q = p; q != NULL; q = q->next) {
        size_t remaining = HTTP_SERVER_REQUEST_CAPACITY - conn->used;
        size_t chunk = q->len;
        if (chunk > remaining) {
            chunk = remaining;
        }
        if (chunk > 0u) {
            memcpy(&conn->buffer[conn->used], q->payload, chunk);
            conn->used += chunk;
        }
    }

    tcp_recved(pcb, p->tot_len);
    pbuf_free(p);

    http_request_t request;
    http_parse_result_t result =
        http_request_parse(&request, conn->buffer, conn->used, sizeof(conn->buffer));
    http_response_t response;

    switch (result) {
    case HTTP_PARSE_INCOMPLETE:
        return ERR_OK;
    case HTTP_PARSE_TOO_LARGE:
        log_warn("request headers exceeded the buffer; responding 431");
        http_response_for_status(HTTP_STATUS_HEADERS_TOO_LARGE, &response);
        break;
    case HTTP_PARSE_BAD_REQUEST:
        log_warn("malformed request; responding 400");
        http_response_for_status(HTTP_STATUS_BAD_REQUEST, &response);
        break;
    case HTTP_PARSE_OK:
        http_response_for_request(&request, &response);
        log_info("%s %s -> %d", method_name(request.method), request.path, (int)response.status);
        break;
    default:
        http_response_for_status(HTTP_STATUS_BAD_REQUEST, &response);
        break;
    }

    bool include_body = !(result == HTTP_PARSE_OK && request.method == HTTP_METHOD_HEAD);
    return connection_respond(conn, &response, include_body) ? ERR_ABRT : ERR_OK;
}

static void connection_error(void *arg, err_t err) {
    http_connection_t *conn = arg;
    if (conn == NULL) {
        return;
    }

    log_warn("HTTP connection error (%d); releasing slot", (int)err);

    // lwIP invokes this callback while the pcb is being torn down. Do not touch
    // the pcb here; only make the slot reusable.
    connection_reset(conn);
}

bool http_server_start(void) {
    if (s_listener != NULL) {
        return true;
    }

    struct tcp_pcb *pcb = tcp_new();
    if (pcb == NULL) {
        log_error("HTTP server: no TCP PCB available");
        return false;
    }

    if (tcp_bind(pcb, IP_ANY_TYPE, NetworkConfig.http_port) != ERR_OK) {
        log_error("HTTP server: cannot bind port %u", (unsigned)NetworkConfig.http_port);
        tcp_close(pcb);
        return false;
    }

    struct tcp_pcb *listener = tcp_listen_with_backlog(pcb, HTTP_SERVER_LISTEN_BACKLOG);
    if (listener == NULL) {
        log_error("HTTP server: listen failed");
        tcp_close(pcb);
        return false;
    }

    tcp_accept(listener, server_accept);
    s_listener = listener;
    log_info("HTTP server listening on port %u", (unsigned)NetworkConfig.http_port);
    return true;
}

void http_server_stop(void) {
    for (size_t i = 0u; i < HTTP_SERVER_MAX_CONNECTIONS; ++i) {
        if (s_connections[i].state != CONNECTION_FREE) {
            (void)connection_abort(&s_connections[i]);
        }
    }

    if (s_listener != NULL) {
        tcp_close(s_listener);
        s_listener = NULL;
    }
    log_info("HTTP server stopped");
}

void http_server_tick(void) {
    for (size_t i = 0u; i < HTTP_SERVER_MAX_CONNECTIONS; ++i) {
        http_connection_t *conn = &s_connections[i];
        if (conn->state != CONNECTION_READING || !time_reached(conn->deadline)) {
            continue;
        }

        if (conn->used == 0u) {
            // Browsers open speculative (preconnect) sockets and may send a
            // request on them later. Answering an idle socket would hand that
            // later request a stale error, so close it without a response.
            log_info("idle connection timed out; closing without response");
            (void)connection_finish(conn);
            continue;
        }

        log_warn("request deadline expired; closing connection");
        http_response_t response;
        http_response_for_status(HTTP_STATUS_HEADERS_TOO_LARGE, &response);
        (void)connection_respond(conn, &response, true);
    }
}

unsigned http_server_active_connections(void) {
    unsigned active = 0u;
    for (size_t i = 0u; i < HTTP_SERVER_MAX_CONNECTIONS; ++i) {
        if (s_connections[i].state != CONNECTION_FREE) {
            ++active;
        }
    }
    return active;
}

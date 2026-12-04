#ifndef BREAKERMATE_HTTP_HTTP_REQUEST_H
#define BREAKERMATE_HTTP_HTTP_REQUEST_H

#include <stdbool.h>
#include <stddef.h>

/*
 * Pure HTTP request-line parser.
 *
 * This module deliberately has no Pico SDK or lwIP dependencies so it can be
 * compiled and tested on the host. It interprets only the request line; the
 * caller is responsible for detecting the header terminator and enforcing the
 * receive-buffer limit.
 */

#define HTTP_PATH_MAX 64

typedef enum {
    HTTP_METHOD_GET,
    HTTP_METHOD_HEAD,
    HTTP_METHOD_OTHER,
} http_method_t;

typedef enum {
    HTTP_VERSION_1_0,
    HTTP_VERSION_1_1,
    HTTP_VERSION_UNKNOWN,
} http_version_t;

typedef enum {
    HTTP_PARSE_OK = 0,
    HTTP_PARSE_INCOMPLETE,
    HTTP_PARSE_BAD_REQUEST,
    HTTP_PARSE_TOO_LARGE,
} http_parse_result_t;

typedef struct {
    http_method_t method;
    char path[HTTP_PATH_MAX];
    http_version_t version;
    bool complete;
} http_request_t;

/* Reset a request to its empty state. */
void http_request_init(http_request_t *request);

/*
 * Parse a request from `data`.
 *
 * Returns INCOMPLETE while no header terminator is present and the buffer is
 * not full, TOO_LARGE when `length` reaches `capacity` without a terminator,
 * BAD_REQUEST for a malformed request line or an unsupported HTTP version, and
 * OK when the request was parsed. `request` is reset on every call.
 */
http_parse_result_t http_request_parse(http_request_t *request, const char *data, size_t length,
                                       size_t capacity);

#endif

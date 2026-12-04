#ifndef BREAKERMATE_HTTP_HTTP_RESPONSE_H
#define BREAKERMATE_HTTP_HTTP_RESPONSE_H

#include <stdbool.h>
#include <stddef.h>

#include "http/http_request.h"

/*
 * Pure HTTP response selection and formatting.
 *
 * Like the request parser this module is free of Pico SDK and lwIP headers.
 * Every response body is a static string; the caller supplies the output
 * buffer and its capacity, and truncation is reported as a zero-length result.
 */

typedef enum {
    HTTP_STATUS_OK = 200,
    HTTP_STATUS_BAD_REQUEST = 400,
    HTTP_STATUS_NOT_FOUND = 404,
    HTTP_STATUS_METHOD_NOT_ALLOWED = 405,
    HTTP_STATUS_HEADERS_TOO_LARGE = 431,
} http_status_t;

typedef struct {
    http_status_t status;
    const char *body;
    size_t body_length;
} http_response_t;

/* Select the static response for a status code. */
void http_response_for_status(http_status_t status, http_response_t *response);

/* Select the response described by the HTTP contract for a parsed request. */
void http_response_for_request(const http_request_t *request, http_response_t *response);

/*
 * Format the status line, headers, and (when requested) the body into `buffer`.
 * For HEAD requests pass include_body as false: Content-Length still reports the
 * body length that GET would return. Returns the number of bytes written, or 0
 * if the buffer is too small.
 */
size_t http_response_format(const http_response_t *response, bool include_body, char *buffer,
                            size_t capacity);

#endif

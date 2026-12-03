#include "http/http_response.h"

#include <stdio.h>
#include <string.h>

static const char HELLO_WORLD_BODY[] =
    "<!doctype html>\n"
    "<html lang=\"en\">\n"
    "<head><meta charset=\"utf-8\"><title>BreakerMate</title></head>\n"
    "<body><h1>Hello World</h1></body>\n"
    "</html>\n";

static const char NOT_FOUND_BODY[] =
    "<!doctype html>\n"
    "<html lang=\"en\">\n"
    "<head><meta charset=\"utf-8\"><title>Not Found</title></head>\n"
    "<body><h1>404 Not Found</h1></body>\n"
    "</html>\n";

static const char BAD_REQUEST_BODY[] = "Bad Request\n";
static const char METHOD_NOT_ALLOWED_BODY[] = "Method Not Allowed\n";
static const char HEADERS_TOO_LARGE_BODY[] = "Request Header Fields Too Large\n";

static const char *status_reason(http_status_t status) {
    switch (status) {
    case HTTP_STATUS_OK:
        return "OK";
    case HTTP_STATUS_BAD_REQUEST:
        return "Bad Request";
    case HTTP_STATUS_NOT_FOUND:
        return "Not Found";
    case HTTP_STATUS_METHOD_NOT_ALLOWED:
        return "Method Not Allowed";
    case HTTP_STATUS_HEADERS_TOO_LARGE:
        return "Request Header Fields Too Large";
    default:
        return "Bad Request";
    }
}

static const char *content_type(http_status_t status) {
    switch (status) {
    case HTTP_STATUS_OK:
    case HTTP_STATUS_NOT_FOUND:
        return "text/html; charset=utf-8";
    default:
        return "text/plain; charset=utf-8";
    }
}

void http_response_for_status(http_status_t status, http_response_t *response) {
    const char *body = BAD_REQUEST_BODY;
    size_t body_length = sizeof(BAD_REQUEST_BODY) - 1u;

    switch (status) {
    case HTTP_STATUS_OK:
        body = HELLO_WORLD_BODY;
        body_length = sizeof(HELLO_WORLD_BODY) - 1u;
        break;
    case HTTP_STATUS_NOT_FOUND:
        body = NOT_FOUND_BODY;
        body_length = sizeof(NOT_FOUND_BODY) - 1u;
        break;
    case HTTP_STATUS_METHOD_NOT_ALLOWED:
        body = METHOD_NOT_ALLOWED_BODY;
        body_length = sizeof(METHOD_NOT_ALLOWED_BODY) - 1u;
        break;
    case HTTP_STATUS_HEADERS_TOO_LARGE:
        body = HEADERS_TOO_LARGE_BODY;
        body_length = sizeof(HEADERS_TOO_LARGE_BODY) - 1u;
        break;
    case HTTP_STATUS_BAD_REQUEST:
    default:
        status = HTTP_STATUS_BAD_REQUEST;
        break;
    }

    response->status = status;
    response->body = body;
    response->body_length = body_length;
}

void http_response_for_request(const http_request_t *request, http_response_t *response) {
    if (request == NULL || !request->complete || request->version == HTTP_VERSION_UNKNOWN) {
        http_response_for_status(HTTP_STATUS_BAD_REQUEST, response);
        return;
    }
    if (request->method == HTTP_METHOD_OTHER) {
        http_response_for_status(HTTP_STATUS_METHOD_NOT_ALLOWED, response);
        return;
    }
    if (strcmp(request->path, "/") == 0) {
        http_response_for_status(HTTP_STATUS_OK, response);
        return;
    }
    http_response_for_status(HTTP_STATUS_NOT_FOUND, response);
}

size_t http_response_format(const http_response_t *response, bool include_body, char *buffer,
                            size_t capacity) {
    if (response == NULL || buffer == NULL || capacity == 0u) {
        return 0u;
    }

    const char *allow =
        (response->status == HTTP_STATUS_METHOD_NOT_ALLOWED) ? "Allow: GET, HEAD\r\n" : "";

    int written = snprintf(buffer, capacity,
                           "HTTP/1.1 %d %s\r\n"
                           "Content-Type: %s\r\n"
                           "Content-Length: %zu\r\n"
                           "%s"
                           "Cache-Control: no-store\r\n"
                           "Connection: close\r\n"
                           "\r\n",
                           (int)response->status, status_reason(response->status),
                           content_type(response->status), response->body_length, allow);
    if (written < 0) {
        return 0u;
    }

    size_t header_length = (size_t)written;
    if (header_length >= capacity) {
        return 0u;
    }
    if (!include_body) {
        return header_length;
    }
    if (response->body == NULL || response->body_length > capacity - header_length) {
        return 0u;
    }

    memcpy(buffer + header_length, response->body, response->body_length);
    return header_length + response->body_length;
}

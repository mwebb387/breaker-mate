#include "http/http_request.h"

#include <string.h>

static bool has_header_terminator(const char *data, size_t length) {
    if (length < 4u) {
        return false;
    }
    for (size_t i = 0; i + 4u <= length; ++i) {
        if (data[i] == '\r' && data[i + 1u] == '\n' && data[i + 2u] == '\r' &&
            data[i + 3u] == '\n') {
            return true;
        }
    }
    return false;
}

static bool find_line_end(const char *data, size_t length, size_t *line_end) {
    for (size_t i = 0; i + 1u < length; ++i) {
        if (data[i] == '\r' && data[i + 1u] == '\n') {
            *line_end = i;
            return true;
        }
    }
    return false;
}

static http_method_t classify_method(const char *token, size_t length) {
    if (length == 3u && memcmp(token, "GET", 3u) == 0) {
        return HTTP_METHOD_GET;
    }
    if (length == 4u && memcmp(token, "HEAD", 4u) == 0) {
        return HTTP_METHOD_HEAD;
    }
    return HTTP_METHOD_OTHER;
}

static bool parse_request_line(http_request_t *request, const char *line, size_t length) {
    size_t pos = 0;

    size_t method_start = pos;
    while (pos < length && line[pos] != ' ') {
        ++pos;
    }
    if (pos == method_start || pos >= length) {
        return false;
    }
    request->method = classify_method(line + method_start, pos - method_start);
    ++pos;

    size_t target_start = pos;
    while (pos < length && line[pos] != ' ') {
        ++pos;
    }
    if (pos == target_start || pos >= length) {
        return false;
    }
    size_t target_length = pos - target_start;
    if (line[target_start] != '/') {
        return false;
    }

    size_t path_length = target_length;
    for (size_t i = 0; i < target_length; ++i) {
        if (line[target_start + i] == '?') {
            path_length = i;
            break;
        }
    }
    if (path_length == 0u || path_length >= HTTP_PATH_MAX) {
        return false;
    }
    memcpy(request->path, line + target_start, path_length);
    request->path[path_length] = '\0';
    ++pos;

    size_t version_length = length - pos;
    if (version_length == 8u && memcmp(line + pos, "HTTP/1.0", 8u) == 0) {
        request->version = HTTP_VERSION_1_0;
    } else if (version_length == 8u && memcmp(line + pos, "HTTP/1.1", 8u) == 0) {
        request->version = HTTP_VERSION_1_1;
    } else {
        return false;
    }

    request->complete = true;
    return true;
}

void http_request_init(http_request_t *request) {
    memset(request, 0, sizeof(*request));
    request->method = HTTP_METHOD_OTHER;
    request->version = HTTP_VERSION_UNKNOWN;
    request->complete = false;
}

http_parse_result_t http_request_parse(http_request_t *request, const char *data, size_t length,
                                       size_t capacity) {
    http_request_init(request);

    if (!has_header_terminator(data, length)) {
        if (length >= capacity) {
            return HTTP_PARSE_TOO_LARGE;
        }
        return HTTP_PARSE_INCOMPLETE;
    }

    size_t line_end = 0;
    if (!find_line_end(data, length, &line_end)) {
        return HTTP_PARSE_BAD_REQUEST;
    }
    if (!parse_request_line(request, data, line_end)) {
        return HTTP_PARSE_BAD_REQUEST;
    }

    return HTTP_PARSE_OK;
}

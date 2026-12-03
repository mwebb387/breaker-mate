#include "http/http_request.h"

#include <string.h>

#include "test_assert.h"

static http_parse_result_t parse(http_request_t *request, const char *text) {
    return http_request_parse(request, text, strlen(text), 512u);
}

static void test_valid_get(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "GET / HTTP/1.1\r\nHost: 192.168.4.1\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT(request.method == HTTP_METHOD_GET);
    TEST_ASSERT_STR_EQ(request.path, "/");
    TEST_ASSERT(request.version == HTTP_VERSION_1_1);
    TEST_ASSERT(request.complete);
}

static void test_valid_head_http_1_0(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "HEAD / HTTP/1.0\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT(request.method == HTTP_METHOD_HEAD);
    TEST_ASSERT_STR_EQ(request.path, "/");
    TEST_ASSERT(request.version == HTTP_VERSION_1_0);
    TEST_ASSERT(request.complete);
}

static void test_query_string_is_stripped(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "GET /?x=1&y=2 HTTP/1.1\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT_STR_EQ(request.path, "/");
}

static void test_query_string_only_target(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "GET /missing?x=1 HTTP/1.1\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT_STR_EQ(request.path, "/missing");
}

static void test_unsupported_method_is_other(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "POST / HTTP/1.1\r\nContent-Length: 0\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT(request.method == HTTP_METHOD_OTHER);
}

static void test_long_method_token_is_other(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "OPTIONS / HTTP/1.1\r\n\r\n") == HTTP_PARSE_OK);
    TEST_ASSERT(request.method == HTTP_METHOD_OTHER);
}

static void test_malformed_request_lines(void) {
    http_request_t request;

    TEST_ASSERT(parse(&request, "GET\r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(!request.complete);

    TEST_ASSERT(parse(&request, "GET  / HTTP/1.1\r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(parse(&request, "GET / \r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(parse(&request, "GET missing HTTP/1.1\r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(parse(&request, "GET / HTTP/2.0\r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(parse(&request, "GET / HTTP/1.1 extra\r\n\r\n") == HTTP_PARSE_BAD_REQUEST);
}

static void test_partial_request_is_incomplete(void) {
    http_request_t request;
    TEST_ASSERT(parse(&request, "GET / HTTP/1.1\r\nHost: x\r\n") == HTTP_PARSE_INCOMPLETE);
    TEST_ASSERT(!request.complete);
    TEST_ASSERT(parse(&request, "GET / HT") == HTTP_PARSE_INCOMPLETE);
}

static void test_capacity_limit_is_too_large(void) {
    char buffer[512];
    memset(buffer, 'A', sizeof(buffer));

    http_request_t request;
    TEST_ASSERT(http_request_parse(&request, buffer, sizeof(buffer), sizeof(buffer)) ==
                HTTP_PARSE_TOO_LARGE);
    TEST_ASSERT(!request.complete);
}

static void test_path_length_boundary(void) {
    char line[128];
    http_request_t request;

    /* 63 characters: the longest path that fits in HttpRequest.path. */
    memset(line, 'a', sizeof(line));
    memcpy(line, "GET /", 5u);
    memcpy(&line[67], " HTTP/1.1\r\n\r\n", 14u);
    TEST_ASSERT(parse(&request, line) == HTTP_PARSE_OK);
    TEST_ASSERT(strlen(request.path) == 63u);

    /* 64 characters: rejected instead of silently truncated. */
    memset(line, 'a', sizeof(line));
    memcpy(line, "GET /", 5u);
    memcpy(&line[68], " HTTP/1.1\r\n\r\n", 14u);
    TEST_ASSERT(parse(&request, line) == HTTP_PARSE_BAD_REQUEST);
    TEST_ASSERT(!request.complete);
}

static void test_header_terminator_inside_buffer(void) {
    http_request_t request;
    char buffer[512];
    const char *prefix = "GET / HTTP/1.1\r\n\r\n";
    memset(buffer, 'X', sizeof(buffer));
    memcpy(buffer, prefix, strlen(prefix));

    TEST_ASSERT(http_request_parse(&request, buffer, 200u, sizeof(buffer)) == HTTP_PARSE_OK);
    TEST_ASSERT_STR_EQ(request.path, "/");
}

static void test_zero_length_is_incomplete(void) {
    http_request_t request;
    TEST_ASSERT(http_request_parse(&request, NULL, 0u, 512u) == HTTP_PARSE_INCOMPLETE);
    TEST_ASSERT(!request.complete);
}

static void test_capacity_zero_is_too_large(void) {
    http_request_t request;
    TEST_ASSERT(http_request_parse(&request, "", 0u, 0u) == HTTP_PARSE_TOO_LARGE);
}

int main(void) {
    test_valid_get();
    test_valid_head_http_1_0();
    test_query_string_is_stripped();
    test_query_string_only_target();
    test_unsupported_method_is_other();
    test_long_method_token_is_other();
    test_malformed_request_lines();
    test_partial_request_is_incomplete();
    test_capacity_limit_is_too_large();
    test_path_length_boundary();
    test_header_terminator_inside_buffer();
    test_zero_length_is_incomplete();
    test_capacity_zero_is_too_large();
    return 0;
}

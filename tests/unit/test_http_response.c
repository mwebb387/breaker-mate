#include "http/http_response.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "test_assert.h"

static void test_status_200_selects_hello_world(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_OK, &response);

    TEST_ASSERT(response.status == HTTP_STATUS_OK);
    TEST_ASSERT(response.body != NULL);
    TEST_ASSERT(strstr(response.body, "Hello World") != NULL);
    TEST_ASSERT(response.body_length == strlen(response.body));
    TEST_ASSERT(response.body_length == 137u);
}

static void test_status_404_selects_not_found(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_NOT_FOUND, &response);

    TEST_ASSERT(response.status == HTTP_STATUS_NOT_FOUND);
    TEST_ASSERT(strstr(response.body, "404 Not Found") != NULL);
    TEST_ASSERT(response.body_length == 137u);
}

static void test_status_405_body(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_METHOD_NOT_ALLOWED, &response);

    TEST_ASSERT(response.status == HTTP_STATUS_METHOD_NOT_ALLOWED);
    TEST_ASSERT_STR_EQ(response.body, "Method Not Allowed\n");
    TEST_ASSERT(response.body_length == 19u);
}

static void test_status_400_and_431_have_bodies(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_BAD_REQUEST, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_BAD_REQUEST);
    TEST_ASSERT(response.body_length > 0u);

    http_response_for_status(HTTP_STATUS_HEADERS_TOO_LARGE, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_HEADERS_TOO_LARGE);
    TEST_ASSERT(response.body_length > 0u);
    TEST_ASSERT(strstr(response.body, "Too Large") != NULL);
}

static void test_get_response_format(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_OK, &response);

    char buffer[512] = {0};
    size_t length = http_response_format(&response, true, buffer, sizeof(buffer));
    TEST_ASSERT(length > 0u);
    TEST_ASSERT(length == strlen(buffer));

    TEST_ASSERT(strncmp(buffer, "HTTP/1.1 200 OK\r\n", 17u) == 0);
    TEST_ASSERT(strstr(buffer, "Content-Type: text/html; charset=utf-8\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Content-Length: 137\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Cache-Control: no-store\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Connection: close\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "\r\n\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Hello World") != NULL);
    TEST_ASSERT(strstr(buffer, "Allow:") == NULL);
}

static void test_head_omits_body_but_keeps_length(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_OK, &response);

    char buffer[512] = {0};
    size_t length = http_response_format(&response, false, buffer, sizeof(buffer));
    TEST_ASSERT(length > 0u);
    TEST_ASSERT(length == strlen(buffer));
    TEST_ASSERT(strstr(buffer, "Content-Length: 137\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Hello World") == NULL);
}

static void test_method_not_allowed_format(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_METHOD_NOT_ALLOWED, &response);

    char buffer[512] = {0};
    size_t length = http_response_format(&response, true, buffer, sizeof(buffer));
    TEST_ASSERT(length > 0u);

    TEST_ASSERT(strncmp(buffer, "HTTP/1.1 405 Method Not Allowed\r\n", 32u) == 0);
    TEST_ASSERT(strstr(buffer, "Content-Type: text/plain; charset=utf-8\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Content-Length: 19\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Allow: GET, HEAD\r\n") != NULL);
    TEST_ASSERT(strstr(buffer, "Method Not Allowed\n") != NULL);
}

static void test_format_rejects_small_buffer(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_OK, &response);

    char buffer[16];
    TEST_ASSERT(http_response_format(&response, true, buffer, sizeof(buffer)) == 0u);
    TEST_ASSERT(http_response_format(&response, false, buffer, sizeof(buffer)) == 0u);
    TEST_ASSERT(http_response_format(NULL, true, buffer, sizeof(buffer)) == 0u);
    TEST_ASSERT(http_response_format(&response, true, NULL, sizeof(buffer)) == 0u);
}

static void test_exact_fit_buffer(void) {
    http_response_t response;
    http_response_for_status(HTTP_STATUS_OK, &response);

    char reference[512];
    size_t needed = http_response_format(&response, true, reference, sizeof(reference));
    TEST_ASSERT(needed > 0u);

    char *buffer = malloc(needed);
    TEST_ASSERT(buffer != NULL);
    TEST_ASSERT(http_response_format(&response, true, buffer, needed) == needed);
    TEST_ASSERT(memcmp(buffer, reference, needed) == 0);
    free(buffer);

    buffer = malloc(needed - 1u);
    TEST_ASSERT(buffer != NULL);
    TEST_ASSERT(http_response_format(&response, true, buffer, needed - 1u) == 0u);
    free(buffer);
}

static void test_routing(void) {
    http_request_t request;
    http_response_t response;

    http_request_init(&request);
    request.method = HTTP_METHOD_GET;
    request.version = HTTP_VERSION_1_1;
    request.complete = true;
    strcpy(request.path, "/");
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_OK);

    request.method = HTTP_METHOD_HEAD;
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_OK);

    request.method = HTTP_METHOD_GET;
    strcpy(request.path, "/missing");
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_NOT_FOUND);

    request.method = HTTP_METHOD_OTHER;
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_METHOD_NOT_ALLOWED);
}

static void test_incomplete_request_is_bad_request(void) {
    http_request_t request;
    http_response_t response;

    http_request_init(&request);
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_BAD_REQUEST);

    request.method = HTTP_METHOD_GET;
    request.version = HTTP_VERSION_UNKNOWN;
    request.complete = true;
    strcpy(request.path, "/");
    http_response_for_request(&request, &response);
    TEST_ASSERT(response.status == HTTP_STATUS_BAD_REQUEST);
}

int main(void) {
    test_status_200_selects_hello_world();
    test_status_404_selects_not_found();
    test_status_405_body();
    test_status_400_and_431_have_bodies();
    test_get_response_format();
    test_head_omits_body_but_keeps_length();
    test_method_not_allowed_format();
    test_format_rejects_small_buffer();
    test_exact_fit_buffer();
    test_routing();
    test_incomplete_request_is_bad_request();
    return 0;
}

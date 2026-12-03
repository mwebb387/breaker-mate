cmake_minimum_required(VERSION 3.13)

project(BreakerMateHostTests C)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

enable_testing()

set(BREAKERMATE_SRC_DIR "${CMAKE_CURRENT_LIST_DIR}/../src")

# The HTTP core is deliberately free of Pico SDK and lwIP headers so it can be
# compiled and tested with the native compiler.
add_library(breaker_mate_http_core STATIC
        "${BREAKERMATE_SRC_DIR}/http/http_request.c"
        "${BREAKERMATE_SRC_DIR}/http/http_response.c"
)

target_include_directories(breaker_mate_http_core PUBLIC
        "${BREAKERMATE_SRC_DIR}"
)

target_compile_options(breaker_mate_http_core PRIVATE
        -Wall
        -Wextra
        -Werror
        -Wshadow
        -Wconversion
)

function(add_breaker_mate_test name source)
    add_executable(${name} "${source}")
    target_link_libraries(${name} PRIVATE breaker_mate_http_core)
    target_include_directories(${name} PRIVATE "${CMAKE_CURRENT_LIST_DIR}/support")
    target_compile_options(${name} PRIVATE
            -Wall
            -Wextra
            -Werror
            -Wshadow
            -Wconversion
    )
    add_test(NAME ${name} COMMAND ${name})
endfunction()

add_breaker_mate_test(test_http_request unit/test_http_request.c)
add_breaker_mate_test(test_http_response unit/test_http_response.c)

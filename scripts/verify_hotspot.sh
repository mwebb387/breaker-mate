#!/usr/bin/env bash
#
# Verify a running BreakerMate board.
#
# Usage: ./scripts/verify_hotspot.sh [base-url]
#
# The default base URL is http://192.168.4.1. The script exits non-zero on the
# first mismatch and cleans up its temporary files.

set -u

BASE_URL="${1:-http://192.168.4.1}"
CURL_TIMEOUT=5
TMP_DIR="$(mktemp -d "${TMPDIR:-/tmp}/breakermate.XXXXXX")"
FAILURES=0

cleanup() {
    rm -rf "${TMP_DIR}"
}
trap cleanup EXIT INT TERM

fail() {
    printf 'FAIL: %s\n' "$*" >&2
    FAILURES=$((FAILURES + 1))
}

pass() {
    printf 'ok: %s\n' "$*"
}

http_status() {
    curl -sS -o "$1" -w '%{http_code}' --max-time "${CURL_TIMEOUT}" "${BASE_URL}${2}" 2>/dev/null
}

# 1. Root page.
status="$(http_status "${TMP_DIR}/root.html" "/")"
if [ "${status}" = "200" ] && grep -q 'Hello World' "${TMP_DIR}/root.html"; then
    pass "GET / returns 200 and Hello World"
else
    fail "GET / expected 200 with Hello World, got ${status}"
fi

# 2. One hundred reloads.
reload_failed=0
for i in $(seq 1 100); do
    status="$(http_status "${TMP_DIR}/reload.html" "/")"
    if [ "${status}" != "200" ] || ! grep -q 'Hello World' "${TMP_DIR}/reload.html"; then
        reload_failed="${i}"
        break
    fi
done
if [ "${reload_failed}" -eq 0 ]; then
    pass "100 sequential reloads"
else
    fail "reload ${reload_failed} did not return the page"
fi

# 3. Missing path.
status="$(http_status "${TMP_DIR}/missing.html" "/missing")"
if [ "${status}" = "404" ] && grep -q '404 Not Found' "${TMP_DIR}/missing.html"; then
    pass "GET /missing returns 404"
else
    fail "GET /missing expected 404, got ${status}"
fi

# 4. HEAD keeps headers but omits the body.
if curl -sS -I --max-time "${CURL_TIMEOUT}" "${BASE_URL}/" >"${TMP_DIR}/head.txt" 2>/dev/null; then
    if grep -qi '^HTTP/1.1 200 OK' "${TMP_DIR}/head.txt" &&
        grep -qi '^Content-Length: 137' "${TMP_DIR}/head.txt" &&
        grep -qi '^Connection: close' "${TMP_DIR}/head.txt"; then
        pass "HEAD / returns 200 with Content-Length"
    else
        fail "HEAD / returned unexpected headers"
    fi
else
    fail "HEAD / request failed"
fi

# 5. Unsupported method.
status="$(curl -sS -o "${TMP_DIR}/post.txt" -w '%{http_code}' --max-time "${CURL_TIMEOUT}" \
    -X POST "${BASE_URL}/" 2>/dev/null)"
if [ "${status}" = "405" ] && grep -q 'Method Not Allowed' "${TMP_DIR}/post.txt" &&
    curl -sS -I --max-time "${CURL_TIMEOUT}" -X POST "${BASE_URL}/" 2>/dev/null |
        grep -qi '^Allow: GET, HEAD'; then
    pass "POST / returns 405 with Allow"
else
    fail "POST / expected 405 with Allow, got ${status}"
fi

# 6. Four parallel clients.
for i in 1 2 3 4; do
    (
        status="$(curl -sS -o "${TMP_DIR}/parallel-${i}.html" -w '%{http_code}' \
            --max-time "${CURL_TIMEOUT}" "${BASE_URL}/" 2>/dev/null)"
        if [ "${status}" != "200" ] || ! grep -q 'Hello World' "${TMP_DIR}/parallel-${i}.html"; then
            exit 1
        fi
    ) &
done
parallel_failed=0
for job in $(jobs -p); do
    if ! wait "${job}"; then
        parallel_failed=1
    fi
done
if [ "${parallel_failed}" -eq 0 ]; then
    pass "four parallel clients"
else
    fail "at least one parallel client did not receive the page"
fi

if [ "${FAILURES}" -ne 0 ]; then
    printf '%d check(s) failed against %s\n' "${FAILURES}" "${BASE_URL}" >&2
    exit 1
fi

printf 'All checks passed against %s\n' "${BASE_URL}"

#ifndef BREAKERMATE_LOG_LOG_H
#define BREAKERMATE_LOG_LOG_H

/*
 * Minimal line-oriented logging over stdio.
 *
 * The firmware enables USB CDC stdio, so messages appear on the host's serial
 * port. Call log_init() once before the first message. Each message is written
 * as one line and flushed immediately, so it survives a stalled or resetting
 * device. Logging is best-effort: a missing USB host never affects the access
 * point or the HTTP server.
 */

/* Initialize the underlying stdio driver. Must run before the first message. */
void log_init(void);

void log_info(const char *format, ...);
void log_warn(const char *format, ...);
void log_error(const char *format, ...);

#endif

/**
 * @file    command_parser.h
 * @brief   Console line assembler and validator: bytes in, rpm reference out.
 *
 * Protocol (docs/SPEC.md §4): one decimal number per line, terminated by
 * '\n' or '\r' (CR+LF and empty lines are ignored), at most
 * CMD_LINE_MAX_CHARS characters, value in [0, REF_MAX_RPM], no trailing
 * garbage, no hexadecimal. A too-long line is discarded up to its end and
 * reported invalid once.
 *
 * Context: main loop (fed from the UART RX ring buffer, never from the ISR).
 * Reentrant per instance: all state is in command_parser_t.
 */
#ifndef COMMAND_PARSER_H
#define COMMAND_PARSER_H

#include <stdbool.h>
#include <stdint.h>
#include "app_config.h"

typedef enum {
    CMD_NONE = 0,  /**< No complete line yet (or an ignored empty line). */
    CMD_VALID,     /**< Line complete; *ref_rpm holds the accepted value. */
    CMD_INVALID    /**< Line complete but rejected. */
} cmd_result_t;

typedef struct {
    char buf[CMD_LINE_MAX_CHARS + 1u];
    uint32_t len;
    bool overflow;
} command_parser_t;

void command_parser_init(command_parser_t *parser);

/**
 * Feed one received byte.
 * @param ref_rpm  Written only when CMD_VALID is returned.
 */
cmd_result_t command_parser_feed(command_parser_t *parser, char c, float *ref_rpm);

#endif /* COMMAND_PARSER_H */

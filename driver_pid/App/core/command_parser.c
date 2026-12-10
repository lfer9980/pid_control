/**
 * @file    command_parser.c
 * @brief   Console line parser. See command_parser.h.
 *
 * Mirrors leerConsola() of the original (docs/MAPPING.md I10-I13).
 */
#include "command_parser.h"
#include <stdlib.h>
#include <string.h>

void command_parser_init(command_parser_t *parser)
{
    *parser = (command_parser_t){0};
}

static bool parse_ref_rpm(const char *line, float *ref_rpm)
{
    /* newlib strtof accepts hex ("0x64"); avr-libc strtod did not. */
    if (strpbrk(line, "xX") != NULL) {
        return false;
    }
    char *end;
    const float value_rpm = strtof(line, &end);
    /* NaN fails both comparisons, inf fails the upper bound. */
    if (end == line || *end != '\0' || !(value_rpm >= 0.0f) || !(value_rpm <= REF_MAX_RPM)) {
        return false;
    }
    *ref_rpm = value_rpm;
    return true;
}

cmd_result_t command_parser_feed(command_parser_t *parser, char c, float *ref_rpm)
{
    if (c == '\n' || c == '\r') {
        if (parser->len == 0u && !parser->overflow) {
            return CMD_NONE;  /* empty line, or the LF of a CR+LF */
        }
        parser->buf[parser->len] = '\0';
        const bool ok = !parser->overflow && parse_ref_rpm(parser->buf, ref_rpm);
        parser->len = 0u;
        parser->overflow = false;
        return ok ? CMD_VALID : CMD_INVALID;
    }
    if (parser->len < CMD_LINE_MAX_CHARS) {
        parser->buf[parser->len++] = c;
    } else {
        parser->overflow = true;
    }
    return CMD_NONE;
}

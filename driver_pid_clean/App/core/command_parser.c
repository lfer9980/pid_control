/**
 * @file    command_parser.c
 * @brief   Console linea parser. See command_parser.h.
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

static bool parse_refRPM(const char *linea, float *refRPM)
{
    /* newlib strtof accepts hex ("0x64"); avr-libc strtod did not. */
    if (strpbrk(linea, "xX") != NULL) {
        return false;
    }
    char *fin;
    const float valor = strtof(linea, &fin);
    /* NaN fails both comparisons, inf fails the upper bound. */
    if (fin == linea || *fin != '\0' || !(valor >= 0.0f) || !(valor <= RPM_MAX)) {
        return false;
    }
    *refRPM = valor;
    return true;
}

cmd_result_t command_parser_feed(command_parser_t *parser, char c, float *refRPM)
{
    if (c == '\n' || c == '\r') {
        if (parser->n == 0u && !parser->larga) {
            return CMD_NONE;  /* empty line, or the LF of a CR+LF */
        }
        parser->linea[parser->n] = '\0';
        const bool ok = !parser->larga && parse_refRPM(parser->linea, refRPM);
        parser->n = 0u;
        parser->larga = false;
        return ok ? CMD_VALID : CMD_INVALID;
    }
    if (parser->n < CMD_LINE_MAX_CHARS) {
        parser->linea[parser->n++] = c;
    } else {
        parser->larga = true;
    }
    return CMD_NONE;
}

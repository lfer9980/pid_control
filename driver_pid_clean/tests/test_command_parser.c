/* SPEC §7.3 console parser. */
#include <string.h>
#include "command_parser.h"
#include "test_util.h"

typedef struct {
    int n_valid;
    int n_invalid;
    float last_ref_rpm;
} feed_result_t;

static feed_result_t feed(command_parser_t *p, const char *s)
{
    feed_result_t r = {0, 0, -1.0f};
    for (; *s != '\0'; s++) {
        float ref_rpm = -1.0f;
        switch (command_parser_feed(p, *s, &ref_rpm)) {
        case CMD_VALID: r.n_valid++; r.last_ref_rpm = ref_rpm; break;
        case CMD_INVALID: r.n_invalid++; break;
        case CMD_NONE: break;
        }
    }
    return r;
}

static void expect_valid(const char *s, float ref_rpm)
{
    command_parser_t p;
    command_parser_init(&p);
    feed_result_t r = feed(&p, s);
    if (r.n_valid != 1 || r.n_invalid != 0) {
        printf("  input \"%s\"\n", s);
    }
    CHECK(r.n_valid == 1 && r.n_invalid == 0);
    CHECK_NEAR(r.last_ref_rpm, ref_rpm, 1e-4);
}

static void expect_invalid(const char *s)
{
    command_parser_t p;
    command_parser_init(&p);
    feed_result_t r = feed(&p, s);
    if (r.n_valid != 0 || r.n_invalid != 1) {
        printf("  input \"%s\"\n", s);
    }
    CHECK(r.n_valid == 0 && r.n_invalid == 1);
}

int main(void)
{
    /* SPEC §7.3 list */
    expect_valid("150\n", 150.0f);
    expect_valid("150\r\n", 150.0f);  /* LF after CR is ignored: one response */
    expect_valid("150\r", 150.0f);
    expect_invalid("abc\n");
    expect_invalid("150x\n");
    expect_invalid("-5\n");
    expect_invalid("999\n");
    expect_valid("0\n", 0.0f);

    /* Empty lines produce no response at all. */
    command_parser_t p;
    command_parser_init(&p);
    feed_result_t r = feed(&p, "\r\n\n\r");
    CHECK(r.n_valid == 0 && r.n_invalid == 0);

    /* 25-char line: one INVALID, then the parser recovers. */
    command_parser_init(&p);
    r = feed(&p, "1111111111111111111111111\r\n");
    CHECK(r.n_valid == 0 && r.n_invalid == 1);
    r = feed(&p, "100\n");
    CHECK(r.n_valid == 1 && r.n_invalid == 0);
    CHECK_NEAR(r.last_ref_rpm, 100.0f, 1e-4);

    /* Length boundary: 19 chars accepted, 20 rejected. */
    expect_valid("0000000000000000150\n", 150.0f);
    expect_invalid("00000000000000000150\n");

    /* Range boundaries */
    expect_valid("222\n", 222.0f);
    expect_invalid("222.1\n");
    expect_valid("-0\n", 0.0f);

    /* strtod/strtof quirks preserved from the original (MAPPING I12, X5) */
    expect_valid(" 150\n", 150.0f);   /* leading space: accepted */
    expect_invalid("150 \n");         /* trailing space: rejected */
    expect_valid("+150\n", 150.0f);
    expect_valid("1e2\n", 100.0f);
    expect_valid("12.5\n", 12.5f);
    expect_invalid("nan\n");
    expect_invalid("inf\n");
    expect_invalid("0x64\n");         /* hex: rejected (newlib would accept) */
    expect_invalid("0X10\n");
    expect_invalid(".\n");

    return TEST_SUMMARY("test_command_parser");
}

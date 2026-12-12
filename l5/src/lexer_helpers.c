#include "lexer_helpers.h"

#include <stdio.h>

static unsigned digit_value(char c) {
    if (c >= '0' && c <= '9')
        return (unsigned)(c - '0');

    if (c >= 'a' && c <= 'f')
        return (unsigned)(c - 'a') + 10u;

    return (unsigned)(c - 'A') + 10u;
}

static unsigned long
parse_power_of_two_digits(const char *digits, NumberBitsPerChar bits_per_char) {
    unsigned long value = 0;

    for (const char *p = digits; *p != '\0'; p++)
        value = (value << bits_per_char) | digit_value(*p);

    return value;
}

/*
 * Convert a Verilog number such as 4'b1010, 'o17, 'hFF, 4'd10, or 123.
 */
unsigned long stringToNumber(const char *s, NumberBitsPerChar bits_per_char) {
    char digits[128];
    size_t length = 0;
    const char *current = s;

    while (*current != '\0') {
        if (*current == '_' || *current == '+' || *current == '-') {
            current++;
            continue;
        }

        if (*current == '\'') {
            /* Drop any width prefix and skip the base marker. */
            length = 0;
            current++;

            if (*current != '\0')
                current++;

            continue;
        }

        if (length + 1 < sizeof(digits))
            digits[length++] = *current;

        current++;
    }

    digits[length] = '\0';

    if (bits_per_char == NUMBER_BITS_DECIMAL) {
        unsigned long value = 0;
        sscanf(digits, "%lu", &value);
        return value;
    }

    return parse_power_of_two_digits(digits, bits_per_char);
}

#pragma once

typedef struct LexerState {
    int comment_depth;
    int comment_return_state;
} LexerState;

typedef enum NumberBitsPerChar {
    NUMBER_BITS_DECIMAL = 0,
    NUMBER_BITS_BINARY = 1,
    NUMBER_BITS_OCTAL = 3,
    NUMBER_BITS_HEX = 4,
} NumberBitsPerChar;

unsigned long stringToNumber(const char *s, NumberBitsPerChar bits_per_char);

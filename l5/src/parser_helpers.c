#include "parser_helpers.h"

#include <stdio.h>

extern char *yyget_text(void *scanner);
extern int yyget_lineno(void *scanner);

int yyerror(ParseContext *ctx, void *scanner, const char *s) {
    (void)ctx;

    const char *text = scanner == NULL ? "" : yyget_text(scanner);
    int line = scanner == NULL ? 0 : yyget_lineno(scanner);

    fprintf(stderr, "line %d: '%s' near '%s'\n", line, s,
            text == NULL ? "" : text);
    return 0;
}

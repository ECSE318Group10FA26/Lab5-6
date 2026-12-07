%{
#include "lexer_helpers.h"
#include "parse.tab.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define LEXER_STATE ((LexerState *)yyget_extra(yyscanner))
%}
%option reentrant bison-bridge yylineno extra-type="LexerState *"
%option noyywrap nounput noinput

%x COMMENT

Space       [\r\t\b ]
Neline      [\n]
Alpha       [a-zA-Z]
AlphaU      [a-zA-Z_]
AlphaNum    [a-zA-Z0-9]
AlphaNumU   [a-zA-Z0-9_]
AlphaNumC   [a-zA-Z0-9_\-\[\]\{\}\"\/\&\*]
CtrStr      \\[^"]
Digit       [0-9]
DigitU      [0-9_]
Number      {Digit}{DigitU}*
Decimal     ({Number})?'[dD]{Number}
Octal       ({Number})?'[oO][0-7][0-7_]*
Hexdecimal  ({Number})?'[hH][0-9a-fA-F][0-9a-fA-F_]*
Binary      ({Number})?'[bB][01][01_]*

%%
{Space}+                     { continue; }
{Neline}     { continue; }


"/*"         {
    LEXER_STATE->comment_return_state = YY_START;
    LEXER_STATE->comment_depth = 1;
    BEGIN(COMMENT);
}
<COMMENT>"/*"                { LEXER_STATE->comment_depth++; }
<COMMENT>"*/"                {
    if (--LEXER_STATE->comment_depth == 0)
        BEGIN(LEXER_STATE->comment_return_state);
}
<COMMENT>\n                  ;
<COMMENT>.                   ;
<COMMENT><<EOF>>             {
    fprintf(stderr, "unterminated comment\n");
    return 0;
}

"//"[^\n]*  { continue; }

\"[^"]*\"          {
				yylval->id = strdup(yytext);
				return _STRING;
			    }

buf                { return BUF; }
module             { return MoDULE; }
endmodule          { return ENDMoDULE; }
input              { return INPUT; }
nand               { return NAND; }
or                 { return OR; }
nor                { return NOR; }
not                { return NOT; }
output             { return OUTPUT; }
xnor               { return XNOR; }
xor                { return XOR; }
dff                { return DFF; }
wire               { return WIRE; }
and                { return AND; }

{AlphaU}{AlphaNumU}* {
		yylval->id = strdup(yytext);
		return _NAME;
                              }
{CtrStr}{AlphaNumC}* {
		yylval->id = strdup(yytext);
		return _NAME;
}
{Number}*\.{Number}+ { return _NUMBER; }
{Number}+\.{Number}* { return _NUMBER; }
{Number}       { yylval->ln=stringToNumber(yytext, NUMBER_BITS_DECIMAL); return _NUMBER; }
{Decimal}		{ yylval->ln = stringToNumber(yytext, NUMBER_BITS_DECIMAL); return _BASENUMBER; }
{Octal}		{ yylval->ln = stringToNumber(yytext, NUMBER_BITS_OCTAL); return _BASENUMBER; }
{Hexdecimal}		{ yylval->ln = stringToNumber(yytext, NUMBER_BITS_HEX); return _BASENUMBER; }
{Binary}		{ yylval->ln = stringToNumber(yytext, NUMBER_BITS_BINARY); return _BASENUMBER; }
.		{return yytext[0];}

%%

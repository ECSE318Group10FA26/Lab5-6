%{
#include <stdlib.h>
#include <string.h>

#include "circuit.h"
#include "parser_helpers.h"

#define YYDEBUG 1
%}

%code requires {
#include "circuit.h"
}

%code provides {
extern int yylex(YYSTYPE *yylval_param, void *scanner);
}

%define api.pure full
%parse-param { ParseContext *ctx }
%parse-param { void *scanner }
%lex-param { void *scanner }

%start design

%union {
    char *id;
    unsigned long ln;
    GateType gate_type;
    NameList *names;
    Circuit *module;
}

/* Keywords */
%token NAND WIRE AND OR NOR XOR XNOR BUF NOT DFF OUTPUT INPUT MoDULE ENDMoDULE

/* string or number or name */
%token <id> _NAME _STRING
%token <ln> _NUMBER
%token <ln> _BASENUMBER

%type <names> port_list NAME_list
%type <gate_type> gate_type
%type <module> module

%destructor { free($$); } <id>
%destructor { name_list_free($$); } <names>
%destructor { circuit_free($$); free($$); } <module>

%%

design:
    module
    {
        design_add_module(ctx->design, $1);
    }
    | design module
    {
        design_add_module(ctx->design, $2);
    }
    ;

module:
    MoDULE _NAME '(' port_list ')' ';'
    {
        ctx->current_module = circuit_new(strdup($2));
    }
    module_items ENDMoDULE
    {
        free($2);
        name_list_free($4);
        $$ = ctx->current_module;
        ctx->current_module = NULL;
    }
    ;

port_list:
    NAME_list
    {
        $$ = $1;
    }
    ;

module_items:
    module_item
    | module_items module_item
    ;

module_item:
    input_declaration
    | output_declaration
    | net_declaration
    | gate_instantiation
    | error ';'
    ;

input_declaration:
    INPUT NAME_list ';'
    {
        circuit_add_inputs(ctx->current_module, $2);
    }
    ;

output_declaration:
    OUTPUT NAME_list ';'
    {
        circuit_add_outputs(ctx->current_module, $2);
    }
    ;

NAME_list:
    _NAME
    {
        $$ = name_list_prepend(NULL, $1);
    }
    | NAME_list ',' _NAME
    {
        $$ = name_list_prepend($1, $3);
    }
    ;

net_declaration:
    net_type NAME_list ';'
    {
        circuit_add_wires(ctx->current_module, $2);
    }
    ;

net_type:
    WIRE
    ;

gate_instantiation:
    gate_type _NAME '(' port_list ')' ';'
    {
        circuit_add_gate(ctx->current_module, $1, $2, $4);
    }
    ;

gate_type:
    AND     { $$ = GATE_AND; }
    | NAND  { $$ = GATE_NAND; }
    | OR    { $$ = GATE_OR; }
    | NOR   { $$ = GATE_NOR; }
    | XOR   { $$ = GATE_XOR; }
    | XNOR  { $$ = GATE_XNOR; }
    | BUF   { $$ = GATE_BUF; }
    | NOT   { $$ = GATE_NOT; }
    | DFF   { $$ = GATE_DFF; }
    ;

%%

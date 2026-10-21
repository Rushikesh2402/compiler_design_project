
%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "compiler.h"

int yylex(void);
void yyerror(const char *message);

static int temp_count = 0;

static Expr make_literal(const char *value, const char *type)
{
    Expr e;
    snprintf(e.place, sizeof(e.place), "%s", value);
    snprintf(e.type, sizeof(e.type), "%s", type);
    return e;
}
%}

%code requires {
    #include "compiler.h"
}

%locations
%define parse.error detailed

%union {
    char text[100];
    Expr expr;
}

%token INT FLOAT STRING BOOL PRINT PRINTF
%token <text> IDENTIFIER_TOKEN NUMBER_TOKEN STRING_LITERAL
%token EQ NE LE GE AND OR INVALID_TOKEN

%type <text> type
%type <expr> expression

%left OR
%left AND
%left EQ NE
%left '<' '>' LE GE
%left '+' '-'
%left '*' '/' '%'

%%

program:
      %empty
    | program statement
    ;

statement:
      declaration ';'
    | assignment ';'
    | print_statement ';'
    | error ';' { yyerrok; }
    ;

declaration:
      type IDENTIFIER_TOKEN
      {
          add_symbol($2, $1, @2.first_line, @2.first_column);
      }
    | type IDENTIFIER_TOKEN '=' expression
      {
          add_symbol($2, $1, @2.first_line, @2.first_column);
          check_assignment($2, $4.type,
                           @2.first_line, @2.first_column);
          emit_assign($2, $4.place);
      }
    ;

type:
      INT    { strcpy($$, "int"); }
    | FLOAT  { strcpy($$, "float"); }
    | STRING { strcpy($$, "string"); }
    | BOOL   { strcpy($$, "bool"); }
    ;

assignment:
      IDENTIFIER_TOKEN '=' expression
      {
          check_assignment($1, $3.type,
                           @1.first_line, @1.first_column);
          emit_assign($1, $3.place);
      }
    ;

print_statement:
      PRINT '(' expression ')'
      {
          emit_print("print", $3.place, "");
      }
    | PRINTF '(' STRING_LITERAL ',' expression ')'
      {
          emit_print("printf", $5.place, $3);
      }
    ;

expression:
      NUMBER_TOKEN
      {
          $$ = make_literal($1,
              strchr($1, '.') ? "float" : "int");
      }
    | STRING_LITERAL
      {
          $$ = make_literal($1, "string");
      }
    | IDENTIFIER_TOKEN
      {
          $$ = make_identifier($1,
                               @1.first_line,
                               @1.first_column);
      }
    | '(' expression ')'
      {
          $$ = $2;
      }
    | expression '+' expression
      {
          $$ = make_binary($1, "+", $3,
                           @2.first_line, @2.first_column);
      }
    | expression '-' expression
      {
          $$ = make_binary($1, "-", $3,
                           @2.first_line, @2.first_column);
      }
    | expression '*' expression
      {
          $$ = make_binary($1, "*", $3,
                           @2.first_line, @2.first_column);
      }
    | expression '/' expression
      {
          $$ = make_binary($1, "/", $3,
                           @2.first_line, @2.first_column);
      }
    | expression '%' expression
      {
          $$ = make_binary($1, "%", $3,
                           @2.first_line, @2.first_column);
      }
    ;

%%

void yyerror(const char *message)
{
    syntax_error_count++;

    printf("\nSyntax Error\n\n");
    printf("Line: %d\n", yylloc.first_line);
    printf("Column: %d\n", yylloc.first_column);

    if (message && strstr(message, "unexpected ';'")) {
        printf("Cause: Expected an expression before ';'.\n");
        printf("Found: ';'\n");
    } else {
        printf("Cause: Invalid or missing syntax.\n");
        printf("Details: %s\n",
               message ? message : "Unknown error");
    }
}
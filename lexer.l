%option noyywrap yylineno
%{
#include <stdio.h>
#include <string.h>
#include "parser.tab.h"
#include "compiler.h"
int current_column = 1;
#define YY_USER_ACTION \
    do { \
        yylloc.first_line = yylineno; \
        yylloc.first_column = current_column; \
        yylloc.last_line = yylineno; \
        yylloc.last_column = current_column + yyleng - 1; \
        current_column += yyleng; \
    } while (0);
#define SAVE_TEXT \
    do { \
        strncpy(yylval.text, yytext, MAX_TEXT - 1); \
        yylval.text[MAX_TEXT - 1] = '\0'; \
    } while (0)
%}
DIGIT       [0-9]
LETTER      [a-zA-Z_]
IDENTIFIER  {LETTER}({LETTER}|{DIGIT})*
BAD_ID      {DIGIT}+{LETTER}({LETTER}|{DIGIT})*
%%
"int"       { return INT; }
"float"     { return FLOAT; }
"string"    { return STRING; }
"bool"      { return BOOL; }
"print"     { return PRINT; }
"printf"    { return PRINTF; }
"=="        { return EQ; }
"!="        { return NE; }
"<="        { return LE; }
">="        { return GE; }
"&&"        { return AND; }
"||"        { return OR; }
{BAD_ID} {
    lexical_error_count++;
    printf("\nLexical Error\n\n");
    printf("Line: %d\n", yylloc.first_line);
    printf("Column: %d\n", yylloc.first_column);
    printf("Cause: Identifier cannot start with a digit\n");
    printf("Found: %s\n", yytext);
    return INVALID_TOKEN;
}
{DIGIT}+(\.{DIGIT}+)? {
    SAVE_TEXT;
    return NUMBER_TOKEN;
}
\"([^\\\"\n]|\\.)*\" {
    SAVE_TEXT;
    return STRING_LITERAL;
}
{IDENTIFIER} {
    SAVE_TEXT;
    return IDENTIFIER_TOKEN;
}
[ \t\r]+    { }
\n          { current_column = 1; }
"+"         { return '+'; }
"-"         { return '-'; }
"*"         { return '*'; }
"/"         { return '/'; }
"%"         { return '%'; }
"="         { return '='; }
"<"         { return '<'; }
">"         { return '>'; }
"("         { return '('; }
")"         { return ')'; }
"{"         { return '{'; }
"}"         { return '}'; }
";"         { return ';'; }
","         { return ','; }
. {
    lexical_error_count++;
    printf("\nLexical Error\n\n");
    printf("Line: %d\n", yylloc.first_line);
    printf("Column: %d\n", yylloc.first_column);
    printf("Cause: Invalid character\n");
    printf("Found: '%s'\n", yytext);
    return INVALID_TOKEN;
}
%%

%{
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <vector>
#include "parser.tab.h"
%}

%option noyywrap

DIGITO      [0-9]
ID          [a-zA-Z_=+\-*\/<>?!][a-zA-Z0-9_\-\?\>\<\+\*\/!=]*
ESPACO      [ \t\r\n]+

%%

";".*
{ESPACO}    {  }

"("         { return ABRE_PARENS; }
")"         { return FECHA_PARENS; }

"define"    { return DEFINE; }
"if"        { return IF; }
"let*"      { return LET_STAR; }
"lambda"    { return LAMBDA; }
"do"        { return DO; }

{DIGITO}+   { yylval.valor_int = atoi(yytext); return NUMERO; }
{ID}        { yylval.texto_str = strdup(yytext); return IDENTIFICADOR; }

.           { printf("ERRO LEXICO: %s\n", yytext); }

%%
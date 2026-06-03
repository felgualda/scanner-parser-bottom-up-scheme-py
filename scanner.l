%option noyywrap
%option yylineno

%{
#include <iostream>
#include <string>
#include <cstring>
#include "parser.tab.h"

int yycolumn = 1;
#define YY_USER_ACTION \
    yylloc.first_line = yylloc.last_line = yylineno; \
    yylloc.first_column = yycolumn; \
    yylloc.last_column = yycolumn + yyleng - 1; \
    for(int i = 0; i < yyleng; i++) { \
        if(yytext[i] == '\n') yycolumn = 1; \
        else yycolumn++; \
    }
%}

DIGITO [0-9]
ID     [a-zA-Z_+\-*/<>=!?-]+
ESPACO [ \t\r\n]+

%%

";".* {  }
{ESPACO}    { }

"("         { return ABRE_PARENS; }
")"         { return FECHA_PARENS; }

"define"    { return DEFINE; }
"if"        { return IF; }
"let*"      { return LET_STAR; }
"lambda"    { return LAMBDA; }
"do"        { return DO; }

{DIGITO}+   { yylval.valor_int = atoi(yytext); return NUMERO; }

{ID}        { yylval.texto_str = strdup(yytext); return IDENTIFICADOR; }

\"([^\\\"]|\\.)*\" { yylval.texto_str = strdup(yytext); return STRING; }

.           { std::cerr << "ERRO LEXICO (Linha " << yylineno << ", Coluna " << yycolumn << "): Token desconhecido '" << yytext << "'\n"; }

%%
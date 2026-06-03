%{
#include <iostream>
#include <cstdlib>
#include <cstring>
#include <vector>
#include <unordered_map>

extern int yylex();
void yyerror(const char *s);

std::vector<std::unordered_map<std::string, std::string>> tabelaSimbolos = {{}};
%}

%code requires {
    #include <string>
    #include <vector>
    #include <unordered_map>
    #include <utility>
    #include "ast.h"
}

%union {
    int valor_int;
    char* texto_str;
    class Expressao* no_ast;
    std::vector<std::string>* lista_s;
    std::vector<class Expressao*>* lista_n;
    std::vector<std::pair<std::string, class Expressao*>>* lista_bind;
    std::vector<struct DoVar>* lista_dov;
}

%locations
%token <valor_int> NUMERO
%token <texto_str> IDENTIFICADOR STRING
%token ABRE_PARENS FECHA_PARENS DEFINE IF LET_STAR LAMBDA DO

%type <no_ast> expressao comando lista_comandos
%type <lista_s> lista_id
%type <lista_n> lista_exprs
%type <lista_bind> lista_bindings
%type <lista_dov> lista_do_vars

%%

programa:
    lista_comandos { std::cout << "\n# >> Traducao concluida com sucesso!\n"; }
;

lista_comandos:
      comando { 
          if ($1->verificarContexto() != "") {
              $1->gerarPython(0); std::cout << "\n"; 
          } else {
              std::cerr << ">> Erro semantico detectado. Traducao abortada.\n";
              exit(1);
          }
      }
    | lista_comandos comando { 
          if ($2->verificarContexto() != "") {
              $2->gerarPython(0); std::cout << "\n"; 
          } else {
              std::cerr << ">> Erro semantico detectado. Traducao abortada.\n";
              exit(1);
          }
      }
;

comando: 
    expressao { $$ = $1; }
;

expressao:
      NUMERO { $$ = new Numero($1); }
      
    | IDENTIFICADOR { 
          $$ = new Variavel($1); 
          $$->linha = @1.first_line; 
          $$->coluna = @1.first_column; 
          free($1); 
      }
    
    | ABRE_PARENS DEFINE IDENTIFICADOR expressao FECHA_PARENS  
      { $$ = new Define($3, $4); free($3); }

    | ABRE_PARENS LAMBDA ABRE_PARENS lista_id FECHA_PARENS expressao FECHA_PARENS 
      { $$ = new Lambda(*$4, $6); delete $4; }

    | ABRE_PARENS LET_STAR ABRE_PARENS lista_bindings FECHA_PARENS expressao FECHA_PARENS
      { $$ = new LetStar(*$4, $6); delete $4; }

    | ABRE_PARENS IF expressao expressao FECHA_PARENS
      { $$ = new IfBlock($3, $4); }

    | ABRE_PARENS IF expressao expressao expressao FECHA_PARENS
      { $$ = new IfBlock($3, $4, $5); }

    | ABRE_PARENS DO ABRE_PARENS lista_do_vars FECHA_PARENS 
      ABRE_PARENS expressao expressao FECHA_PARENS 
      expressao FECHA_PARENS
      { $$ = new DoLoop(*$4, $7, $8, $10); delete $4; }

    | ABRE_PARENS IDENTIFICADOR lista_exprs FECHA_PARENS
      { 
          $$ = new GenericCall($2, *$3); 
          $$->linha = @2.first_line; 
          $$->coluna = @2.first_column; 
          free($2); delete $3; 
      }
;

lista_id:
      /* vazio */ { $$ = new std::vector<std::string>(); }
    | lista_id IDENTIFICADOR { $1->push_back($2); free($2); $$ = $1; }
;

lista_exprs:
      /* vazio */ { $$ = new std::vector<Expressao*>(); }
    | lista_exprs expressao { $1->push_back($2); $$ = $1; }
;

lista_bindings:
      ABRE_PARENS IDENTIFICADOR expressao FECHA_PARENS { 
          $$ = new std::vector<std::pair<std::string, Expressao*>>(); 
          $$->push_back({$2, $3}); free($2); 
      }
    | lista_bindings ABRE_PARENS IDENTIFICADOR expressao FECHA_PARENS { 
          $1->push_back({$3, $4}); free($3); $$ = $1; 
      }
;

lista_do_vars:
      ABRE_PARENS IDENTIFICADOR expressao expressao FECHA_PARENS { 
          $$ = new std::vector<DoVar>(); 
          $$->push_back({$2, $3, $4}); free($2); 
      }
    | lista_do_vars ABRE_PARENS IDENTIFICADOR expressao expressao FECHA_PARENS { 
          $1->push_back({$3, $4, $5}); free($3); $$ = $1; 
      }
;

%%

void yyerror(const char *s) {
    std::cerr << "ERRO SINTATICO (Linha " << yylloc.first_line 
              << ", Coluna " << yylloc.first_column << "): " << s << std::endl;
}

int main() {
    yyparse();
    return 0;
}
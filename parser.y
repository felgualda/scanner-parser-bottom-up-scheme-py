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

%type <no_ast> expressao comando
%type <lista_n> lista_comandos lista_exprs
%type <lista_s> lista_id
%type <lista_bind> lista_bindings
%type <lista_dov> lista_do_vars

%%

programa:
    lista_comandos { 
        bool semantica_valida = true;

        // PASSO 1: Verifica o contexto e tipo de ABSOLUTAMENTE TUDO primeiro
        for (class Expressao* cmd : *$1) {
            if (cmd->verificarContexto() == "") {
                semantica_valida = false;
                break; // Achou um erro, para a checagem
            }
        }

        // PASSO 2: So gera o codigo se o arquivo inteiro for semanticamente perfeito
        if (semantica_valida) {
            for (class Expressao* cmd : *$1) {
                cmd->gerarPython(0); 
                std::cout << "\n";
            }
            std::cout << "\n# >> Traducao concluida com sucesso!\n";
        } else {
            std::cerr << ">> Erro semantico detectado. Traducao abortada sem gerar codigo.\n";
            exit(1);
        }
        delete $1; // Limpa o vetor temporario
    }
;

lista_comandos:
      comando { 
          $$ = new std::vector<Expressao*>(); 
          $$->push_back($1); 
      }
    | lista_comandos comando { 
          $1->push_back($2); 
          $$ = $1; 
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
    
    /* Define padrão para variáveis: (define x 10) */
    | ABRE_PARENS DEFINE IDENTIFICADOR expressao FECHA_PARENS  
      { $$ = new Define($3, $4); free($3); }

    /* NOVO - Define para funções: (define (SugarFunc args) corpo) */
    | ABRE_PARENS DEFINE ABRE_PARENS IDENTIFICADOR lista_id FECHA_PARENS expressao FECHA_PARENS
      {
          // Transforma açúcar sintático de função em (define ID (lambda (args) expressao))
          Expressao* funcao_lambda = new Lambda(*$5, $7);
          $$ = new Define($4, funcao_lambda);
          free($4);
          delete $5;
      }

    | ABRE_PARENS LAMBDA ABRE_PARENS lista_id FECHA_PARENS expressao FECHA_PARENS 
      { $$ = new Lambda(*$4, $6); delete $4; }

    | ABRE_PARENS LET_STAR ABRE_PARENS lista_bindings FECHA_PARENS expressao FECHA_PARENS
      { $$ = new LetStar(*$4, $6); delete $4; }

    | ABRE_PARENS IF expressao expressao FECHA_PARENS
      { $$ = new IfBlock($3, $4); }

    | ABRE_PARENS IF expressao expressao expressao FECHA_PARENS
      { $$ = new IfBlock($3, $4, $5); }

    | ABRE_PARENS DO ABRE_PARENS lista_do_vars FECHA_PARENS ABRE_PARENS expressao expressao FECHA_PARENS expressao FECHA_PARENS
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
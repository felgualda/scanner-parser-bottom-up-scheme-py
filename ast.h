#ifndef AST_H
#define AST_H

#include <iostream>
#include <string>
#include <vector>
#include <unordered_map>
#include <utility>
#include <cstdlib>

struct DoVar {
    std::string nome;
    class Expressao* init;
    class Expressao* step;
};

extern std::vector<std::unordered_map<std::string, std::string>> tabelaSimbolos;

inline void abrirEscopo() {
    tabelaSimbolos.push_back(std::unordered_map<std::string, std::string>());
}

inline void fecharEscopo() {
    if (tabelaSimbolos.size() > 1) {
        tabelaSimbolos.pop_back();
    }
}

inline void inserirSimbolo(const std::string& nome, const std::string& tipo, bool global = false) {
    if (global || tabelaSimbolos.empty()) {
        tabelaSimbolos[0][nome] = tipo;
    } else {
        tabelaSimbolos.back()[nome] = tipo;
    }
}

inline std::string buscarTipo(const std::string& nome) {
    for (auto it = tabelaSimbolos.rbegin(); it != tabelaSimbolos.rend(); ++it) {
        if (it->find(nome) != it->end()) {
            return (*it)[nome];
        }
    }
    return "";
}

inline std::string normalizarNome(std::string nome) {
    for (size_t i = 0; i < nome.length(); ++i) {
        if (nome[i] == '-') nome[i] = '_';
    }
    return nome;
}

inline void imprimirIndentacao(int nivel) {
    for (int i = 0; i < nivel; ++i) std::cout << "    ";
}

class Expressao {
public:
    int linha = 0;
    int coluna = 0;
    virtual ~Expressao() {}
    virtual void gerarPython(int nivel) = 0;
    virtual std::string verificarContexto() = 0;
};

class Numero : public Expressao {
    int valor;
public:
    Numero(int v) { valor = v; }
    void gerarPython(int nivel) override { std::cout << valor; }
    std::string verificarContexto() override { return "number"; } 
};

class Variavel : public Expressao {
    std::string nome;
public:
    Variavel(std::string n) { nome = n; }
    void gerarPython(int nivel) override { std::cout << normalizarNome(nome); }
    std::string verificarContexto() override {
        std::string tipo = buscarTipo(nome);
        if (tipo == "") {
            std::cerr << "ERRO SEMANTICO (Linha " << linha << ", Coluna " << coluna 
                      << "): Identificador '" << nome << "' nao foi declarado.\n";
            return "";
        }
        return tipo;
    }
};

class Define : public Expressao {
    std::string nome;
    Expressao* valor;
public:
    Define(std::string n, Expressao* v) { nome = n; valor = v; }
    void gerarPython(int nivel) override {
        imprimirIndentacao(nivel);
        std::cout << normalizarNome(nome) << " = ";
        valor->gerarPython(0);
    }
    std::string verificarContexto() override {
        std::string tipoVal = valor->verificarContexto();
        if (tipoVal == "") return "";
        inserirSimbolo(nome, tipoVal, true); // Declaração global
        return "void";
    }
};

class Lambda : public Expressao {
    std::vector<std::string> params;
    Expressao* corpo;
public:
    Lambda(std::vector<std::string> p, Expressao* c) { params = p; corpo = c; }
    void gerarPython(int nivel) override {
        std::cout << "lambda ";
        for (size_t i = 0; i < params.size(); ++i) {
            std::cout << normalizarNome(params[i]);
            if (i + 1 < params.size()) std::cout << ", ";
        }
        std::cout << ": ";
        corpo->gerarPython(0);
    }
    std::string verificarContexto() override {
        abrirEscopo();
        for (const auto& p : params) {
            inserirSimbolo(p, "any"); // Parâmetros locais
        }
        std::string tipoCorpo = corpo->verificarContexto();
        fecharEscopo();
        if (tipoCorpo == "") return "";
        return "function";
    }
};

class LetStar : public Expressao {
    std::vector<std::pair<std::string, Expressao*>> bindings;
    Expressao* corpo;
public:
    LetStar(std::vector<std::pair<std::string, Expressao*>> b, Expressao* c) { bindings = b; corpo = c; }
    void gerarPython(int nivel) override {
        for (auto& b : bindings) {
            imprimirIndentacao(nivel);
            std::cout << normalizarNome(b.first) << " = ";
            b.second->gerarPython(0);
            std::cout << "\n";
        }
        imprimirIndentacao(nivel);
        corpo->gerarPython(nivel);
    }
    std::string verificarContexto() override {
        abrirEscopo();
        for (auto& b : bindings) {
            std::string t = b.second->verificarContexto();
            if (t == "") { fecharEscopo(); return ""; }
            inserirSimbolo(b.first, t);
        }
        std::string tCorpo = corpo->verificarContexto();
        fecharEscopo();
        return tCorpo;
    }
};

class IfBlock : public Expressao {
    Expressao *condicao, *casoVerdade, *casoFalso;
public:
    IfBlock(Expressao* c, Expressao* v, Expressao* f = nullptr) { 
        condicao = c; casoVerdade = v; casoFalso = f; 
    }
    void gerarPython(int nivel) override {
        std::cout << "\n";
        imprimirIndentacao(nivel);
        std::cout << "if "; condicao->gerarPython(0); std::cout << ":\n";
        imprimirIndentacao(nivel + 1);
        casoVerdade->gerarPython(nivel + 1);
        if (casoFalso) {
            std::cout << "\n";
            imprimirIndentacao(nivel);
            std::cout << "else:\n";
            imprimirIndentacao(nivel + 1);
            casoFalso->gerarPython(nivel + 1);
        }
    }
    std::string verificarContexto() override {
        if (condicao->verificarContexto() == "") return "";
        std::string tVerdade = casoVerdade->verificarContexto();
        if (tVerdade == "") return "";
        if (casoFalso) {
            std::string tFalso = casoFalso->verificarContexto();
            if (tFalso == "") return "";
        }
        return tVerdade;
    }
};

class DoLoop : public Expressao {
    std::vector<DoVar> vars;
    Expressao *condParada, *retorno, *corpo;
public:
    DoLoop(std::vector<DoVar> v, Expressao* cp, Expressao* r, Expressao* c) {
        vars = v; condParada = cp; retorno = r; corpo = c;
    }
    void gerarPython(int nivel) override {
        for (auto& v : vars) {
            imprimirIndentacao(nivel);
            std::cout << normalizarNome(v.nome) << " = ";
            v.init->gerarPython(0);
            std::cout << "\n";
        }
        imprimirIndentacao(nivel);
        std::cout << "while not ("; condParada->gerarPython(0); std::cout << "):\n";
        corpo->gerarPython(nivel + 1);
        std::cout << "\n";
        for (auto& v : vars) {
            imprimirIndentacao(nivel + 1);
            std::cout << normalizarNome(v.nome) << " = ";
            v.step->gerarPython(0);
            std::cout << "\n";
        }
        imprimirIndentacao(nivel);
        std::cout << "return "; retorno->gerarPython(0);
    }
    std::string verificarContexto() override {
        abrirEscopo();
        for (auto& v : vars) {
            std::string tInit = v.init->verificarContexto();
            if (tInit == "") { fecharEscopo(); return ""; }
            inserirSimbolo(v.nome, tInit);
        }
        for (auto& v : vars) {
            if (v.step->verificarContexto() == "") { fecharEscopo(); return ""; }
        }
        if (condParada->verificarContexto() == "") { fecharEscopo(); return ""; }
        if (corpo->verificarContexto() == "") { fecharEscopo(); return ""; }
        std::string tRet = retorno->verificarContexto();
        fecharEscopo();
        return tRet;
    }
};

class GenericCall : public Expressao {
    std::string nome;
    std::vector<Expressao*> args;
public:
    GenericCall(std::string n, std::vector<Expressao*> a) { nome = n; args = a; }
    void gerarPython(int nivel) override {
        std::string op = normalizarNome(nome);
        if (op == "+" || op == "-" || op == "*" || op == "/" || 
            op == "<" || op == ">" || op == "<=" || op == ">=" || op == "==") {
            if (args.size() == 2) {
                std::cout << "("; args[0]->gerarPython(0); std::cout << " " << op << " "; args[1]->gerarPython(0); std::cout << ")";
            } else if (args.size() > 2) {
                std::cout << "(";
                for (size_t i = 0; i < args.size(); ++i) {
                    args[i]->gerarPython(0);
                    if (i + 1 < args.size()) std::cout << " " << op << " ";
                }
                std::cout << ")";
            } else if (op == "-" && args.size() == 1) {
                std::cout << "(-"; args[0]->gerarPython(0); std::cout << ")";
            }
        } else if (op == "not") {
            std::cout << "not ("; args[0]->gerarPython(0); std::cout << ")";
        } else if (op == "and" || op == "or") {
            std::cout << "(";
            for (size_t i = 0; i < args.size(); ++i) {
                args[i]->gerarPython(0);
                if (i + 1 < args.size()) std::cout << " " << op << " ";
            }
            std::cout << ")";
        } else {
            std::cout << op << "(";
            for (size_t i = 0; i < args.size(); ++i) {
                args[i]->gerarPython(0);
                if (i + 1 < args.size()) std::cout << ", ";
            }
            std::cout << ")";
        }
    }
    
    std::string verificarContexto() override {
        std::vector<std::string> tiposArgs;
        for (auto& arg : args) {
            std::string t = arg->verificarContexto();
            if (t == "") return ""; 
            tiposArgs.push_back(t);
        }

        if (nome == "+" || nome == "-" || nome == "*" || nome == "/") {
            for (const auto& t : tiposArgs) {
                if (t != "number" && t != "any") {
                    std::cerr << "ERRO DE TIPO (Linha " << linha << ", Coluna " << coluna << "):O operador '" << nome << "' exige operandos numericos. Encontrado '" << t << "'.\n";
                    return "";
                }
            }
            return "number";
        }
        
        if (nome == "<" || nome == ">" || nome == "<=" || nome == ">=" || nome == "=") {
            for (const auto& t : tiposArgs) {
                if (t != "number" && t != "any") {
                    std::cerr << "ERRO DE TIPO (Linha " << linha << ", Coluna " << coluna << "): O operador '" << nome << "' exige comparacoes numericas. Encontrado '" << t << "'.\n";
                    return "";
                }
            }
            return "boolean";
        }

        return "any"; 
    }
};

#endif
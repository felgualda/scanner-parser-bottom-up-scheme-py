#ifndef AST_H
#define AST_H

#include <iostream>
#include <string>
#include <vector>
#include <unordered_set>
#include <algorithm>

extern std::vector<std::unordered_set<std::string>> tabelaSimbolos;

inline std::string normalizarNome(std::string nome) {
    std::string s = nome;
    std::replace(s.begin(), s.end(), '-', '_');
    std::replace(s.begin(), s.end(), '!', '_');
    std::replace(s.begin(), s.end(), '?', '_');
    if (s == "=") return "==";
    return s;
}

inline void imprimirIndentacao(int nivel) {
    for(int i = 0; i < nivel; ++i) std::cout << "    ";
}

struct DoVar {
    std::string var;
    class Expressao* init;
    class Expressao* step;
};

class Expressao {
public:
    virtual ~Expressao() {}
    virtual void gerarPython(int nivel = 0) = 0;
    virtual bool verificarContexto() = 0;
};

class Numero : public Expressao {
    int valor;
public:
    Numero(int v) { valor = v; }
    void gerarPython(int nivel) override { std::cout << valor; }
    bool verificarContexto() override { return true; }
};

class Variavel : public Expressao {
    std::string nome;
public:
    Variavel(std::string n) { nome = n; }
    void gerarPython(int nivel) override { std::cout << normalizarNome(nome); }
    bool verificarContexto() override { return true; }
};

class Lambda : public Expressao {
    std::vector<std::string> params;
    Expressao* corpo;
public:
    Lambda(std::vector<std::string> p, Expressao* c) { params = p; corpo = c; }
    void gerarPython(int nivel) override {
        std::cout << "(";
        for (size_t i = 0; i < params.size(); ++i) {
            std::cout << normalizarNome(params[i]);
            if (i + 1 < params.size()) std::cout << ", ";
        }
        std::cout << "):\n";
        imprimirIndentacao(nivel + 1);
        std::cout << "return ";
        corpo->gerarPython(nivel + 1);
    }
    bool verificarContexto() override { return true; }
};

class Define : public Expressao {
    std::string nome;
    Expressao* valor;
public:
    Define(std::string n, Expressao* v) { nome = n; valor = v; }
    void gerarPython(int nivel) override {
        imprimirIndentacao(nivel);
        Lambda* lamb = dynamic_cast<Lambda*>(valor);
        if (lamb) {
            std::cout << "def " << normalizarNome(nome);
            lamb->gerarPython(nivel);
            std::cout << "\n";
        } else {
            std::cout << normalizarNome(nome) << " = ";
            valor->gerarPython(nivel);
            std::cout << "\n";
        }
    }
    bool verificarContexto() override { return true; }
};

class LetStar : public Expressao {
    std::vector<std::pair<std::string, Expressao*>> bindings;
    Expressao* corpo;
public:
    LetStar(std::vector<std::pair<std::string, Expressao*>> b, Expressao* c) { bindings = b; corpo = c; }
    void gerarPython(int nivel) override {
        std::cout << "\n";
        for (auto& bind : bindings) {
            imprimirIndentacao(nivel);
            std::cout << normalizarNome(bind.first) << " = ";
            bind.second->gerarPython(0);
            std::cout << "\n";
        }
        imprimirIndentacao(nivel);
        corpo->gerarPython(nivel);
    }
    bool verificarContexto() override { return true; }
};

class DoLoop : public Expressao {
    std::vector<DoVar> vars;
    Expressao* condicao_parada;
    Expressao* resultado;
    Expressao* corpo;
public:
    DoLoop(std::vector<DoVar> v, Expressao* cond, Expressao* res, Expressao* c) 
        { vars = v; condicao_parada = cond; resultado = res; corpo = c; }
    void gerarPython(int nivel) override {
        std::cout << "\n";
        for (auto& v : vars) {
            imprimirIndentacao(nivel);
            std::cout << normalizarNome(v.var) << " = ";
            v.init->gerarPython(0);
            std::cout << "\n";
        }
        imprimirIndentacao(nivel);
        std::cout << "while not (";
        condicao_parada->gerarPython(0);
        std::cout << "):\n";
        
        if (corpo) {
            imprimirIndentacao(nivel + 1);
            corpo->gerarPython(nivel + 1);
            std::cout << "\n";
        }
        
        for (auto& v : vars) {
            imprimirIndentacao(nivel + 1);
            std::cout << normalizarNome(v.var) << " = ";
            v.step->gerarPython(0);
            std::cout << "\n";
        }
        
        if (resultado) {
            imprimirIndentacao(nivel);
            std::cout << "return ";
            resultado->gerarPython(nivel);
        }
    }
    bool verificarContexto() override { return true; }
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
    bool verificarContexto() override { return true; }
};

class GenericCall : public Expressao {
    std::string nome;
    std::vector<Expressao*> args;
public:
    GenericCall(std::string n, std::vector<Expressao*> a) { nome = n; args = a; }
    void gerarPython(int nivel) override {
        std::string op = normalizarNome(nome);
        if (op == "+" || op == "*" || op == "==" || op == "!=") {
            if (args.size() == 2) {
                std::cout << "("; args[0]->gerarPython(0); std::cout << " " << op << " "; args[1]->gerarPython(0); std::cout << ")";
            }
        } else if (op == "not") {
            std::cout << "not ("; args[0]->gerarPython(0); std::cout << ")";
        } else {
            std::cout << op << "(";
            for (size_t i = 0; i < args.size(); ++i) {
                args[i]->gerarPython(0);
                if (i + 1 < args.size()) std::cout << ", ";
            }
            std::cout << ")";
        }
    }
    bool verificarContexto() override { return true; }
};

#endif
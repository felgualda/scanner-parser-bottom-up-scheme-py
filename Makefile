# Configurações de Compiladores e Caminhos
BISON = bison
FLEX = flex
CXX = g++
TEST_DIR = examples
OUTPUT = tradutor

# Pega todos os arquivos .scm dentro da pasta de testes
TEST_FILES = $(wildcard $(TEST_DIR)/*.scm)

# Alvo padrão
all: $(OUTPUT)

# Gera o parser usando Bison
parser.tab.c parser.tab.h: parser.y
	@echo "Gerando parser com Bison..."
	$(BISON) -d parser.y

# Gera o scanner usando Flex (depende do parser.tab.h para os tokens)
lex.yy.c: scanner.l parser.tab.h
	@echo "Gerando scanner com Flex..."
	$(FLEX) scanner.l

# Compila o tradutor executável
$(OUTPUT): parser.tab.c lex.yy.c
	@echo "Compilando o tradutor..."
	$(CXX) parser.tab.c lex.yy.c -o $(OUTPUT)

# Bateria de testes interativa
test: $(OUTPUT)
	@echo "Iniciando testes em $(TEST_DIR)..."
	@for file in $(TEST_FILES); do \
		echo "\n--------------------------------------------------"; \
		echo "Testando: $$file"; \
		echo "Executando: ./$(OUTPUT) < $$file > saida.py"; \
		./$(OUTPUT) < $$file > saida.py; \
		echo "--------------------------------------------------"; \
		echo "Pressione ENTER para o proximo teste..."; \
		read _ ; \
	done
	@echo "\nBateria de testes concluida!"

# Limpeza dos arquivos compilados e gerados
clean:
	@echo "Limpando ambiente..."
	rm -f parser.tab.c parser.tab.h lex.yy.c $(OUTPUT)

.PHONY: all test clean
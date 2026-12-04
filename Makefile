# ============================================================
# Makefile - Compilador C-
# ------------------------------------------------------------
# Alvos:
#   make          -> compila tudo e gera o executavel ./cminus
#   make test     -> roda o compilador nos exemplos de tests/
#   make clean    -> apaga binarios e arquivos gerados
#
# Requer: flex, bison, gcc
# ============================================================

CC      = gcc
CFLAGS  = -std=c99 -Wall -Wextra -g -Iinclude
BISON   = bison
FLEX    = flex

SRC_DIR = src
BIN     = cminus

# fontes C "normais"
C_SOURCES = $(SRC_DIR)/main.c \
            $(SRC_DIR)/ast.c \
            $(SRC_DIR)/symtab.c \
            $(SRC_DIR)/semantic.c \
            $(SRC_DIR)/codegen.c

# arquivos gerados por flex/bison
GEN = $(SRC_DIR)/parser.tab.c $(SRC_DIR)/parser.tab.h $(SRC_DIR)/lex.yy.c

all: $(BIN)

# 1) Bison gera parser.tab.c e parser.tab.h (-d = gera o header)
$(SRC_DIR)/parser.tab.c $(SRC_DIR)/parser.tab.h: $(SRC_DIR)/parser.y
	$(BISON) -d -o $(SRC_DIR)/parser.tab.c $(SRC_DIR)/parser.y

# 2) Flex gera lex.yy.c (depende do header do bison p/ os tokens)
$(SRC_DIR)/lex.yy.c: $(SRC_DIR)/scanner.l $(SRC_DIR)/parser.tab.h
	$(FLEX) -t $(SRC_DIR)/scanner.l > $(SRC_DIR)/lex.yy.c

# 3) Link final
$(BIN): $(GEN) $(C_SOURCES)
	$(CC) $(CFLAGS) -o $(BIN) \
	    $(SRC_DIR)/parser.tab.c $(SRC_DIR)/lex.yy.c $(C_SOURCES)

test: $(BIN)
	@echo "===> gcd.cm";  ./$(BIN) tests/gcd.cm  || true
	@echo "===> sort.cm"; ./$(BIN) tests/sort.cm || true

clean:
	rm -f $(BIN) $(GEN) *.o $(SRC_DIR)/*.o ast.png *.dot

.PHONY: all test clean

# Compilador para a Linguagem C−

Projeto final da disciplina de **Compiladores** (UNIFESP) — Prof. Dr. Rodrigo Colnago Contreras.
Implementação de um compilador para a linguagem didática **C−** (Apêndice A do livro de
Kenneth C. Louden), em **C**, usando **Flex** e **Bison**.

## Integrantes

- Gabriel Vaz Baruel - 176.323
- Luiza Dugois Silva Alves - 177.115
- Pedro Henrique Novello D'Elia Porto de Almeida - 176.620

## O que o compilador faz

Dado um programa `.cm` em C−, o compilador executa as fases e, ao final, imprime:

1. **Tabela de Símbolos** completa;
2. **AST** (árvore sintática abstrata) em texto indentado e, opcionalmente, em `.dot` (Graphviz);
3. **Código Intermediário** de três endereços (quádruplas).

Erros são reportados nos formatos exigidos:

```
ERRO LEXICO: "lexema" - LINHA: X
ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
ERRO SEMANTICO: identificador "id" - LINHA: X
```

## Como compilar e executar

Pré-requisitos: `flex`, `bison`, `gcc`, `make`.

```bash
make                       # compila e gera ./cminus
./cminus tests/gcd.cm      # roda o compilador num programa C-
./cminus tests/gcd.cm --dot ast.dot   # tambem gera a AST em Graphviz
dot -Tpng ast.dot -o ast.png          # transforma o .dot em imagem (opcional)
make test                  # roda nos exemplos de tests/
make clean                 # limpa binarios e arquivos gerados
```

### Observações para Windows (MinGW)

No MinGW/MSYS o comando do make chama-se **`mingw32-make`** (use-o no lugar de `make`).

Se o Flex/Bison estiverem instalados numa pasta **com espaço no caminho**
(ex.: `C:\Flex Windows\...`), o Bison falha com erros do tipo
`m4: cannot open ...` porque o espaço quebra o caminho interno. Solução:
apontar `BISON_PKGDATADIR` para o caminho SEM espaço (nome curto 8.3). Exemplo:

```powershell
# descubra o nome curto da pasta:  cmd /c dir /x C:\
setx BISON_PKGDATADIR "C:\FLEXWI~1\Bison\share\bison"
# feche e reabra o terminal; depois:
mingw32-make
```

### Nota sobre a versão do Bison

A gramática foi escrita para ser compatível com **Bison 2.x** (versao comum no
pacote Flex/Bison para Windows). Por isso usamos `%nonassoc LOWER_THAN_ELSE`
(em vez de `%precedence`) para o *dangling else* e `/* vazio */` para regras
vazias (em vez de `%empty`, que só existe no Bison 3.x).

## Estrutura do projeto

```
include/   headers = CONTRATOS entre as fases (combinar antes de codar!)
  globals.h   tipos de token, tipos de no da AST, tipos int/void
  ast.h       no da AST + construtores + impressao
  symtab.h    API da tabela de simbolos
  semantic.h  API do analisador semantico
  codegen.h   API do gerador de codigo de 3 enderecos
src/
  scanner.l   [A] analisador lexico (Flex)
  parser.y    [B] analisador sintatico (Bison) + construcao da AST
  ast.c       [B] implementacao dos nos + impressao (texto e .dot)
  symtab.c    [C] tabela de simbolos (hash + pilha de escopos)
  semantic.c  [C] analise semantica
  codegen.c   [C] geracao de quadruplas
  main.c      [A] orquestra as fases
tests/        programas C- de exemplo (gcd, sort) e casos de erro
```

## Divisão de tarefas

> **Fase 0 (todos juntos):** revisar e aprovar os headers em `include/`.
> Eles são a "fronteira" entre as fases. Só depois de aprovados cada um
> trabalha em paralelo, programando contra a interface.

### Pessoa A — Scanner + infraestrutura
- `src/scanner.l`: tokens de C−, contagem de linha, comentários, erro léxico.
- `src/main.c`: leitura do arquivo e orquestração das fases.
- `Makefile` e manutenção da estrutura do repositório.

### Pessoa B — Parser + AST
- `src/parser.y`: as 29 regras da gramática BNF, precedência, *dangling else*,
  recuperação de erro sintático, ações que **constroem** a AST.
- `src/ast.c`: construtores de nó e impressão da AST (texto + Graphviz).

### Pessoa C — Tabela de Símbolos + Semântico + Código Intermediário
- `src/symtab.c`: tabela com pilha de escopos.
- `src/semantic.c`: variável não declarada, redeclaração, tipos, regras de
  `main`/`input`/`output`.
- `src/codegen.c`: quádruplas (if/while/call/vetor) no padrão do material de apoio.

Cada arquivo tem comentários `// TODO(A/B/C)` marcando o que falta completar.

## Notas de implementação

- **Tipos de C−:** só existem `int` e `void` (sem float/bool). Não copiar
  `T_FLOAT`/`TIPO_REAL` dos exemplos de calculadora do professor.
- **Não é interpretador:** o compilador NÃO executa a conta; ele só constrói a
  AST, checa a semântica e **emite** código de 3 endereços.
- **Mensagem "esperado" no erro sintático:** para preencher o `esperado "token"`
  com precisão, habilite as mensagens detalhadas do Bison adicionando no
  `parser.y` a diretiva `%define parse.error verbose` (e trate a string recebida
  em `yyerror`). Decidir em grupo o nível de detalhe.
- **Impressão da tabela com todos os escopos:** ver a NOTA em `symtab.c`
  (`st_leaveScope`). Para listar escopos já encerrados, guarde-os numa lista em
  vez de liberá-los imediatamente.

## Padrões de geração de código (material do professor)

```
if   -> ifFalse t goto Lelse ; <entao> ; goto Lend ; Lelse: <senao> ; Lend:
while -> L1: t = cond ; ifFalse t goto L2 ; <corpo> ; goto L1 ; L2:
call  -> param a1 ; ... ; param an ; t = call f, n
vetor -> t = i * 4 ; x[t]
```

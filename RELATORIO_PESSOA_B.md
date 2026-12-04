# Relatório — Pessoa B: Parser (Bison) + AST

Projeto final de **Compiladores** (UNIFESP) — compilador da linguagem didática **C−**
(Apêndice A de Kenneth C. Louden), em **C** com **Flex** e **Bison**.

Este documento cobre a parte da **Pessoa B**: o analisador sintático (`src/parser.y`) e a
árvore sintática abstrata (`src/ast.c`). Todas as saídas abaixo foram copiadas de execuções
reais do compilador.

Ambiente de build alvo: **Bison 2.x** (ex.: 2.4.1), **Flex 2.5.x** e **GCC**. O `parser.y`
foi escrito para ser compatível com Bison 2.x: usa `%error-verbose`, `%nonassoc` e
`/* vazio */` em vez de `%define parse.error verbose`, `%precedence` e `%empty` (que só
existem no Bison 3.x). Também compila sem alterações em Bison 3.x.

---

## 1. Papel da Pessoa B no fluxo

```
scanner.l (Pessoa A)        parser.y + ast.c (Pessoa B)         semantic/codegen (Pessoa C)
   tokens         ──►   aplica as 29 regras da BNF e      ──►   recebem a AST pronta
 (ID, NUM, IF…)          constroi a AST (TreeNode)               (tabela, tipos, 3 endereços)
```

- **Entrada desta fase:** o fluxo de tokens produzido pelo scanner (via `yylex`), mais a
  linha corrente em `yylineno`.
- **Saída desta fase:** uma única árvore `TreeNode *` (a raiz é devolvida por `parse()`),
  além das mensagens de **erro sintático** no formato exigido.
- O parser **não** consulta a tabela de símbolos nem checa tipos; isso é da Pessoa C. A
  Pessoa B só reconhece a estrutura e monta a árvore.

`parse()` (final do `parser.y`) chama `yyparse()` e devolve `savedTree`, que a regra inicial
`programa` preenche.

---

## 2. As 29 regras da BNF no Bison

Cada produção do Apêndice A (págs. 494-497) virou uma regra Bison com uma ação que constrói
o nó correspondente. Pontos não triviais:

**Listas via `sibling`.** `declaracao-lista`, `local-declaracoes`, `statement-lista` e
`arg-lista` são listas. Em vez de nós "lista", encadeamos os elementos pelo ponteiro
`sibling` do próprio `TreeNode` (modelo Louden). A ação percorre até o fim da lista e anexa o
novo elemento:

```c
declaracao_lista
    : declaracao_lista declaracao
          { if ($1 == NULL) $$ = $2;
            else if ($2 == NULL) $$ = $1;   /* $2 pode ser NULL (erro recuperado) */
            else { TreeNode *t = $1; while (t->sibling) t = t->sibling;
                   t->sibling = $2; $$ = $1; } }
    | declaracao { $$ = $1; }
    ;
```

**`params` e `void`.** `params -> param-lista | void`. Quando a lista de parâmetros é
literalmente `void` (função sem parâmetros), devolvemos `NULL` (sem filhos de parâmetro),
distinguindo de uma função com parâmetros reais.

**`var` simples vs vetor.** A regra 19 `var -> ID | ID [ expressao ]` gera dois tipos de nó:
`IdK` (nome simples) e `SubscriptK` (acesso indexado, com o índice em `child[0]`).

**`ativacao` como `CallK`.** `ID ( args )` vira um nó `StmtK/CallK` (ver decisão em §8), com a
lista de argumentos encadeada por `sibling` em `child[0]`.

A gramática é gerada **sem nenhum conflito** shift/reduce ou reduce/reduce
(`bison -Wall` silencioso).

---

## 3. Precedência e associatividade

Não usamos diretivas de precedência para os operadores aritméticos: a precedência e a
associatividade **à esquerda** saem da forma como as regras 22 e 24 são recursivas à
esquerda e empilhadas em níveis:

```
soma-expressao -> soma-expressao soma term | term     (nível + -)
term           -> term mult factor | factor            (nível * /, mais interno)
factor         -> ( exp ) | var | ativacao | NUM
```

- Recursão à esquerda em `soma-expressao` e `term` ⇒ `+ - * /` associam **à esquerda**.
- Como `* /` ficam num nível mais interno (`term`) do que `+ -` (`soma-expressao`), a
  multiplicação/divisão tem **maior precedência**.

Exemplo real — a AST de `u - u/v*v` (de `gcd.cm`) é `u - ((u/v)*v)`:

```
Op: -
  Id: u
  Op: *
    Op: /
      Id: u
      Id: v
    Id: v
```

(O `-` é a raiz; à direita dele vem `*`, cujo filho esquerdo é `/`.)

---

## 4. Dangling else

O conflito clássico: em `if (c) if (d) S1 else S2`, o `else` poderia casar com o primeiro ou
o segundo `if`. A regra de C− (e da maioria das linguagens) é casar com o `if` **mais
próximo** (aninhamento mais interno). Resolvemos por precedência de token:

```bison
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE
...
selecao_decl
    : IF LPAREN expressao RPAREN statement   %prec LOWER_THAN_ELSE   /* if sem else */
    | IF LPAREN expressao RPAREN statement ELSE statement            /* if com else */
```

Como `ELSE` é declarado **depois** de `LOWER_THAN_ELSE`, tem precedência maior; ao ver um
`ELSE` na entrada, o Bison prefere **deslocar** (shift) em vez de reduzir a regra do
if-sem-else — ou seja, o `else` gruda no `if` mais interno. Resultado: 0 conflitos.

> Nota: usamos `%nonassoc` por compatibilidade com Bison 2.x. No Bison 3.x o idiomático
> seria `%precedence`, que teria exatamente o mesmo efeito aqui.

---

## 5. Construção da AST — modelo de nó único (Louden)

`include/ast.h` define um **único** tipo de nó, `TreeNode`, com:

- `nodekind ∈ {StmtK, ExpK, DeclK}` e um `kind` (union de `StmtKind`/`ExpKind`/`DeclKind`);
- `child[MAXCHILDREN]` (3 filhos) e `sibling` (lista de irmãos);
- `attr` (union: `op` do operador, `val` de NUM, `name` de ID);
- `lineno` (linha de origem) e `type` (preenchido depois pela Pessoa C).

Os construtores (`newStmtNode`/`newExpNode`/`newDeclNode`) inicializam o nó e carimbam
`lineno = yylineno` (a linha mantida pelo scanner), o que alimenta as mensagens de erro e a
coluna "Linhas" da tabela de símbolos.

**Tamanho do vetor guardado como `ConstK`.** Em `int x[10];`, o tamanho não pode ser
descartado (semântico/codegen precisam). Guardamos o tamanho como um nó `ConstK` em
`child[0]` do nó `ArrVarK` (modelo Louden):

```c
var_declaracao
    : tipo_especificador ID LBRACK NUM RBRACK SEMI
        { $$ = newDeclNode(ArrVarK);
          $$->attr.name = $2;
          $$->type = Integer;                 /* vetor em C- e' sempre int */
          TreeNode *tam = newExpNode(ConstK);
          tam->attr.val = $4; tam->type = Integer;
          $$->child[0] = tam; }               /* <-- tamanho como filho ConstK */
```

Confirmação pela saída `.dot` de `int x[10];` (o nó `var x[]` tem o filho `10`):

```dot
n0 [label="var x[]"];
n1 [label="10"];
n0 -> n1;
```

---

## 6. Impressão da AST

Duas saídas, ambas em `ast.c`:

**Texto indentado** (`printTree`) — 2 espaços por nível. Trecho real de `gcd.cm`:

```
Decl func: gcd (int)
  Param: u (int)
  Param: v (int)
  Bloco composto
    If
      Op: ==
        Id: v
        Const: 0
      Return
        Id: u
      Return
        Chamada: gcd
          Id: v
          Op: -
            Id: u
            Op: *
              Op: /
                Id: u
                Id: v
              Id: v
```

**Graphviz** (`printTreeDot`) — acionado por `--dot arquivo.dot`; filhos com aresta cheia,
irmãos com aresta tracejada. Gera a imagem com `dot -Tpng arquivo.dot -o ast.png`.

---

## 7. Recuperação de erro e formato da mensagem

**Recuperação.** Sem tratamento, o parser abortaria no primeiro erro. Usamos o token especial
`error` do Bison com `yyerrok`, em pontos de sincronização que **não introduzem conflito**:

```bison
declaracao   : ... | error SEMI { $$ = NULL; yyerrok; } ;   /* declaração global */
statement    : ... | error SEMI { $$ = NULL; yyerrok; } ;   /* comando em bloco  */
selecao_decl : ... | IF    LPAREN error RPAREN statement { ... yyerrok; } ;
iteracao_decl: ... | WHILE LPAREN error RPAREN statement { ... yyerrok; } ;
```

Assim o parser descarta tokens até o ponto de sincronização (`;` ou `)`), reporta o erro e
**continua** analisando o resto. Exemplo real (dois erros num só arquivo — o parser não parou
no primeiro):

```
ERRO SINTATICO: token inesperado "a", esperado ";" - LINHA: 4
ERRO SINTATICO: token inesperado "}", esperado "EOF" - LINHA: 5
```

**Formato exato da mensagem.** Para preencher o campo `esperado "token"` precisamos da lista
de tokens esperados, que o Bison só monta com a diretiva (sintaxe Bison 2.x):

```bison
%error-verbose
```

Também demos **nomes legíveis** aos tokens (`%token SEMI ";"`, `%token LPAREN "("`,
`%token <name> ID "id"`, …) para a mensagem usar os símbolos reais da linguagem. O scanner
continua retornando só os NOMES (`SEMI`, `ID`), então isto **não afeta a Pessoa A**.

O `yyerror` recebe do Bison uma string como `syntax error, unexpected "id", expecting ";" or "["`.
No Bison 2.x os nomes-literais saem **envoltos em aspas duplas**. Extraímos o **primeiro**
token depois de `expecting ` (até o primeiro `" or "` ou `,`), **removemos as aspas** que o
Bison colocou e reimprimimos entre aspas duplas no formato exigido; o "inesperado" vem de
`yytext`. Há ainda uma humanização: o Bison 2.x usa `$end` para fim de arquivo, que
traduzimos para `EOF`.

```c
char esperado[64];
if (extrairEsperado(msg, esperado, sizeof(esperado)))
    printf("ERRO SINTATICO: token inesperado \"%s\", esperado \"%s\" - LINHA: %d\n",
           inesperado, esperado, yylineno);
else   /* erro ja' recuperado, sem lista de esperados: formato curto */
    printf("ERRO SINTATICO: token inesperado \"%s\" - LINHA: %d\n",
           inesperado, yylineno);
```

Saídas reais dos casos de teste:

```
# tests/erros/erro_sintatico_1.cm  (falta ';' apos 'int a')
ERRO SINTATICO: token inesperado "a", esperado ";" - LINHA: 4

# tests/erros/erro_sintatico_2.cm  (expressao incompleta 'x = 5 + ;')
ERRO SINTATICO: token inesperado ";", esperado "id" - LINHA: 4

# tests/erros/erro_sintatico_3.cm  (condicao mal-formada 'if (x + )')
ERRO SINTATICO: token inesperado ")", esperado "id" - LINHA: 5
```

---

## 8. Decisões de projeto e trade-offs

- **`CallK` modelado como `StmtK`.** `globals.h` declara `CallK` dentro de `StmtKind`, e as
  fases da Pessoa C esperam isso. Uma chamada aparece tanto como comando (`output(...)`)
  quanto como valor (`output(gcd(x,y))`); manter `CallK` como `StmtK` respeita o contrato e
  evita reescrever `globals.h`.

- **Gramática sem conflitos.** A precedência/associatividade sai da recursão à esquerda
  fatorada em níveis (`soma-expressao`/`term`/`factor`), e o dangling else é resolvido por
  `%nonassoc`. Resultado: o Bison gera o parser **sem reportar nenhum conflito**.

- **Descartei a regra `LBRACE error RBRACE` em `composto_decl`.** Ela conflita com o
  `statement: error SEMI` (ambas tentam recuperar dentro de um bloco), gerando um
  shift/reduce conflict. Como a meta é zero conflitos e o `error SEMI` já cobre comandos
  mal-formados dentro do bloco, a regra de bloco foi deixada de fora de propósito.

- **`void x;` passa no parser.** Sintaticamente `tipo_especificador` aceita `void`, então
  `void x;` é uma `var-declaracao` válida para o parser. Rejeitar `void` em variável é regra
  **semântica** (Pessoa C), não sintática — por isso o parser não a barra.

- **Compatibilidade com Bison 2.x.** O `.y` evita diretivas exclusivas do Bison 3.x:
  `%error-verbose` (em vez de `%define parse.error verbose`), `%nonassoc` (em vez de
  `%precedence`) e regras vazias escritas como `/* vazio */` (em vez de `%empty`). Assim o
  parser gera corretamente no Bison 2.4.1 do ambiente — e também em Bison 3.x.

---

## 9. Exemplos de uso

Build e execução:

```bash
make                       # gera ./cminus (bison + flex + gcc)
./cminus tests/gcd.cm      # imprime Tabela de Simbolos, AST e Codigo Intermediario
./cminus tests/gcd.cm --dot ast.dot
dot -Tpng ast.dot -o ast.png
```

`bison -d -o src/parser.tab.c src/parser.y` (Bison 2.4.1) roda **sem conflitos**.
Os arquivos da Pessoa B (`parser.y` → `parser.tab.c`, e `ast.c`) compilam **sem warnings**;
os avisos do build vêm apenas do `scanner.l` (Pessoa A) e do `lex.yy.c` gerado pelo Flex.

**AST de `gcd.cm`** — ver §3 e §6 (precedência e dangling else corretos).

**AST de `sort.cm`** — vetores aparecem como `Decl vetor: x[] (int)` e parâmetros vetor como
`Param vetor: a[] (int)`; os acessos `a[i]`, `x[i]` viram nós `SubscriptK` com o índice como
filho.

**Casos de erro** — ver §7 (três casos sintáticos no formato exato, com recuperação).

---

## 10. Roteiro sugerido de apresentação (foco Pessoa B)

**(1) Onde entro no compilador?** Entre o scanner e o semântico: recebo tokens, aplico as 29
regras da BNF e entrego uma AST (`TreeNode *`). Não checo tipos nem escopo.

**(2) Como as 29 regras viram Bison?** Uma regra por produção; listas (declarações, comandos,
argumentos) são encadeadas por `sibling` em vez de nós-lista.

**(3) Precedência sem `%left`/`%right`?** Sim: a recursão à esquerda em `soma-expressao` e
`term` dá associatividade à esquerda, e os níveis da gramática dão a precedência. Mostro
`u - u/v*v` virando `u - ((u/v)*v)` na AST.

**(4) Dangling else?** `%nonassoc LOWER_THAN_ELSE` vs `%nonassoc ELSE`: o `else` casa com
o `if` mais próximo; zero conflitos.

**(5) Como é a AST?** Nó único do Louden (`nodekind` + `kind` + `child[]` + `sibling` +
`attr` + `type`). O tamanho de vetor é um filho `ConstK` do nó `ArrVarK`.

**(6) Impressão?** Texto indentado (`printTree`) e Graphviz (`printTreeDot`, via `--dot`).

**(7) Recuperação de erro?** Token `error` + `yyerrok` sincronizando em `;` e `)`; o parser
reporta e continua (mostro dois erros num arquivo só).

**(8) Formato da mensagem?** `%error-verbose` + nomes-literais de token; o `yyerror` extrai
o primeiro "esperado", tira as aspas que o Bison 2.x poe e imprime
`ERRO SINTATICO: token inesperado "x", esperado "y" - LINHA: N`.

**(9) Por que zero conflitos / por que largar `LBRACE error RBRACE`?** Essa regra conflitava
com `statement: error SEMI`; mantê-la quebraria a meta de 0 conflitos, e o `error SEMI` já
cobre o caso.

**(10) Por que `void x;` passa?** É erro **semântico** (Pessoa C), não sintático.

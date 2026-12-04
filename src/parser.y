/* ============================================================
 * parser.y  -  Analisador Sintatico do C-  (Bison)
 * ------------------------------------------------------------
 * [Pessoa B]
 * Implementa a gramatica BNF do Apendice A (Louden), as 29 regras,
 * e constroi a AST chamando os construtores de ast.h.
 *
 * Recursos da Pessoa B implementados aqui:
 *   - 29 regras da BNF, fieis ao Apendice A (pags. 494-497)
 *   - precedencia/associatividade por recursao a esquerda (regras 22 e 24)
 *   - dangling else por precedencia (%nonassoc LOWER_THAN_ELSE / ELSE)
 *   - construcao da AST (inclusive tamanho do vetor como no' ConstK)
 *   - recuperacao de erro com o token especial 'error' + yyerrok
 *   - mensagem de erro no formato exigido, via %error-verbose
 *
 * Compilar com:  bison -d -o src/parser.tab.c src/parser.y
 * Compativel com Bison 2.x (usa %error-verbose, %nonassoc e /* vazio *\/
 * em vez de %define parse.error verbose, %precedence e %empty do 3.x).
 * ============================================================ */

%{
#include "globals.h"
#include "ast.h"
#include <string.h>

extern int yylex(void);
extern int yylineno;
extern char *yytext;

static TreeNode *savedTree;   /* raiz da AST, resultado do parsing */

void yyerror(const char *msg);
%}

/* valor semantico dos tokens/nao-terminais */
%union {
    TreeNode *node;   /* para nao-terminais que constroem AST */
    int       val;    /* para NUM */
    char     *name;   /* para ID  */
    int       op;     /* para repassar o operador lexico       */
}

/* Mensagem de erro detalhada: o Bison monta a lista de tokens esperados.
 * Usamos %error-verbose, compativel com Bison 2.x
 * (o equivalente 3.x seria: %define parse.error verbose). */
%error-verbose

/* ---- Tokens (os MESMOS nomes usados no scanner.l) ----
 * Os literais entre aspas dao nomes legiveis aos tokens para que a
 * mensagem de "esperado" use os simbolos reais da linguagem (";", "(", ...).
 * O scanner continua retornando apenas os NOMES (SEMI, ID, ...), entao
 * isto NAO afeta a Pessoa A. */
%token IF     "if"
%token ELSE   "else"
%token INT    "int"
%token RETURN "return"
%token VOID   "void"
%token WHILE  "while"
%token <name> ID  "id"
%token <val>  NUM "num"
%token PLUS   "+"
%token MINUS  "-"
%token TIMES  "*"
%token OVER   "/"
%token LT     "<"
%token LE     "<="
%token GT     ">"
%token GE     ">="
%token EQ     "=="
%token NE     "!="
%token ASSIGN "="
%token SEMI   ";"
%token COMMA  ","
%token LPAREN "("
%token RPAREN ")"
%token LBRACK "["
%token RBRACK "]"
%token LBRACE "{"
%token RBRACE "}"

/* resolve o "dangling else": casa o else com o if mais proximo
 * (aninhamento mais interno). ELSE tem precedencia maior que a regra
 * do if-sem-else, marcada com %prec LOWER_THAN_ELSE.
 * Usamos %nonassoc (compativel com Bison 2.x); o equivalente 3.x
 * seria %precedence. */
%nonassoc LOWER_THAN_ELSE
%nonassoc ELSE

/* tipos dos nao-terminais que produzem no' da AST */
%type <node> programa declaracao_lista declaracao var_declaracao
%type <node> fun_declaracao params param_lista param
%type <node> composto_decl local_declaracoes statement_lista statement
%type <node> expressao_decl selecao_decl iteracao_decl retorno_decl
%type <node> expressao var simples_expressao soma_expressao term factor
%type <node> ativacao args arg_lista
%type <op>   relacional soma mult tipo_especificador

%start programa

%%

/* 1. programa -> declaracao-lista */
programa
    : declaracao_lista          { savedTree = $1; }
    ;

/* 2. declaracao-lista -> declaracao-lista declaracao | declaracao */
declaracao_lista
    : declaracao_lista declaracao
          {   /* encadeia via sibling (lista de declaracoes) */
              if ($1 == NULL) { $$ = $2; }
              else if ($2 == NULL) { $$ = $1; }
              else {
                  TreeNode *t = $1;
                  while (t->sibling != NULL) t = t->sibling;
                  t->sibling = $2;
                  $$ = $1;
              }
          }
    | declaracao                { $$ = $1; }
    ;

/* 3. declaracao -> var-declaracao | fun-declaracao
 * Recuperacao: uma declaracao global mal-formada e' sincronizada no ';'. */
declaracao
    : var_declaracao            { $$ = $1; }
    | fun_declaracao            { $$ = $1; }
    | error SEMI                { $$ = NULL; yyerrok; }
    ;

/* 4/5. var-declaracao + tipo-especificador */
var_declaracao
    : tipo_especificador ID SEMI
          {   $$ = newDeclNode(VarK);
              $$->attr.name = $2;
              $$->type = ($1 == INT) ? Integer : Void;
          }
    | tipo_especificador ID LBRACK NUM RBRACK SEMI
          {   $$ = newDeclNode(ArrVarK);
              $$->attr.name = $2;
              $$->type = Integer;   /* vetor em C- e' sempre int (Louden, pag. 495) */
              /* guarda o tamanho do vetor como no' ConstK em child[0] (modelo Louden),
               * porque semantico/codegen precisam dessa informacao. */
              TreeNode *tam = newExpNode(ConstK);
              tam->attr.val = $4;
              tam->type = Integer;
              $$->child[0] = tam;
          }
    ;

tipo_especificador
    : INT                       { $$ = INT;  }
    | VOID                      { $$ = VOID; }
    ;

/* 6. fun-declaracao -> tipo ID ( params ) composto-decl */
fun_declaracao
    : tipo_especificador ID LPAREN params RPAREN composto_decl
          {   $$ = newDeclNode(FunK);
              $$->attr.name = $2;
              $$->type = ($1 == INT) ? Integer : Void;
              $$->child[0] = $4;   /* params        */
              $$->child[1] = $6;   /* corpo         */
          }
    ;

/* 7/8/9. params / param-lista / param */
params
    : param_lista               { $$ = $1; }
    | VOID                      { $$ = NULL; }
    ;

param_lista
    : param_lista COMMA param
          {   TreeNode *t = $1;
              while (t->sibling != NULL) t = t->sibling;
              t->sibling = $3;
              $$ = $1;
          }
    | param                     { $$ = $1; }
    ;

param
    : tipo_especificador ID
          {   $$ = newDeclNode(ParamK);
              $$->attr.name = $2;
              $$->type = ($1 == INT) ? Integer : Void;
          }
    | tipo_especificador ID LBRACK RBRACK
          {   $$ = newDeclNode(ArrParamK);
              $$->attr.name = $2;
              $$->type = Integer;
          }
    ;

/* 10. composto-decl -> { local-declaracoes statement-lista } */
composto_decl
    : LBRACE local_declaracoes statement_lista RBRACE
          {   $$ = newStmtNode(CompoundK);
              $$->child[0] = $2;   /* declaracoes locais */
              $$->child[1] = $3;   /* comandos           */
          }
    ;

/* 11. local-declaracoes -> local-declaracoes var-declaracao | vazio */
local_declaracoes
    : local_declaracoes var_declaracao
          {   if ($1 == NULL) { $$ = $2; }
              else {
                  TreeNode *t = $1;
                  while (t->sibling != NULL) t = t->sibling;
                  t->sibling = $2;
                  $$ = $1;
              }
          }
    | /* vazio */            { $$ = NULL; }
    ;

/* 12. statement-lista -> statement-lista statement | vazio */
statement_lista
    : statement_lista statement
          {   if ($1 == NULL) { $$ = $2; }
              else if ($2 == NULL) { $$ = $1; }
              else {
                  TreeNode *t = $1;
                  while (t->sibling != NULL) t = t->sibling;
                  t->sibling = $2;
                  $$ = $1;
              }
          }
    | /* vazio */            { $$ = NULL; }
    ;

/* 13. statement -> ...
 * Recuperacao: um comando mal-formado e' sincronizado no ';'. */
statement
    : expressao_decl            { $$ = $1; }
    | composto_decl             { $$ = $1; }
    | selecao_decl              { $$ = $1; }
    | iteracao_decl             { $$ = $1; }
    | retorno_decl              { $$ = $1; }
    | error SEMI                { $$ = NULL; yyerrok; }
    ;

/* 14. expressao-decl -> expressao ; | ; */
expressao_decl
    : expressao SEMI            { $$ = $1; }
    | SEMI                      { $$ = NULL; }
    ;

/* 15. selecao-decl -> if ( exp ) stmt | if ( exp ) stmt else stmt
 * Recuperacao: condicao mal-formada e' sincronizada no ')'. */
selecao_decl
    : IF LPAREN expressao RPAREN statement   %prec LOWER_THAN_ELSE
          {   $$ = newStmtNode(IfK);
              $$->child[0] = $3;   /* condicao */
              $$->child[1] = $5;   /* entao    */
          }
    | IF LPAREN expressao RPAREN statement ELSE statement
          {   $$ = newStmtNode(IfK);
              $$->child[0] = $3;   /* condicao */
              $$->child[1] = $5;   /* entao    */
              $$->child[2] = $7;   /* senao    */
          }
    | IF LPAREN error RPAREN statement   %prec LOWER_THAN_ELSE
          {   $$ = newStmtNode(IfK);
              $$->child[1] = $5;
              yyerrok;
          }
    ;

/* 16. iteracao-decl -> while ( exp ) stmt
 * Recuperacao: condicao mal-formada e' sincronizada no ')'. */
iteracao_decl
    : WHILE LPAREN expressao RPAREN statement
          {   $$ = newStmtNode(WhileK);
              $$->child[0] = $3;   /* condicao */
              $$->child[1] = $5;   /* corpo    */
          }
    | WHILE LPAREN error RPAREN statement
          {   $$ = newStmtNode(WhileK);
              $$->child[1] = $5;
              yyerrok;
          }
    ;

/* 17. retorno-decl -> return ; | return exp ; */
retorno_decl
    : RETURN SEMI
          {   $$ = newStmtNode(ReturnK); }
    | RETURN expressao SEMI
          {   $$ = newStmtNode(ReturnK);
              $$->child[0] = $2;
          }
    ;

/* 18. expressao -> var = expressao | simples-expressao */
expressao
    : var ASSIGN expressao
          {   $$ = newExpNode(AssignK);
              $$->child[0] = $1;   /* alvo (var) */
              $$->child[1] = $3;   /* valor      */
          }
    | simples_expressao         { $$ = $1; }
    ;

/* 19. var -> ID | ID [ expressao ] */
var
    : ID
          {   $$ = newExpNode(IdK);
              $$->attr.name = $1;
          }
    | ID LBRACK expressao RBRACK
          {   $$ = newExpNode(SubscriptK);
              $$->attr.name = $1;
              $$->child[0] = $3;   /* indice */
          }
    ;

/* 20. simples-expressao -> soma-exp relacional soma-exp | soma-exp */
simples_expressao
    : soma_expressao relacional soma_expressao
          {   $$ = newExpNode(OpK);
              $$->attr.op = $2;
              $$->child[0] = $1;
              $$->child[1] = $3;
          }
    | soma_expressao            { $$ = $1; }
    ;

/* 21. relacional -> <= | < | > | >= | == | != */
relacional
    : LE  { $$ = LE; } | LT { $$ = LT; } | GT { $$ = GT; }
    | GE  { $$ = GE; } | EQ { $$ = EQ; } | NE { $$ = NE; }
    ;

/* 22. soma-expressao -> soma-exp soma term | term
 * recursao a esquerda => + e - associam a esquerda */
soma_expressao
    : soma_expressao soma term
          {   $$ = newExpNode(OpK);
              $$->attr.op = $2;
              $$->child[0] = $1;
              $$->child[1] = $3;
          }
    | term                      { $$ = $1; }
    ;

/* 23. soma -> + | - */
soma
    : PLUS  { $$ = PLUS;  }
    | MINUS { $$ = MINUS; }
    ;

/* 24. term -> term mult factor | factor
 * recursao a esquerda => * e / associam a esquerda e tem precedencia
 * maior que + e - (pois estao num nivel mais interno da gramatica) */
term
    : term mult factor
          {   $$ = newExpNode(OpK);
              $$->attr.op = $2;
              $$->child[0] = $1;
              $$->child[1] = $3;
          }
    | factor                    { $$ = $1; }
    ;

/* 25. mult -> * | / */
mult
    : TIMES { $$ = TIMES; }
    | OVER  { $$ = OVER;  }
    ;

/* 26. factor -> ( exp ) | var | ativacao | NUM */
factor
    : LPAREN expressao RPAREN   { $$ = $2; }
    | ativacao                  { $$ = $1; }
    | var                       { $$ = $1; }
    | NUM
          {   $$ = newExpNode(ConstK);
              $$->attr.val = $1;
              $$->type = Integer;
          }
    ;

/* 27. ativacao -> ID ( args ) */
ativacao
    : ID LPAREN args RPAREN
          {   $$ = newStmtNode(CallK);
              $$->attr.name = $1;
              $$->child[0] = $3;   /* lista de argumentos */
          }
    ;

/* 28. args -> arg-lista | vazio */
args
    : arg_lista                 { $$ = $1; }
    | /* vazio */            { $$ = NULL; }
    ;

/* 29. arg-lista -> arg-lista , expressao | expressao */
arg_lista
    : arg_lista COMMA expressao
          {   TreeNode *t = $1;
              while (t->sibling != NULL) t = t->sibling;
              t->sibling = $3;
              $$ = $1;
          }
    | expressao                 { $$ = $1; }
    ;

%%

/* ------------------------------------------------------------
 * Mensagem de erro sintatico no formato exigido pelo projeto:
 *   ERRO SINTATICO: token inesperado "token", esperado "token" - LINHA: X
 *
 * Com '%error-verbose' (Bison 2.x), o Bison passa em 'msg' algo como:
 *   syntax error, unexpected "id", expecting ";" or "="
 * Como demos nomes-literais aos tokens (%token SEMI ";"), o Bison ja' usa
 * os simbolos reais da linguagem, envoltos em ASPAS DUPLAS. Aqui extraimos
 * o PRIMEIRO token apos "expecting ", removemos as aspas que o Bison poe e
 * reimprimimos entre aspas duplas no formato exigido.
 * ------------------------------------------------------------ */

/* Copia para 'dst' o PRIMEIRO token esperado presente na mensagem do Bison.
 * Pega o texto apos "expecting " ate' o primeiro separador (" or " ou ","),
 * e, se o trecho vier entre aspas (duplas ou simples), remove-as.
 * Retorna 1 se achou algo nao-vazio. */
static int extrairEsperado(const char *msg, char *dst, size_t n) {
    const char *exp = msg ? strstr(msg, "expecting ") : NULL;
    if (!exp) return 0;
    const char *ini = exp + strlen("expecting ");

    /* fim = primeira ocorrencia de " or " ou "," (o que vier antes) */
    const char *fimOr = strstr(ini, " or ");
    const char *fimVirg = strchr(ini, ',');
    const char *fim = NULL;
    if (fimOr && fimVirg) fim = (fimOr < fimVirg) ? fimOr : fimVirg;
    else                  fim = fimOr ? fimOr : fimVirg;
    if (!fim) fim = ini + strlen(ini);   /* so' um token esperado */

    size_t len = (size_t)(fim - ini);

    /* remove aspas (duplas ou simples) que o Bison coloca ao redor do nome */
    if (len >= 2 &&
        (ini[0] == '"' || ini[0] == '\'') &&
        ini[len - 1] == ini[0]) {
        ini += 1;
        len -= 2;
    }

    if (len >= n) len = n - 1;
    memcpy(dst, ini, len);
    dst[len] = '\0';

    /* o Bison 2.x usa "$end" para o fim de arquivo; humaniza para EOF */
    if (strcmp(dst, "$end") == 0) {
        strncpy(dst, "EOF", n - 1);
        dst[n - 1] = '\0';
    }
    return dst[0] != '\0';
}

void yyerror(const char *msg) {
    Error = TRUE;

    /* token inesperado: o lexema atual; se vazio, assume fim de arquivo */
    const char *inesperado = (yytext && yytext[0]) ? yytext : "EOF";

    /* tenta extrair o token esperado da mensagem detalhada do Bison */
    char esperado[64];
    if (extrairEsperado(msg, esperado, sizeof(esperado))) {
        printf("ERRO SINTATICO: token inesperado \"%s\", esperado \"%s\" - LINHA: %d\n",
               inesperado, esperado, yylineno);
    } else {
        /* sem lista de esperados: formato curto */
        printf("ERRO SINTATICO: token inesperado \"%s\" - LINHA: %d\n",
               inesperado, yylineno);
    }
}

/* ponto de entrada usado por main.c para disparar o parsing */
TreeNode *parse(void) {
    yyparse();
    return savedTree;
}

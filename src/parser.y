/* ============================================================
 * parser.y  -  Analisador Sintatico do C-  (Bison)
 * ------------------------------------------------------------
 * [Pessoa B]
 * Implementa a gramatica BNF do Apendice A (Louden), as 29 regras,
 * e constroi a AST chamando os construtores de ast.h.
 *
 * ESTE ARQUIVO ESTA COM A ESTRUTURA PRONTA E ALGUMAS ACOES
 * JA PREENCHIDAS COMO EXEMPLO. As partes marcadas com  // TODO(B)
 * sao as que a Pessoa B deve completar (montar os nos restantes).
 *
 * Compilar com:  bison -d parser.y   (gera parser.tab.c e parser.tab.h)
 * ============================================================ */

%{
#include "globals.h"
#include "ast.h"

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

/* ---- Tokens (os MESMOS nomes usados no scanner.l) ---- */
%token IF ELSE INT RETURN VOID WHILE
%token <name> ID
%token <val>  NUM
%token PLUS MINUS TIMES OVER
%token LT LE GT GE EQ NE
%token ASSIGN SEMI COMMA
%token LPAREN RPAREN LBRACK RBRACK LBRACE RBRACE

/* resolve o "dangling else": casa o else com o if mais proximo.
 * (Usamos %nonassoc em vez de %precedence para compatibilidade com Bison 2.x) */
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
              else {
                  TreeNode *t = $1;
                  while (t->sibling != NULL) t = t->sibling;
                  t->sibling = $2;
                  $$ = $1;
              }
          }
    | declaracao                { $$ = $1; }
    ;

/* 3. declaracao -> var-declaracao | fun-declaracao */
declaracao
    : var_declaracao            { $$ = $1; }
    | fun_declaracao            { $$ = $1; }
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
              $$->type = Integer;
              // TODO(B): guardar o tamanho $4 (ex.: num no child[0] ConstK)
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
              else {
                  TreeNode *t = $1;
                  while (t->sibling != NULL) t = t->sibling;
                  t->sibling = $2;
                  $$ = $1;
              }
          }
    | /* vazio */            { $$ = NULL; }
    ;

/* 13. statement -> ... */
statement
    : expressao_decl            { $$ = $1; }
    | composto_decl             { $$ = $1; }
    | selecao_decl              { $$ = $1; }
    | iteracao_decl             { $$ = $1; }
    | retorno_decl              { $$ = $1; }
    ;

/* 14. expressao-decl -> expressao ; | ; */
expressao_decl
    : expressao SEMI            { $$ = $1; }
    | SEMI                      { $$ = NULL; }
    ;

/* 15. selecao-decl -> if ( exp ) stmt | if ( exp ) stmt else stmt */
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
    ;

/* 16. iteracao-decl -> while ( exp ) stmt */
iteracao_decl
    : WHILE LPAREN expressao RPAREN statement
          {   $$ = newStmtNode(WhileK);
              $$->child[0] = $3;   /* condicao */
              $$->child[1] = $5;   /* corpo    */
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

/* 22. soma-expressao -> soma-exp soma term | term */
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

/* 24. term -> term mult factor | factor */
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
 * Bison chama yyerror com uma string; aqui usamos yytext (lexema
 * atual) para o "token inesperado". O "esperado" exige a opcao
 * de mensagens detalhadas do Bison (ver nota no README).
 * ------------------------------------------------------------ */
void yyerror(const char *msg) {
    (void) msg;   /* msg do bison contem o "esperado"; ver README */
    Error = TRUE;
    printf("ERRO SINTATICO: token inesperado \"%s\" - LINHA: %d\n",
           yytext, yylineno);
}

/* ponto de entrada usado por main.c para disparar o parsing */
TreeNode *parse(void) {
    yyparse();
    return savedTree;
}

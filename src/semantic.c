/* ============================================================
 * semantic.c  -  Analisador Semantico do C-
 * ------------------------------------------------------------
 * PASSAGEM ÚNICA sobre a AST:
 * ao percorrer a árvore mantemos os escopos abertos e, no mesmo
 * momento, inserimos declarações, checamos uso e verificamos tipos.
 * Isso garante que, ao checar o tipo de uma variavel local, o
 * escopo da função ainda esta ativo (st_lookup a encontra).
 *
 * Verifica:
 *   - uso de identificador não declarado;
 *   - redeclaração no mesmo escopo;
 *   - incompatibilidade de tipos (operandos/atribuição);
 *   - existência de main() (e main como última declaração).
 *
 * Erro no formato exigido:
 *     ERRO SEMANTICO: identificador "id" - LINHA: X
 * ============================================================ */

#include "semantic.h"
#include "symtab.h"

static void erroSemantico(const char *id, int lineno) {
    Error = TRUE;
    printf("ERRO SEMANTICO: identificador \"%s\" - LINHA: %d\n", id, lineno);
}

/* categoria de símbolo a partir do tipo de nó de declaração */
static SymKind kindFromDecl(DeclKind d) {
    switch (d) {
        case ArrVarK:
        case ArrParamK: return S_ARRAY;
        case FunK:      return S_FUNC;
        case ParamK:    return S_PARAM;
        case VarK:
        default:        return S_VAR;
    }
}

/* ------------------------------------------------------------
 * visita() - percurso único.
 * Retorna o tipo (ExpType) quando t é uma expressão; para os
 * demais nos o retorno é irrelevante (devolve Integer por padrão).
 * ------------------------------------------------------------ */
static ExpType visita(TreeNode *t);

/* percorre uma lista (nó + seus siblings) */
static void visitaLista(TreeNode *t) {
    for (; t != NULL; t = t->sibling)
        visita(t);
}

static ExpType visita(TreeNode *t) {
    if (t == NULL) return Integer;

    switch (t->nodekind) {

    /* ---------------- DECLARAÇÕES ---------------- */
    case DeclK:
        switch (t->kind.decl) {
            case VarK:
            case ArrVarK:
            case ParamK:
            case ArrParamK:
                /* só função pode ser void; variável/vetor/param nao.
                 * O parser deixa 'void x;' passar de propósito (é regra
                 * semântica, não sintática). */
                if (t->type == Void)
                    erroSemantico(t->attr.name, t->lineno);   /* variável void */
                if (st_insert(t->attr.name, t->type,
                              kindFromDecl(t->kind.decl), t->lineno) < 0)
                    erroSemantico(t->attr.name, t->lineno);   /* redeclaração */
                break;

            case FunK:
                /* nome da função no escopo atual (global) */
                if (st_insert(t->attr.name, t->type, S_FUNC, t->lineno) < 0)
                    erroSemantico(t->attr.name, t->lineno);
                /* escopo próprio para params + corpo */
                st_enterScope(t->attr.name);
                visitaLista(t->child[0]);   /* parametros */
                visita(t->child[1]);        /* corpo      */
                st_leaveScope();
                break;
        }
        return Integer;

    /* ---------------- COMANDOS ---------------- */
    case StmtK:
        switch (t->kind.stmt) {
            case CompoundK:
                visitaLista(t->child[0]);   /* local-declarações */
                visitaLista(t->child[1]);   /* statement-lista   */
                break;

            case IfK:
            case WhileK:
                visita(t->child[0]);        /* condição: fica no escopo de fora */

                /* o corpo do if/while é um bloco com escopo proprio:
                 * variáveis declaradas aqui dentro morrem ao sair do bloco. */
                st_enterScope("bloco");
                visitaLista(t->child[1]);   /* corpo/então */
                st_leaveScope();

                if (t->child[2] != NULL) {  /* senão (só no if/else) */
                    st_enterScope("bloco");
                    visitaLista(t->child[2]);
                    st_leaveScope();
                }
                break;

            case ReturnK:
                visitaLista(t->child[0]);
                break;

            case CallK: {
                ExpType ty = Integer; SymKind sk = S_FUNC;
                if (!st_lookup(t->attr.name, &ty, &sk)) {
                    erroSemantico(t->attr.name, t->lineno);  /* função inexistente */
                } else {
                    st_addLine(t->attr.name, t->lineno);
                    /* o nome chamado precisa ser uma FUNÇÃO, não variável/vetor */
                    if (sk != S_FUNC)
                        erroSemantico(t->attr.name, t->lineno);
                }

                /* conta os argumentos (encadeados por sibling em child[0]) */
                int nargs = 0;
                for (TreeNode *a = t->child[0]; a != NULL; a = a->sibling)
                    nargs++;

                /* regras minimas das predefinidas: input() 0 args, output() 1 arg */
                if (strcmp(t->attr.name, "input") == 0 && nargs != 0)
                    erroSemantico(t->attr.name, t->lineno);
                if (strcmp(t->attr.name, "output") == 0 && nargs != 1)
                    erroSemantico(t->attr.name, t->lineno);

                visitaLista(t->child[0]);   /* argumentos */
                return ty;                  /* tipo de retorno da função */
            }
        }
        return Integer;

    /* ---------------- EXPRESSÕES ---------------- */
    case ExpK:
        switch (t->kind.exp) {

            case ConstK:
                t->type = Integer;
                return Integer;

            case IdK: {
                ExpType ty; SymKind sk;
                if (!st_lookup(t->attr.name, &ty, &sk)) {
                    erroSemantico(t->attr.name, t->lineno);  /* não declarada */
                    t->type = UndefinedType;
                } else {
                    st_addLine(t->attr.name, t->lineno);
                    /* usar o nome de uma FUNÇÃO como valor simples (sem '(')
                     * é erro. Variável e vetor são válidos: um vetor pode
                     * ser passado como argumento por referencia (ex.: sort(x,...)). */
                    if (sk == S_FUNC) {
                        erroSemantico(t->attr.name, t->lineno);
                        t->type = UndefinedType;
                    } else {
                        t->type = ty;
                    }
                }
                return t->type;
            }

            case SubscriptK: {
                ExpType ty; SymKind sk;
                if (!st_lookup(t->attr.name, &ty, &sk)) {
                    erroSemantico(t->attr.name, t->lineno);
                } else {
                    st_addLine(t->attr.name, t->lineno);
                }
                /* o indice deve ser int */
                if (visita(t->child[0]) != Integer)
                    erroSemantico(t->attr.name, t->lineno);
                t->type = Integer;          /* x[i] vale um int */
                return Integer;
            }

            case OpK: {
                /* num nó OpK, attr guarda o operador (int), não um nome.
                 * Por isso a mensagem de erro usa um rótulo fixo.
                 * Suprimimos "erro em cascata": se um operando ja é
                 * UndefinedType, o erro-raiz (ex.: var não declarada) já
                 * foi reportado, entao não declaro de novo aqui. */
                ExpType a = visita(t->child[0]);
                ExpType b = visita(t->child[1]);
                if (a != UndefinedType && b != UndefinedType &&
                    (a != Integer || b != Integer))
                    erroSemantico("expressao", t->lineno);
                t->type = Integer;          /* resultado sempre int */
                return Integer;
            }

            case AssignK: {
                /* alvo (var) e valor; suprime cascata como no OpK */
                visita(t->child[0]);
                ExpType val = visita(t->child[1]);
                if (val != UndefinedType && val != Integer)
                    erroSemantico(
                        t->child[0] && t->child[0]->attr.name
                            ? t->child[0]->attr.name : "=",
                        t->lineno);
                t->type = Integer;
                return Integer;
            }
        }
        return Integer;
    }

    return Integer;
}

/* ------------------------------------------------------------
 * Regra minima: deve existir main() e ser a última declaração.
 * ------------------------------------------------------------ */
static void checarMain(TreeNode *syntaxTree) {
    TreeNode *ultima = NULL;
    int temMain = 0;

    for (TreeNode *t = syntaxTree; t != NULL; t = t->sibling) {
        ultima = t;
        if (t->nodekind == DeclK && t->kind.decl == FunK &&
            t->attr.name != NULL && strcmp(t->attr.name, "main") == 0)
            temMain = 1;
    }

    if (!temMain) {
        Error = TRUE;
        printf("ERRO SEMANTICO: identificador \"main\" - LINHA: 0\n");
        return;
    }
    if (!(ultima && ultima->nodekind == DeclK &&
          ultima->kind.decl == FunK && ultima->attr.name &&
          strcmp(ultima->attr.name, "main") == 0)) {
        Error = TRUE;
        printf("ERRO SEMANTICO: identificador \"main\" - LINHA: %d\n",
               ultima ? ultima->lineno : 0);
    }
}

/* ------------------------------------------------------------
 * API pública
 * ------------------------------------------------------------ */
void analyze(TreeNode *syntaxTree) {
    st_init();                 /* escopo global + input/output */
    visitaLista(syntaxTree);   /* passagem única: tabela + tipos */
    checarMain(syntaxTree);    /* regra do main */
}

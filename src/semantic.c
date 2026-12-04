/* ============================================================
 * semantic.c  -  Analisador Semantico do C-
 * ------------------------------------------------------------
 * [Pessoa C]
 * PASSAGEM UNICA sobre a AST (como nos exemplos seman1.y/seman2.y):
 * ao percorrer a arvore mantemos os escopos abertos e, no mesmo
 * momento, inserimos declaracoes, checamos uso e verificamos tipos.
 * Isso garante que, ao checar o tipo de uma variavel local, o
 * escopo da funcao ainda esta ativo (st_lookup a encontra).
 *
 * Verifica:
 *   - uso de identificador nao declarado;
 *   - redeclaracao no mesmo escopo;
 *   - incompatibilidade de tipos (operandos/atribuicao);
 *   - existencia de main() (e main como ultima declaracao).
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

/* categoria de simbolo a partir do tipo de no' de declaracao */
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
 * visita() - percurso unico.
 * Retorna o tipo (ExpType) quando t e' uma expressao; para os
 * demais nos o retorno e' irrelevante (devolve Integer por padrao).
 * ------------------------------------------------------------ */
static ExpType visita(TreeNode *t);

/* percorre uma lista (no' + seus siblings) */
static void visitaLista(TreeNode *t) {
    for (; t != NULL; t = t->sibling)
        visita(t);
}

static ExpType visita(TreeNode *t) {
    if (t == NULL) return Integer;

    switch (t->nodekind) {

    /* ---------------- DECLARACOES ---------------- */
    case DeclK:
        switch (t->kind.decl) {
            case VarK:
            case ArrVarK:
            case ParamK:
            case ArrParamK:
                /* so' funcao pode ser void; variavel/vetor/param nao.
                 * O parser deixa 'void x;' passar de proposito (e' regra
                 * semantica, nao sintatica - ver relatorio da Pessoa B). */
                if (t->type == Void)
                    erroSemantico(t->attr.name, t->lineno);   /* variavel void */
                if (st_insert(t->attr.name, t->type,
                              kindFromDecl(t->kind.decl), t->lineno) < 0)
                    erroSemantico(t->attr.name, t->lineno);   /* redeclaracao */
                break;

            case FunK:
                /* nome da funcao no escopo atual (global) */
                if (st_insert(t->attr.name, t->type, S_FUNC, t->lineno) < 0)
                    erroSemantico(t->attr.name, t->lineno);
                /* escopo proprio para params + corpo */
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
                visitaLista(t->child[0]);   /* local-declaracoes */
                visitaLista(t->child[1]);   /* statement-lista   */
                break;

            case IfK:
            case WhileK:
                visita(t->child[0]);        /* condicao */
                visitaLista(t->child[1]);   /* corpo/entao */
                visitaLista(t->child[2]);   /* senao (if/else) */
                break;

            case ReturnK:
                visitaLista(t->child[0]);
                break;

            case CallK: {
                ExpType ty = Integer; SymKind sk = S_FUNC;
                if (!st_lookup(t->attr.name, &ty, &sk)) {
                    erroSemantico(t->attr.name, t->lineno);  /* funcao inexistente */
                } else {
                    st_addLine(t->attr.name, t->lineno);
                    /* o nome chamado precisa ser uma FUNCAO, nao variavel/vetor */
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
                return ty;                  /* tipo de retorno da funcao */
            }
        }
        return Integer;

    /* ---------------- EXPRESSOES ---------------- */
    case ExpK:
        switch (t->kind.exp) {

            case ConstK:
                t->type = Integer;
                return Integer;

            case IdK: {
                ExpType ty; SymKind sk;
                if (!st_lookup(t->attr.name, &ty, &sk)) {
                    erroSemantico(t->attr.name, t->lineno);  /* nao declarada */
                    t->type = UndefinedType;
                } else {
                    st_addLine(t->attr.name, t->lineno);
                    /* usar o nome de uma FUNCAO como valor simples (sem '(')
                     * e' erro. Variavel e vetor sao validos: um vetor pode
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
                /* num no' OpK, attr guarda o operador (int), nao um nome.
                 * Por isso a mensagem de erro usa um rotulo fixo.
                 * Suprimimos "erro em cascata": se um operando ja e'
                 * UndefinedType, o erro-raiz (ex.: var nao declarada) ja
                 * foi reportado, entao nao reclamamos de novo aqui. */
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
 * Regra minima: deve existir main() e ser a ultima declaracao.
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
 * API publica
 * ------------------------------------------------------------ */
void analyze(TreeNode *syntaxTree) {
    st_init();                 /* escopo global + input/output */
    visitaLista(syntaxTree);   /* passagem unica: tabela + tipos */
    checarMain(syntaxTree);    /* regra do main */
}

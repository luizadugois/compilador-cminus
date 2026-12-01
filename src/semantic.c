/* ============================================================
 * semantic.c  -  Analisador Semantico do C-
 * ------------------------------------------------------------
 * [Pessoa C]
 * Duas passagens sobre a AST:
 *   1) construcao/insercao na tabela de simbolos (declaracoes)
 *   2) checagem de tipos e uso
 * Erros no formato:  ERRO SEMANTICO: identificador "id" - LINHA: X
 *
 * ESTE ARQUIVO TEM A ESTRUTURA DE PERCURSO PRONTA. As regras
 * marcadas com // TODO(C) sao as que a Pessoa C deve completar.
 * ============================================================ */

#include "semantic.h"
#include "symtab.h"

/* percurso generico: aplica preProc antes e posProc depois dos filhos */
static void traverse(TreeNode *t,
                     void (*pre)(TreeNode *),
                     void (*pos)(TreeNode *)) {
    if (t != NULL) {
        pre(t);
        for (int i = 0; i < MAXCHILDREN; i++)
            traverse(t->child[i], pre, pos);
        pos(t);
        traverse(t->sibling, pre, pos);
    }
}

static void nada(TreeNode *t) { (void) t; }

static void erroSemantico(const char *id, int lineno) {
    Error = TRUE;
    printf("ERRO SEMANTICO: identificador \"%s\" - LINHA: %d\n", id, lineno);
}

/* ---------- Passagem 1: montar tabela de simbolos ---------- */

static void inserirNo(TreeNode *t) {
    switch (t->nodekind) {
        case DeclK:
            switch (t->kind.decl) {
                case VarK:
                case ArrVarK:
                case ParamK:
                case ArrParamK: {
                    SymKind sk = (t->kind.decl == ArrVarK || t->kind.decl == ArrParamK)
                                   ? S_ARRAY
                                   : (t->kind.decl == ParamK ? S_PARAM : S_VAR);
                    if (st_insert(t->attr.name, t->type, sk, t->lineno) < 0)
                        erroSemantico(t->attr.name, t->lineno); /* redeclaracao */
                    break;
                }
                case FunK:
                    if (st_insert(t->attr.name, t->type, S_FUNC, t->lineno) < 0)
                        erroSemantico(t->attr.name, t->lineno);
                    /* TODO(C): entrar em novo escopo para params + corpo.
                     * Como o percurso aqui e' generico, a forma mais simples
                     * e' tratar escopo de funcao numa funcao recursiva propria
                     * (ver sugestao no README). */
                    break;
            }
            break;
        case ExpK:
            if (t->kind.exp == IdK || t->kind.exp == SubscriptK) {
                ExpType ty; SymKind sk;
                if (!st_lookup(t->attr.name, &ty, &sk))
                    erroSemantico(t->attr.name, t->lineno); /* nao declarada */
                else
                    st_addLine(t->attr.name, t->lineno);
            }
            break;
        case StmtK:
            if (t->kind.stmt == CallK) {
                ExpType ty; SymKind sk;
                if (!st_lookup(t->attr.name, &ty, &sk))
                    erroSemantico(t->attr.name, t->lineno); /* funcao nao declarada */
                else
                    st_addLine(t->attr.name, t->lineno);
            }
            break;
    }
}

/* ---------- Passagem 2: checagem de tipos ---------- */

static void checarTipo(TreeNode *t) {
    if (t->nodekind != ExpK) return;
    switch (t->kind.exp) {
        case OpK:
            /* operandos devem ser int; resultado e' int */
            // TODO(C): verificar child[0]->type e child[1]->type == Integer
            t->type = Integer;
            break;
        case ConstK:
            t->type = Integer;
            break;
        case IdK:
        case SubscriptK: {
            ExpType ty;
            if (st_lookup(t->attr.name, &ty, NULL)) t->type = ty;
            break;
        }
        case AssignK:
            // TODO(C): alvo e valor devem ter tipos compativeis (int)
            t->type = Integer;
            break;
    }
}

/* ---------- API publica ---------- */

void analyze(TreeNode *syntaxTree) {
    st_init();
    traverse(syntaxTree, inserirNo, nada);  /* passagem 1 */
    traverse(syntaxTree, nada, checarTipo); /* passagem 2 */

    /* regra minima: deve existir main() */
    // TODO(C): verificar que existe funcao 'main' e que e' a ultima declaracao
}

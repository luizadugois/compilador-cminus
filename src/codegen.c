/* ============================================================
 * codegen.c  -  Gerador de Codigo Intermediario (3 enderecos)
 * ------------------------------------------------------------
 * [Pessoa C]
 * Linealiza a AST em quadruplas, exatamente no estilo do material
 * de apoio do professor (emit/newtemp + struct Quad).
 * Padroes a seguir (ver PDF "Geracao de Codigo Intermediario"):
 *   if   -> ifFalse t goto Lelse ... goto Lend ... Lelse: ... Lend:
 *   while-> L1: t=cond; ifFalse t goto L2; corpo; goto L1; L2:
 *   call -> param a1; ...; t = call f, n
 *   vetor-> t = i * 4 ; x[t]
 *
 * ESTRUTURA PRONTA; a geracao de cada construcao esta marcada
 * com // TODO(C).
 * ============================================================ */

#include "codegen.h"

/* ---- lista dinamica de quadruplas (igual ao prof.) ---- */
static Quad *quads = NULL;
static int   quadCount = 0;
static int   quadCap = 0;

static char *dup(const char *s) {
    if (!s) return NULL;
    char *r = (char *) malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

void emit(const char *op, const char *a1, const char *a2, const char *res) {
    if (quadCount + 1 > quadCap) {
        quadCap = quadCap ? quadCap * 2 : 128;
        quads = (Quad *) realloc(quads, quadCap * sizeof(Quad));
    }
    quads[quadCount].op   = dup(op);
    quads[quadCount].arg1 = dup(a1);
    quads[quadCount].arg2 = dup(a2);
    quads[quadCount].res  = dup(res);
    quadCount++;
}

static int tmpCount = 0;
char *newTemp(void) {
    char buf[32];
    snprintf(buf, sizeof(buf), "t%d", tmpCount++);
    return dup(buf);
}

static int labelCount = 0;
char *newLabel(void) {
    char buf[32];
    snprintf(buf, sizeof(buf), "L%d", labelCount++);
    return dup(buf);
}

/* ---- geracao recursiva ---- */

/* gera codigo para uma expressao e retorna o "lugar" (nome/temp) do resultado */
static char *genExp(TreeNode *t) {
    if (t == NULL) return dup("-");

    if (t->nodekind == ExpK) {
        switch (t->kind.exp) {
            case ConstK: {
                char buf[32];
                snprintf(buf, sizeof(buf), "%d", t->attr.val);
                return dup(buf);
            }
            case IdK:
                return dup(t->attr.name);
            case OpK: {
                char *a = genExp(t->child[0]);
                char *b = genExp(t->child[1]);
                char *res = newTemp();
                /* TODO(C): mapear t->attr.op para "+","-","*","/","<","==",... */
                emit("op", a, b, res);
                return res;
            }
            case AssignK: {
                char *val = genExp(t->child[1]);
                /* TODO(C): se alvo e' SubscriptK, gerar acesso indexado */
                emit("=", val, "-", t->child[0]->attr.name);
                return dup(t->child[0]->attr.name);
            }
            case SubscriptK: {
                /* TODO(C): t1 = i*4 ; resultado em x[t1] */
                return dup(t->attr.name);
            }
        }
    } else if (t->nodekind == StmtK && t->kind.stmt == CallK) {
        /* TODO(C): emitir 'param' para cada argumento, depois 'call f,n' */
        char *res = newTemp();
        emit("call", t->attr.name, "0", res);
        return res;
    }
    return dup("-");
}

/* gera codigo para comandos */
static void genStmt(TreeNode *t) {
    if (t == NULL) return;
    switch (t->nodekind) {
        case StmtK:
            switch (t->kind.stmt) {
                case IfK:
                    // TODO(C): padrao ifFalse/goto com rotulos
                    break;
                case WhileK:
                    // TODO(C): padrao L1/ifFalse/goto L1/L2
                    break;
                case ReturnK:
                    // TODO(C): emit("return", lugar, "-", "-")
                    break;
                case CompoundK:
                    generateCode(t->child[0]);
                    generateCode(t->child[1]);
                    break;
                case CallK:
                    genExp(t);
                    break;
            }
            break;
        case ExpK:
            genExp(t);
            break;
        case DeclK:
            /* funcoes geram rotulo de entrada; vars entram na tabela */
            // TODO(C): para FunK, emitir rotulo/entrada da funcao e gerar corpo
            if (t->kind.decl == FunK)
                generateCode(t->child[1]);
            break;
    }
}

void generateCode(TreeNode *syntaxTree) {
    for (TreeNode *t = syntaxTree; t != NULL; t = t->sibling)
        genStmt(t);
}

void printCode(FILE *out) {
    fprintf(out, "===== CODIGO INTERMEDIARIO (3 enderecos) =====\n");
    for (int i = 0; i < quadCount; i++) {
        Quad *q = &quads[i];
        fprintf(out, "%3d: (%s, %s, %s, %s)\n", i,
                q->op   ? q->op   : "-",
                q->arg1 ? q->arg1 : "-",
                q->arg2 ? q->arg2 : "-",
                q->res  ? q->res  : "-");
    }
    fprintf(out, "==============================================\n");
}

/* ============================================================
 * codegen.c  -  Gerador de Codigo Intermediario (3 enderecos)
 * ------------------------------------------------------------
 * [Pessoa C]
 * Linealiza a AST em quadruplas (op, arg1, arg2, res), no estilo
 * do material de apoio do professor (emit/newtemp + struct Quad).
 *
 * Padroes seguidos (PDF "Geracao de Codigo Intermediario"):
 *   expr op   -> (op, a, b, t)
 *   atribui   -> (=, val, -, x)
 *   if/else   -> (ifFalse, t, -, Lelse) ... (goto,-,-,Lend)
 *                (label,-,-,Lelse) ... (label,-,-,Lend)
 *   while     -> (label,-,-,L1) (ifFalse,t,-,L2) ... (goto,-,-,L1)
 *                (label,-,-,L2)
 *   return    -> (return, val, -, -)
 *   call      -> (param, a1,-,-) ... (call, f, n, t)
 *   vetor ler -> (=[],  x, idx, t)      ; t = x[idx]
 *   vetor esc -> ([]=, val, idx, x)      ; x[idx] = val
 *   funcao    -> (FUN,-,-,nome) ... (END,-,-,nome)
 * ============================================================ */

#include "codegen.h"
#include "parser.tab.h"   /* codigos dos operadores: PLUS, LT, EQ, ... */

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

/* mapeia o codigo do token do operador para sua string */
static const char *opStr(int op) {
    switch (op) {
        case PLUS:  return "+";
        case MINUS: return "-";
        case TIMES: return "*";
        case OVER:  return "/";
        case LT:    return "<";
        case LE:    return "<=";
        case GT:    return ">";
        case GE:    return ">=";
        case EQ:    return "==";
        case NE:    return "!=";
        default:    return "?";
    }
}

/* converte um inteiro em string recem-alocada */
static char *intToStr(int v) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", v);
    return dup(buf);
}

/* ------------------------------------------------------------
 * genExp: gera codigo para uma expressao e devolve o "lugar"
 * (nome de variavel, constante ou temporario) onde o resultado fica.
 * A string devolvida e' alocada e deve ser liberada por quem chama.
 * ------------------------------------------------------------ */
static char *genExp(TreeNode *t) {
    if (t == NULL) return dup("-");

    if (t->nodekind == ExpK) {
        switch (t->kind.exp) {

            case ConstK:
                return intToStr(t->attr.val);

            case IdK:
                return dup(t->attr.name);

            case OpK: {
                char *a = genExp(t->child[0]);
                char *b = genExp(t->child[1]);
                char *res = newTemp();
                emit(opStr(t->attr.op), a, b, res);
                free(a); free(b);
                return res;
            }

            case SubscriptK: {
                /* t = x[idx]  ->  (=[], x, idx, t) */
                char *idx = genExp(t->child[0]);
                char *res = newTemp();
                emit("=[]", t->attr.name, idx, res);
                free(idx);
                return res;
            }

            case AssignK: {
                char *val = genExp(t->child[1]);
                TreeNode *alvo = t->child[0];
                if (alvo->nodekind == ExpK && alvo->kind.exp == SubscriptK) {
                    /* x[idx] = val  ->  ([]=, val, idx, x) */
                    char *idx = genExp(alvo->child[0]);
                    emit("[]=", val, idx, alvo->attr.name);
                    free(idx);
                } else {
                    /* x = val  ->  (=, val, -, x) */
                    emit("=", val, "-", alvo->attr.name);
                }
                return val;   /* o valor atribuido e' o resultado da expressao */
            }
        }
    }

    /* chamada de funcao usada como expressao: f(args)
     * Seguindo o PDF (secao 2.5): primeiro avaliamos TODOS os
     * argumentos, depois emitimos todos os (param, ...) em sequencia,
     * e so' entao o (call, ...). Isso mantem os param juntos, logo
     * antes do call, mesmo quando um argumento e' uma expressao. */
    if (t->nodekind == StmtK && t->kind.stmt == CallK) {
        int n = 0;
        for (TreeNode *arg = t->child[0]; arg != NULL; arg = arg->sibling) n++;

        /* 1) avalia cada argumento, guardando o "lugar" do resultado */
        char **lugares = NULL;
        if (n > 0) lugares = (char **) malloc(n * sizeof(char *));
        int i = 0;
        for (TreeNode *arg = t->child[0]; arg != NULL; arg = arg->sibling)
            lugares[i++] = genExp(arg);

        /* 2) emite os param na ordem dos argumentos */
        for (i = 0; i < n; i++) {
            emit("param", lugares[i], "-", "-");
            free(lugares[i]);
        }
        free(lugares);

        /* 3) chama: (call, f, n, t) */
        char *res = newTemp();
        char *ns = intToStr(n);
        emit("call", t->attr.name, ns, res);
        free(ns);
        return res;
    }

    return dup("-");
}

/* ------------------------------------------------------------
 * genStmt: gera codigo para um comando.
 * ------------------------------------------------------------ */
static void genStmt(TreeNode *t);

static void genStmtList(TreeNode *t) {
    for (; t != NULL; t = t->sibling)
        genStmt(t);
}

static void genStmt(TreeNode *t) {
    if (t == NULL) return;

    switch (t->nodekind) {

    case StmtK:
        switch (t->kind.stmt) {

            case IfK: {
                char *cond = genExp(t->child[0]);
                if (t->child[2] != NULL) {
                    /* if-else */
                    char *Lelse = newLabel();
                    char *Lend  = newLabel();
                    emit("ifFalse", cond, "-", Lelse);
                    genStmtList(t->child[1]);          /* entao */
                    emit("goto", "-", "-", Lend);
                    emit("label", "-", "-", Lelse);
                    genStmtList(t->child[2]);          /* senao */
                    emit("label", "-", "-", Lend);
                    free(Lelse); free(Lend);
                } else {
                    /* if sem else */
                    char *Lend = newLabel();
                    emit("ifFalse", cond, "-", Lend);
                    genStmtList(t->child[1]);
                    emit("label", "-", "-", Lend);
                    free(Lend);
                }
                free(cond);
                break;
            }

            case WhileK: {
                char *Lini = newLabel();
                char *Lfim = newLabel();
                emit("label", "-", "-", Lini);
                char *cond = genExp(t->child[0]);
                emit("ifFalse", cond, "-", Lfim);
                free(cond);
                genStmtList(t->child[1]);              /* corpo */
                emit("goto", "-", "-", Lini);
                emit("label", "-", "-", Lfim);
                free(Lini); free(Lfim);
                break;
            }

            case ReturnK:
                if (t->child[0] != NULL) {
                    char *v = genExp(t->child[0]);
                    emit("return", v, "-", "-");
                    free(v);
                } else {
                    emit("return", "-", "-", "-");
                }
                break;

            case CompoundK:
                genStmtList(t->child[0]);   /* declaracoes locais (sem codigo) */
                genStmtList(t->child[1]);   /* comandos */
                break;

            case CallK: {
                /* chamada usada como comando (ex.: output(x);).
                 * Reaproveita genExp e descarta o temporario do retorno. */
                char *r = genExp(t);
                free(r);
                break;
            }
        }
        break;

    case ExpK: {
        /* expressao usada como comando (ex.: x = ...;) */
        char *r = genExp(t);
        free(r);
        break;
    }

    case DeclK:
        if (t->kind.decl == FunK) {
            /* rotulo de entrada e saida da funcao */
            emit("FUN", "-", "-", t->attr.name);
            genStmt(t->child[1]);           /* corpo (bloco composto) */
            emit("END", "-", "-", t->attr.name);
        }
        /* declaracoes de variaveis nao geram codigo intermediario */
        break;
    }
}

/* ------------------------------------------------------------
 * API publica
 * ------------------------------------------------------------ */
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

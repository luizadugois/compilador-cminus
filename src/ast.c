/* ============================================================
 * ast.c  -  Implementacao da AST do C-
 * ------------------------------------------------------------
 * [Pessoa B]
 * Construtores de no' (estilo createOpNode do professor) e
 * impressao da arvore em (1) texto indentado e (2) Graphviz.
 * ============================================================ */

#include "ast.h"

/* linha corrente mantida pelo Flex (%option yylineno).
 * Usamos yylineno para carimbar cada no' com a linha onde foi criado,
 * o que alimenta as mensagens de erro e a tabela de simbolos. */
extern int yylineno;

/* ---- Construtores ---- */

static TreeNode *newNode(void) {
    TreeNode *t = (TreeNode *) malloc(sizeof(TreeNode));
    if (t == NULL) {
        fprintf(stderr, "Sem memoria para no' da AST\n");
        exit(1);
    }
    for (int i = 0; i < MAXCHILDREN; i++) t->child[i] = NULL;
    t->sibling = NULL;
    t->lineno  = yylineno;
    t->type    = UndefinedType;
    t->attr.name = NULL;
    return t;
}

TreeNode *newStmtNode(StmtKind kind) {
    TreeNode *t = newNode();
    t->nodekind = StmtK;
    t->kind.stmt = kind;
    return t;
}

TreeNode *newExpNode(ExpKind kind) {
    TreeNode *t = newNode();
    t->nodekind = ExpK;
    t->kind.exp = kind;
    return t;
}

TreeNode *newDeclNode(DeclKind kind) {
    TreeNode *t = newNode();
    t->nodekind = DeclK;
    t->kind.decl = kind;
    return t;
}

char *copyString(const char *s) {
    if (s == NULL) return NULL;
    char *r = (char *) malloc(strlen(s) + 1);
    strcpy(r, s);
    return r;
}

/* ---- Impressao em texto indentado ---- */

static int indentno = 0;
#define INDENT  (indentno += 2)
#define UNINDENT (indentno -= 2)

static void printSpaces(FILE *out) {
    for (int i = 0; i < indentno; i++) fputc(' ', out);
}

/* nome legivel do operador a partir do codigo do token */
static const char *opName(int op);

static void printNode(TreeNode *tree, FILE *out) {
    printSpaces(out);
    if (tree->nodekind == StmtK) {
        switch (tree->kind.stmt) {
            case IfK:       fprintf(out, "If\n"); break;
            case WhileK:    fprintf(out, "While\n"); break;
            case ReturnK:   fprintf(out, "Return\n"); break;
            case CompoundK: fprintf(out, "Bloco composto\n"); break;
            case CallK:     fprintf(out, "Chamada: %s\n", tree->attr.name); break;
            default:        fprintf(out, "Stmt desconhecido\n"); break;
        }
    } else if (tree->nodekind == ExpK) {
        switch (tree->kind.exp) {
            case OpK:        fprintf(out, "Op: %s\n", opName(tree->attr.op)); break;
            case ConstK:     fprintf(out, "Const: %d\n", tree->attr.val); break;
            case IdK:        fprintf(out, "Id: %s\n", tree->attr.name); break;
            case SubscriptK: fprintf(out, "Vetor: %s[]\n", tree->attr.name); break;
            case AssignK:    fprintf(out, "Atribuicao (=)\n"); break;
            default:         fprintf(out, "Exp desconhecida\n"); break;
        }
    } else { /* DeclK */
        switch (tree->kind.decl) {
            case VarK:      fprintf(out, "Decl var: %s (int)\n", tree->attr.name); break;
            case ArrVarK:   fprintf(out, "Decl vetor: %s[] (int)\n", tree->attr.name); break;
            case FunK:      fprintf(out, "Decl func: %s (%s)\n", tree->attr.name,
                                    tree->type == Integer ? "int" : "void"); break;
            case ParamK:    fprintf(out, "Param: %s (int)\n", tree->attr.name); break;
            case ArrParamK: fprintf(out, "Param vetor: %s[] (int)\n", tree->attr.name); break;
            default:        fprintf(out, "Decl desconhecida\n"); break;
        }
    }
}

void printTree(TreeNode *tree, FILE *out) {
    INDENT;
    while (tree != NULL) {
        printNode(tree, out);
        for (int i = 0; i < MAXCHILDREN; i++)
            printTree(tree->child[i], out);
        tree = tree->sibling;
    }
    UNINDENT;
}

/* ---- Impressao Graphviz (.dot) ---- */

static int dotCounter = 0;

/* rotulo de um no' para o .dot */
static void dotLabel(TreeNode *t, char *buf, int n) {
    if (t->nodekind == StmtK) {
        switch (t->kind.stmt) {
            case IfK:       snprintf(buf, n, "if"); break;
            case WhileK:    snprintf(buf, n, "while"); break;
            case ReturnK:   snprintf(buf, n, "return"); break;
            case CompoundK: snprintf(buf, n, "bloco"); break;
            case CallK:     snprintf(buf, n, "call %s", t->attr.name); break;
            default:        snprintf(buf, n, "stmt?"); break;
        }
    } else if (t->nodekind == ExpK) {
        switch (t->kind.exp) {
            case OpK:        snprintf(buf, n, "%s", opName(t->attr.op)); break;
            case ConstK:     snprintf(buf, n, "%d", t->attr.val); break;
            case IdK:        snprintf(buf, n, "%s", t->attr.name); break;
            case SubscriptK: snprintf(buf, n, "%s[]", t->attr.name); break;
            case AssignK:    snprintf(buf, n, "="); break;
            default:         snprintf(buf, n, "exp?"); break;
        }
    } else {
        switch (t->kind.decl) {
            case VarK:      snprintf(buf, n, "var %s", t->attr.name); break;
            case ArrVarK:   snprintf(buf, n, "var %s[]", t->attr.name); break;
            case FunK:      snprintf(buf, n, "func %s", t->attr.name); break;
            case ParamK:    snprintf(buf, n, "param %s", t->attr.name); break;
            case ArrParamK: snprintf(buf, n, "param %s[]", t->attr.name); break;
            default:        snprintf(buf, n, "decl?"); break;
        }
    }
}

static int dotEmit(TreeNode *t, FILE *out) {
    if (t == NULL) return -1;
    int myId = dotCounter++;
    char label[64];
    dotLabel(t, label, sizeof(label));
    fprintf(out, "  n%d [label=\"%s\"];\n", myId, label);

    for (int i = 0; i < MAXCHILDREN; i++) {
        int childId = dotEmit(t->child[i], out);
        if (childId >= 0)
            fprintf(out, "  n%d -> n%d;\n", myId, childId);
    }
    /* irmaos: ligados com aresta tracejada para mostrar a lista */
    int sibId = dotEmit(t->sibling, out);
    if (sibId >= 0)
        fprintf(out, "  n%d -> n%d [style=dashed];\n", myId, sibId);

    return myId;
}

void printTreeDot(TreeNode *tree, FILE *out) {
    dotCounter = 0;
    fprintf(out, "digraph AST {\n");
    fprintf(out, "  node [shape=box, fontname=\"Courier\"];\n");
    dotEmit(tree, out);
    fprintf(out, "}\n");
}

/* ---- util ---- */

static const char *opName(int op) {
    /* OBS: estes nomes dependem dos codigos definidos pelo Bison.
     * Durante a integracao, a Pessoa B confere se batem com parser.tab.h. */
    extern const char *tokenToStr(int tok);
    return tokenToStr(op);
}

void freeTree(TreeNode *tree) {
    while (tree != NULL) {
        for (int i = 0; i < MAXCHILDREN; i++) freeTree(tree->child[i]);
        TreeNode *next = tree->sibling;
        if ((tree->nodekind == ExpK &&
             (tree->kind.exp == IdK || tree->kind.exp == SubscriptK)) ||
            tree->nodekind == DeclK ||
            (tree->nodekind == StmtK && tree->kind.stmt == CallK)) {
            free(tree->attr.name);
        }
        free(tree);
        tree = next;
    }
}

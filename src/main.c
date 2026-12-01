/* ============================================================
 * main.c  -  Orquestrador do compilador C-
 * ------------------------------------------------------------
 * [Pessoa A]
 * Fluxo: le arquivo -> parser (scanner embutido) -> AST
 *        -> analise semantica -> geracao de codigo
 *        -> imprime Tabela de Simbolos, AST e Codigo Intermediario.
 * ============================================================ */

#include "globals.h"
#include "ast.h"
#include "symtab.h"
#include "semantic.h"
#include "codegen.h"
#include "parser.tab.h"

/* variaveis globais do contrato (globals.h) */
int Error  = FALSE;
int lineno = 1;

/* fornecidos pelo parser.y / scanner */
extern FILE *yyin;
TreeNode *parse(void);

/* nome legivel de um token (usado pela impressao da AST).
 * Mantido aqui para ficar perto dos #defines do parser.tab.h. */
const char *tokenToStr(int tok) {
    switch (tok) {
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

int main(int argc, char **argv) {
    if (argc < 2) {
        fprintf(stderr, "Uso: %s <arquivo.cm> [--dot saida.dot]\n", argv[0]);
        return 1;
    }

    yyin = fopen(argv[1], "r");
    if (!yyin) {
        fprintf(stderr, "Nao foi possivel abrir '%s'\n", argv[1]);
        return 1;
    }

    /* 1. Analise lexica + sintatica -> AST */
    TreeNode *tree = parse();
    fclose(yyin);
    if (Error) return 1;   /* erro sintatico ja foi reportado */

    /* 2. Analise semantica (tambem monta a tabela de simbolos) */
    analyze(tree);
    if (Error) return 1;

    /* 3. Geracao de codigo intermediario */
    generateCode(tree);

    /* 4. Saidas exigidas pelo projeto */
    printf("\n");
    st_print(stdout);

    printf("\n===== AST (texto) =====\n");
    printTree(tree, stdout);

    /* AST em Graphviz: --dot <arquivo> */
    if (argc >= 4 && strcmp(argv[2], "--dot") == 0) {
        FILE *dot = fopen(argv[3], "w");
        if (dot) {
            printTreeDot(tree, dot);
            fclose(dot);
            printf("(AST .dot gravada em %s - gere imagem com: dot -Tpng %s -o ast.png)\n",
                   argv[3], argv[3]);
        }
    }

    printf("\n");
    printCode(stdout);

    freeTree(tree);
    return 0;
}

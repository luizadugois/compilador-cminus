/* ============================================================
 * codegen.h  -  Gerador de Codigo Intermediario (3 enderecos)
 * ------------------------------------------------------------
 * Linealiza a AST em quadruplas (op, arg1, arg2, res), no estilo
 * do material de apoio do professor:
 *   (+, b, c, t1)   (=, t1, -, a)   (ifFalse, t, -, L1) ...
 *
 * Dono deste arquivo: Pessoa C.
 * ============================================================ */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/* Uma quadrupla. Campos NULL viram "-" na impressao. */
typedef struct {
    char *op;
    char *arg1;
    char *arg2;
    char *res;
} Quad;

/* emite uma quadrupla na lista global (igual emit() do professor) */
void  emit(const char *op, const char *a1, const char *a2, const char *res);

/* gera um novo temporario "t0","t1",... */
char *newTemp(void);
/* gera um novo rotulo "L0","L1",... */
char *newLabel(void);

/* percorre a AST e gera todo o codigo de 3 enderecos */
void  generateCode(TreeNode *syntaxTree);

/* imprime a lista de quadruplas no formato legivel */
void  printCode(FILE *out);

#endif /* CODEGEN_H */

/* ============================================================
 * codegen.h  -  Gerador de Codigo Intermediário (3 endereços)
 * ------------------------------------------------------------
 * Linealiza a AST em quádruplas (op, arg1, arg2, res), no estilo:
 *   (+, b, c, t1)   (=, t1, -, a)   (ifFalse, t, -, L1) ...
 * ============================================================ */

#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"

/* Uma quádrupla. Campos NULL viram "-" na impressão. */
typedef struct {
    char *op;
    char *arg1;
    char *arg2;
    char *res;
} Quad;

/* emite uma quádrupla na lista global*/
void  emit(const char *op, const char *a1, const char *a2, const char *res);

/* gera um novo temporario "t0","t1",... */
char *newTemp(void);
/* gera um novo rotulo "L0","L1",... */
char *newLabel(void);

/* percorre a AST e gera todo o código de 3 endereços */
void  generateCode(TreeNode *syntaxTree);

/* imprime a lista de quádruplas no formato legível */
void  printCode(FILE *out);

#endif /* CODEGEN_H */

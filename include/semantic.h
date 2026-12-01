/* ============================================================
 * semantic.h  -  Analisador Semantico do C-
 * ------------------------------------------------------------
 * Percorre a AST e verifica:
 *   - uso de variavel nao declarada
 *   - redeclaracao no mesmo escopo
 *   - incompatibilidade de tipos
 *   - regras de main() / input() / output()
 * Preenche o campo .type dos nos de expressao.
 *
 * Dono deste arquivo: Pessoa C.
 * ============================================================ */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Roda a analise semantica sobre a arvore. Seta Error em caso de erro. */
void analyze(TreeNode *syntaxTree);

#endif /* SEMANTIC_H */

/* ============================================================
 * semantic.h  -  Analisador Semantico do C-
 * ------------------------------------------------------------
 * Percorre a AST e verifica:
 *   - uso de variável não declarada
 *   - redeclaração no mesmo escopo
 *   - incompatibilidade de tipos
 *   - regras de main() / input() / output()
 * Preenche o campo .type dos nos de expressão.
 * ============================================================ */

#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Roda a análise semântica sobre a árvore. Seta Error em caso de erro. */
void analyze(TreeNode *syntaxTree);

#endif /* SEMANTIC_H */

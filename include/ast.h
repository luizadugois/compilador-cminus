/* ============================================================
 * ast.h  -  Arvore Sintatica Abstrata (AAS/AST) do C-
 * ------------------------------------------------------------
 * Modelo Louden: um único tipo de nó (TreeNode) com:
 *   - nodekind + (stmt|exp|decl)  : o que o nó representa
 *   - child[MAXCHILDREN]          : filhos
 *   - sibling                     : proximo nó da mesma lista
 *   - lineno                      : linha (para mensagens de erro)
 *   - attr                        : nome / valor / operador
 *   - type                        : tipo (preenchido pelo semântico)
 * ============================================================ */

#ifndef AST_H
#define AST_H

#include "globals.h"

typedef struct treeNode {
    struct treeNode *child[MAXCHILDREN];
    struct treeNode *sibling;
    int lineno;

    NodeKind nodekind;
    union {
        StmtKind stmt;
        ExpKind  exp;
        DeclKind decl;
    } kind;

    /* atributos do nó */
    union {
        int   op;     /* código do token do operador (ex.: PLUS) */
        int   val;    /* valor de um NUM                         */
        char *name;   /* nome de ID                              */
    } attr;

    ExpType type;     /* tipo da expressão (semântico preenche)  */
} TreeNode;

/* ---- Construtores (chamados nas ações do parser) ---- */
TreeNode *newStmtNode(StmtKind kind);
TreeNode *newExpNode(ExpKind kind);
TreeNode *newDeclNode(DeclKind kind);

/* utilitário: duplica string com malloc */
char *copyString(const char *s);

/* ---- Impressão da AST ---- */
/* Saída 1: texto indentado no stream dado (ex.: stdout) */
void printTree(TreeNode *tree, FILE *out);

/* Saída 2: arquivo Graphviz (.dot). Gera 'digraph' completo. */
void printTreeDot(TreeNode *tree, FILE *out);

/* libera a árvore inteira */
void freeTree(TreeNode *tree);

#endif /* AST_H */

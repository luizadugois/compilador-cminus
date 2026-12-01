/* ============================================================
 * ast.h  -  Arvore Sintatica Abstrata (AAS/AST) do C-
 * ------------------------------------------------------------
 * Modelo Louden: um unico tipo de no' (TreeNode) com:
 *   - nodekind + (stmt|exp|decl)  : o que o no' representa
 *   - child[MAXCHILDREN]          : filhos
 *   - sibling                     : proximo no' da mesma lista
 *   - lineno                      : linha (para mensagens de erro)
 *   - attr                        : nome / valor / operador
 *   - type                        : tipo (preenchido pelo semantico)
 *
 * Construtores no estilo do professor (createOpNode -> newXxxNode).
 * Dono deste arquivo: Pessoa B (parser/AST).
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

    /* atributos do no' */
    union {
        int   op;     /* codigo do token do operador (ex.: PLUS) */
        int   val;    /* valor de um NUM                         */
        char *name;   /* nome de ID                              */
    } attr;

    ExpType type;     /* tipo da expressao (semantico preenche)  */
} TreeNode;

/* ---- Construtores (chamados nas acoes do parser) ---- */
TreeNode *newStmtNode(StmtKind kind);
TreeNode *newExpNode(ExpKind kind);
TreeNode *newDeclNode(DeclKind kind);

/* utilitario: duplica string com malloc (igual strdup_safe do prof.) */
char *copyString(const char *s);

/* ---- Impressao da AST ---- */
/* Saida 1: texto indentado no stream dado (ex.: stdout) */
void printTree(TreeNode *tree, FILE *out);

/* Saida 2: arquivo Graphviz (.dot). Gera 'digraph' completo. */
void printTreeDot(TreeNode *tree, FILE *out);

/* libera a arvore inteira */
void freeTree(TreeNode *tree);

#endif /* AST_H */

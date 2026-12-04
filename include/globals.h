/* ============================================================
 * globals.h
 * ------------------------------------------------------------
 * CONTRATO COMUM do compilador C-.
 * Aqui ficam os tipos "fronteira" entre as fases:
 *   - tipos de token (compartilhados com o Bison)
 *   - tipos de nó da AST (nodekind / StmtKind / ExpKind)
 *   - tipos de dado da linguagem (int / void)
 * ============================================================ */

#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Numero máximo de filhos de um nó da AST.
 * 3 é suficiente para C-: ex. 'if' usa (condicao, entao, senao). */
#define MAXCHILDREN 3

/* ------------------------------------------------------------
 * Tipos de nó da AST
 * Um nó é de comando (statement) ou de expressão (expression).
 * ------------------------------------------------------------ */
typedef enum { StmtK, ExpK, DeclK } NodeKind;

/* Subtipos de comando */
typedef enum {
    IfK,        /* if (cond) ... [else ...]        */
    WhileK,     /* while (cond) ...                */
    ReturnK,    /* return; | return exp;           */
    CompoundK,  /* { locais; comandos }            */
    CallK       /* ativação de função: f(args)     */
} StmtKind;

/* Subtipos de expressão */
typedef enum {
    OpK,        /* operador binário/relacional: + - * / < <= > >= == != */
    ConstK,     /* NUM                             */
    IdK,        /* uso de variável simples: x      */
    SubscriptK, /* acesso a vetor: x[exp]          */
    AssignK     /* atribuição: var = exp           */
} ExpKind;

/* Subtipos de declaração */
typedef enum {
    VarK,       /* int x;                          */
    ArrVarK,    /* int x[NUM];                     */
    FunK,       /* int f(params) { ... }           */
    ParamK,     /* parâmetro simples: int x        */
    ArrParamK   /* parâmetro vetor:   int x[]      */
} DeclKind;

/* ------------------------------------------------------------
 * Tipos de dado da linguagem C- (só existem estes! rs)
 * Integer e Void são os tipos do verificador de tipos.
 * ------------------------------------------------------------ */
typedef enum { Void, Integer, UndefinedType } ExpType;

/* ------------------------------------------------------------
 * Flag global de erro. Qualquer fase que detectar erro seta
 * Error = TRUE para abortar a compilação de forma controlada.
 * ------------------------------------------------------------ */
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

extern int Error;      /* ligado por qualquer fase ao achar erro */
extern int lineno;     /* linha atual (mantida pelo scanner)      */

#endif /* GLOBALS_H */

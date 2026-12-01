/* ============================================================
 * globals.h
 * ------------------------------------------------------------
 * CONTRATO COMUM do compilador C-.
 * Aqui ficam os tipos "fronteira" entre as fases:
 *   - tipos de token (compartilhados com o Bison)
 *   - tipos de no' da AST (nodekind / StmtKind / ExpKind)
 *   - tipos de dado da linguagem (int / void)
 *
 * TODO o grupo deve concordar com este arquivo ANTES de codar.
 * Mudancas aqui afetam scanner, parser, semantico e codegen.
 * ============================================================ */

#ifndef GLOBALS_H
#define GLOBALS_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Numero maximo de filhos de um no' da AST.
 * 3 e' suficiente para C-: ex. 'if' usa (condicao, entao, senao). */
#define MAXCHILDREN 3

/* ------------------------------------------------------------
 * Tipos de no' da AST (estilo Louden/TINY)
 * Um no' e' de comando (statement) ou de expressao (expression).
 * ------------------------------------------------------------ */
typedef enum { StmtK, ExpK, DeclK } NodeKind;

/* Subtipos de comando */
typedef enum {
    IfK,        /* if (cond) ... [else ...]        */
    WhileK,     /* while (cond) ...                */
    ReturnK,    /* return; | return exp;           */
    CompoundK,  /* { locais; comandos }            */
    CallK       /* ativacao de funcao: f(args)     */
} StmtKind;

/* Subtipos de expressao */
typedef enum {
    OpK,        /* operador binario/relacional: + - * / < <= > >= == != */
    ConstK,     /* NUM                             */
    IdK,        /* uso de variavel simples: x      */
    SubscriptK, /* acesso a vetor: x[exp]          */
    AssignK     /* atribuicao: var = exp           */
} ExpKind;

/* Subtipos de declaracao */
typedef enum {
    VarK,       /* int x;                          */
    ArrVarK,    /* int x[NUM];                     */
    FunK,       /* int f(params) { ... }           */
    ParamK,     /* parametro simples: int x        */
    ArrParamK   /* parametro vetor:   int x[]      */
} DeclKind;

/* ------------------------------------------------------------
 * Tipos de dado da linguagem C- (so existem estes!)
 * Integer e Void sao os tipos do verificador de tipos.
 * ------------------------------------------------------------ */
typedef enum { Void, Integer, UndefinedType } ExpType;

/* ------------------------------------------------------------
 * Flag global de erro. Qualquer fase que detectar erro seta
 * Error = TRUE para abortar a compilacao de forma controlada.
 * ------------------------------------------------------------ */
#ifndef TRUE
#define TRUE 1
#define FALSE 0
#endif

extern int Error;      /* ligado por qualquer fase ao achar erro */
extern int lineno;     /* linha atual (mantida pelo scanner)      */

#endif /* GLOBALS_H */

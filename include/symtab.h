/* ============================================================
 * symtab.h  -  Tabela de Simbolos do C-
 * ------------------------------------------------------------
 * Baseada na pilha de escopos.
 * Cada escopo tem sua tabela; busca vai do escopo interno
 * para o externo. Guarda nome, tipo (int/void), se é função
 * ou vetor, e as linhas de uso (para impressão final).
 * ============================================================ */

#ifndef SYMTAB_H
#define SYMTAB_H

#include "globals.h"
#include "ast.h"   /* para copyString() */

/* categoria do símbolo */
typedef enum { S_VAR, S_ARRAY, S_FUNC, S_PARAM } SymKind;

/* ---- controle de escopo (pilha) ---- */
void   st_enterScope(const char *scopeName); /* empilha novo escopo    */
void   st_leaveScope(void);                   /* desempilha escopo atual*/
const char *st_currentScopeName(void);

/* ---- inserção e busca ---- */
/* Insere um símbolo no escopo atual.
 * Retorna 0 se ok, -1 se JÁ existe no escopo atual (redeclaração). */
int    st_insert(const char *name, ExpType type, SymKind kind, int lineno);

/* Registra mais um uso (linha) de um símbolo ja existente. */
void   st_addLine(const char *name, int lineno);

/* Busca em TODOS os escopos (interno -> externo). NULL se n achar. */
int    st_lookup(const char *name, ExpType *outType, SymKind *outKind);

/* Busca SÓ no escopo atual (para detectar redeclaração). */
int    st_lookupCurrentScope(const char *name);

/* ---- impressão final exigida pelo projeto ---- */
void   st_print(FILE *out);

/* inicializa a tabela e injeta input()/output() no escopo global */
void   st_init(void);

#endif /* SYMTAB_H */

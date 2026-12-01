/* ============================================================
 * symtab.h  -  Tabela de Simbolos do C-
 * ------------------------------------------------------------
 * Baseada na ideia do professor (seman2.y): pilha de escopos.
 * Cada escopo tem sua tabela; busca vai do escopo interno
 * para o externo. Guarda nome, tipo (int/void), se e' funcao
 * ou vetor, e as linhas de uso (para impressao final).
 *
 * Dono deste arquivo: Pessoa C (symtab/semantico/codegen).
 * ============================================================ */

#ifndef SYMTAB_H
#define SYMTAB_H

#include "globals.h"
#include "ast.h"   /* para copyString() */

/* categoria do simbolo */
typedef enum { S_VAR, S_ARRAY, S_FUNC, S_PARAM } SymKind;

/* ---- controle de escopo (pilha) ---- */
void   st_enterScope(const char *scopeName); /* empilha novo escopo    */
void   st_leaveScope(void);                   /* desempilha escopo atual*/
const char *st_currentScopeName(void);

/* ---- insercao e busca ---- */
/* Insere um simbolo no escopo atual.
 * Retorna 0 se ok, -1 se JA existe no escopo atual (redeclaracao). */
int    st_insert(const char *name, ExpType type, SymKind kind, int lineno);

/* Registra mais um uso (linha) de um simbolo ja existente. */
void   st_addLine(const char *name, int lineno);

/* Busca em TODOS os escopos (interno -> externo). NULL se nao achar. */
int    st_lookup(const char *name, ExpType *outType, SymKind *outKind);

/* Busca SO no escopo atual (para detectar redeclaracao). */
int    st_lookupCurrentScope(const char *name);

/* ---- impressao final exigida pelo projeto ---- */
void   st_print(FILE *out);

/* inicializa a tabela e injeta input()/output() no escopo global */
void   st_init(void);

#endif /* SYMTAB_H */

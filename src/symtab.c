/* ============================================================
 * symtab.c  -  Tabela de Simbolos com pilha de escopos
 * ------------------------------------------------------------
 * [Pessoa C]
 * Baseado em seman2.y (enter_scope/leave_scope/find_var do prof.),
 * acrescentando tipo (int/void), categoria (var/vetor/func/param)
 * e registro de linhas de uso para a impressao final.
 * ============================================================ */

#include "symtab.h"

#define HASH_SIZE 211

/* lista de linhas onde o simbolo aparece */
typedef struct LineNode {
    int lineno;
    struct LineNode *next;
} LineNode;

/* um simbolo */
typedef struct Symbol {
    char   *name;
    ExpType type;
    SymKind kind;
    LineNode *lines;
    struct Symbol *next;   /* colisao no bucket */
} Symbol;

/* um escopo = uma tabela hash + ponteiro para o escopo externo */
typedef struct Scope {
    char   *name;
    Symbol *buckets[HASH_SIZE];
    struct Scope *parent;
} Scope;

static Scope *topScope = NULL;

/* hash simples (igual ao usado no TINY do Louden) */
static int hash(const char *key) {
    int h = 0;
    while (*key) { h = ((h << 4) + *key) % HASH_SIZE; key++; }
    return h;
}

void st_init(void) {
    topScope = NULL;
    st_enterScope("global");
    /* funcoes predefinidas exigidas pelo projeto */
    st_insert("input",  Integer, S_FUNC, 0);
    st_insert("output", Void,    S_FUNC, 0);
}

void st_enterScope(const char *scopeName) {
    Scope *s = (Scope *) calloc(1, sizeof(Scope));
    s->name = copyString(scopeName);
    s->parent = topScope;
    topScope = s;
}

void st_leaveScope(void) {
    /* NOTA (Pessoa C): para a impressao final da tabela com TODOS os
     * escopos, talvez voce prefira NAO liberar aqui e sim guardar os
     * escopos encerrados numa lista. Decidir junto na integracao. */
    if (topScope == NULL) return;
    Scope *old = topScope;
    topScope = topScope->parent;
    /* liberacao detalhada: TODO(C) se optar por liberar */
    (void) old;
}

const char *st_currentScopeName(void) {
    return topScope ? topScope->name : "(nenhum)";
}

static Symbol *findInScope(Scope *sc, const char *name) {
    for (Symbol *s = sc->buckets[hash(name)]; s != NULL; s = s->next)
        if (strcmp(s->name, name) == 0) return s;
    return NULL;
}

int st_lookupCurrentScope(const char *name) {
    if (!topScope) return 0;
    return findInScope(topScope, name) != NULL;
}

int st_insert(const char *name, ExpType type, SymKind kind, int lineno) {
    if (findInScope(topScope, name) != NULL)
        return -1;   /* redeclaracao no mesmo escopo */

    Symbol *s = (Symbol *) calloc(1, sizeof(Symbol));
    s->name = copyString(name);
    s->type = type;
    s->kind = kind;
    if (lineno > 0) {
        s->lines = (LineNode *) malloc(sizeof(LineNode));
        s->lines->lineno = lineno;
        s->lines->next = NULL;
    }
    int b = hash(name);
    s->next = topScope->buckets[b];
    topScope->buckets[b] = s;
    return 0;
}

void st_addLine(const char *name, int lineno) {
    for (Scope *sc = topScope; sc != NULL; sc = sc->parent) {
        Symbol *s = findInScope(sc, name);
        if (s != NULL) {
            LineNode *ln = (LineNode *) malloc(sizeof(LineNode));
            ln->lineno = lineno;
            ln->next = s->lines;
            s->lines = ln;
            return;
        }
    }
}

int st_lookup(const char *name, ExpType *outType, SymKind *outKind) {
    for (Scope *sc = topScope; sc != NULL; sc = sc->parent) {
        Symbol *s = findInScope(sc, name);
        if (s != NULL) {
            if (outType) *outType = s->type;
            if (outKind) *outKind = s->kind;
            return 1;
        }
    }
    return 0;
}

static const char *kindStr(SymKind k) {
    switch (k) {
        case S_VAR:   return "var";
        case S_ARRAY: return "vetor";
        case S_FUNC:  return "funcao";
        case S_PARAM: return "param";
    }
    return "?";
}

void st_print(FILE *out) {
    fprintf(out, "===== TABELA DE SIMBOLOS =====\n");
    fprintf(out, "%-14s %-8s %-8s %-10s %s\n",
            "Nome", "Tipo", "Cat.", "Escopo", "Linhas");
    fprintf(out, "------------------------------------------------------\n");
    /* NOTA(C): se escopos forem liberados em st_leaveScope, aqui so'
     * aparecera o escopo global. Veja a NOTA em st_leaveScope. */
    for (Scope *sc = topScope; sc != NULL; sc = sc->parent) {
        for (int i = 0; i < HASH_SIZE; i++) {
            for (Symbol *s = sc->buckets[i]; s != NULL; s = s->next) {
                fprintf(out, "%-14s %-8s %-8s %-10s ",
                        s->name,
                        s->type == Integer ? "int" : "void",
                        kindStr(s->kind),
                        sc->name);
                for (LineNode *ln = s->lines; ln != NULL; ln = ln->next)
                    fprintf(out, "%d ", ln->lineno);
                fprintf(out, "\n");
            }
        }
    }
    fprintf(out, "==============================\n");
}

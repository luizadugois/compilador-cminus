/* ============================================================
 * symtab.c  -  Tabela de Simbolos com pilha de escopos
 * ------------------------------------------------------------
 * [Pessoa C]
 * Segue o modelo mostrado em aula (seman2.y): cada escopo guarda
 * suas variaveis numa LISTA ENCADEADA simples; os escopos formam
 * uma PILHA (escopo interno -> externo). Acrescentamos ao modelo
 * do professor: tipo (int/void), categoria (var/vetor/func/param)
 * e as linhas de uso de cada simbolo (para a impressao final).
 *
 * DECISAO DE PROJETO (escopos arquivados):
 *   st_leaveScope() NAO destroi o escopo; move-o para uma lista
 *   de "arquivados". Assim a BUSCA semantica anda so' pela pilha
 *   ativa (escopo correto), mas a IMPRESSAO final mostra todos os
 *   escopos (tabela completa, como exige o projeto).
 * ============================================================ */

#include "symtab.h"

/* lista de linhas onde o simbolo aparece (mais recente na frente) */
typedef struct LineNode {
    int lineno;
    struct LineNode *next;
} LineNode;

/* um simbolo da tabela (no' da lista encadeada do escopo) */
typedef struct Symbol {
    char   *name;
    ExpType type;
    SymKind kind;
    LineNode *lines;
    struct Symbol *next;   /* proximo simbolo DO MESMO escopo */
} Symbol;

/* um escopo = lista de simbolos + ponteiro para o escopo externo */
typedef struct Scope {
    char   *name;                 /* "global", "gcd", "main", ... */
    Symbol *symbols;              /* lista encadeada de simbolos  */
    struct Scope *parent;         /* escopo imediatamente externo */
    struct Scope *archivedNext;   /* encadeia os escopos arquivados */
} Scope;

/* pilha de escopos ATIVOS (topo = escopo corrente) */
static Scope *topScope = NULL;

/* lista de escopos JA ENCERRADOS, mantida so' para a impressao final */
static Scope *archived = NULL;

/* ------------------------------------------------------------
 * Inicializacao: cria o escopo global e injeta input()/output(),
 * que o projeto considera predefinidas no ambiente global.
 * ------------------------------------------------------------ */
void st_init(void) {
    topScope = NULL;
    archived = NULL;
    st_enterScope("global");
    st_insert("input",  Integer, S_FUNC, 0);  /* int  input(void)   */
    st_insert("output", Void,    S_FUNC, 0);  /* void output(int x) */
}

/* ------------------------------------------------------------
 * Controle de escopo (pilha) - igual enter_scope/leave_scope do prof.
 * ------------------------------------------------------------ */
void st_enterScope(const char *scopeName) {
    Scope *s = (Scope *) calloc(1, sizeof(Scope));
    s->name = copyString(scopeName);
    s->symbols = NULL;
    s->parent = topScope;
    s->archivedNext = NULL;
    topScope = s;
}

/* Desempilha o escopo atual e o guarda na lista de arquivados.
 * (NAO libera a memoria: precisamos dele para a impressao final.) */
void st_leaveScope(void) {
    if (topScope == NULL) return;
    Scope *old = topScope;
    topScope = topScope->parent;
    old->archivedNext = archived;
    archived = old;
}

const char *st_currentScopeName(void) {
    return topScope ? topScope->name : "(nenhum)";
}

/* ------------------------------------------------------------
 * Busca (percorre a lista encadeada do escopo) - igual find_var
 * ------------------------------------------------------------ */
static Symbol *findInScope(Scope *sc, const char *name) {
    if (sc == NULL) return NULL;
    for (Symbol *s = sc->symbols; s != NULL; s = s->next)
        if (strcmp(s->name, name) == 0)
            return s;
    return NULL;
}

/* So' o escopo atual (detecta redeclaracao) - igual find_var_current */
int st_lookupCurrentScope(const char *name) {
    return findInScope(topScope, name) != NULL;
}

/* Todos os escopos ativos, do interno para o externo - igual find_var */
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

/* ------------------------------------------------------------
 * Insercao (no inicio da lista do escopo atual) - igual declare_var
 * Retorna 0 se ok, -1 se JA existe no escopo atual (redeclaracao).
 * ------------------------------------------------------------ */
int st_insert(const char *name, ExpType type, SymKind kind, int lineno) {
    if (findInScope(topScope, name) != NULL)
        return -1;   /* redeclaracao no mesmo escopo */

    Symbol *s = (Symbol *) calloc(1, sizeof(Symbol));
    s->name = copyString(name);
    s->type = type;
    s->kind = kind;
    s->lines = NULL;
    if (lineno > 0) {
        s->lines = (LineNode *) malloc(sizeof(LineNode));
        s->lines->lineno = lineno;
        s->lines->next = NULL;
    }
    /* insere na frente da lista do escopo atual */
    s->next = topScope->symbols;
    topScope->symbols = s;
    return 0;
}

/* Acrescenta mais uma linha de uso a um simbolo ja existente.
 * Busca do escopo interno para o externo (onde o nome estiver visivel). */
void st_addLine(const char *name, int lineno) {
    for (Scope *sc = topScope; sc != NULL; sc = sc->parent) {
        Symbol *s = findInScope(sc, name);
        if (s != NULL) {
            if (s->lines != NULL && s->lines->lineno == lineno) return; /* evita duplicar */
            LineNode *ln = (LineNode *) malloc(sizeof(LineNode));
            ln->lineno = lineno;
            ln->next = s->lines;
            s->lines = ln;
            return;
        }
    }
}

/* ------------------------------------------------------------
 * Impressao final da tabela (ativos + arquivados)
 * ------------------------------------------------------------ */
static const char *kindStr(SymKind k) {
    switch (k) {
        case S_VAR:   return "var";
        case S_ARRAY: return "vetor";
        case S_FUNC:  return "funcao";
        case S_PARAM: return "param";
    }
    return "?";
}

/* imprime as linhas em ordem crescente (a lista guarda do mais
 * recente ao mais antigo, entao invertemos antes de imprimir) */
static void printLines(FILE *out, LineNode *lines) {
    int count = 0;
    for (LineNode *ln = lines; ln != NULL; ln = ln->next) count++;
    if (count == 0) { fprintf(out, "-"); return; }

    int *arr = (int *) malloc(count * sizeof(int));
    int i = 0;
    for (LineNode *ln = lines; ln != NULL; ln = ln->next) arr[i++] = ln->lineno;
    for (i = count - 1; i >= 0; i--)
        fprintf(out, "%d%s", arr[i], i > 0 ? " " : "");
    free(arr);
}

/* imprime os simbolos de um escopo na ordem em que foram declarados.
 * Como inserimos na frente da lista, ela esta em ordem inversa; para
 * imprimir na ordem de declaracao, coletamos e percorremos ao contrario. */
static void printScope(FILE *out, Scope *sc) {
    int count = 0;
    for (Symbol *s = sc->symbols; s != NULL; s = s->next) count++;
    if (count == 0) return;

    Symbol **arr = (Symbol **) malloc(count * sizeof(Symbol *));
    int i = 0;
    for (Symbol *s = sc->symbols; s != NULL; s = s->next) arr[i++] = s;

    for (i = count - 1; i >= 0; i--) {
        Symbol *s = arr[i];
        fprintf(out, "%-14s %-8s %-8s %-10s ",
                s->name,
                s->type == Integer ? "int" : "void",
                kindStr(s->kind),
                sc->name);
        printLines(out, s->lines);
        fprintf(out, "\n");
    }
    free(arr);
}

void st_print(FILE *out) {
    fprintf(out, "===== TABELA DE SIMBOLOS =====\n");
    fprintf(out, "%-14s %-8s %-8s %-10s %s\n",
            "Nome", "Tipo", "Cat.", "Escopo", "Linhas");
    fprintf(out, "------------------------------------------------------\n");

    /* 1) escopos ainda ativos (no fim, normalmente so' o global) */
    for (Scope *sc = topScope; sc != NULL; sc = sc->parent)
        printScope(out, sc);

    /* 2) escopos ja encerrados (funcoes/blocos), guardados ao sair */
    for (Scope *sc = archived; sc != NULL; sc = sc->archivedNext)
        printScope(out, sc);

    fprintf(out, "==============================\n");
}

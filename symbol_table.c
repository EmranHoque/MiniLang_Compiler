#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "symbol_table.h"

/* ── current scope pointer ───────────────────────────────────────────── */
static Scope *current_scope = NULL;
static int symbol_counter = 0;

/* ── djb2 hash ───────────────────────────────────────────────────────── */
static unsigned int hash(const char *s) {
    unsigned int h = 5381;
    while (*s) h = ((h << 5) + h) ^ (unsigned char)*s++;
    return h % SYM_TABLE_SIZE;
}

/* ── scope management ────────────────────────────────────────────────── */
void sym_push_scope(void) {
    Scope *s = calloc(1, sizeof(Scope));
    if (!s) { fprintf(stderr, "OOM\n"); exit(1); }
    s->parent = current_scope;
    s->level  = current_scope ? current_scope->level + 1 : 0;
    current_scope = s;
}

void sym_pop_scope(void) {
    if (!current_scope) return;
    Scope *old = current_scope;
    current_scope = old->parent;
    /* free all symbols in this scope */
    for (int i = 0; i < SYM_TABLE_SIZE; i++) {
        Symbol *sym = old->buckets[i];
        while (sym) {
            Symbol *nxt = sym->next;
            free(sym->name);
            if (sym->unique_name) free(sym->unique_name);
            free(sym);
            sym = nxt;
        }
    }
    free(old);
}

int sym_current_level(void) {
    return current_scope ? current_scope->level : -1;
}

/* ── declare a new symbol in current scope ───────────────────────────── */
int sym_declare(const char *name, DataType dtype, int line) {
    if (!current_scope) {
        fprintf(stderr, "Error (line %d): no active scope\n", line);
        return 0;
    }
    /* duplicate-in-same-scope check */
    if (sym_lookup_local(name)) {
        fprintf(stderr, "Semantic Error (line %d): '%s' already declared in this scope\n",
                line, name);
        return 0;
    }
    Symbol *sym  = malloc(sizeof(Symbol));
    sym->name    = strdup(name);

    char buf[128];
    snprintf(buf, sizeof(buf), "%s_%d", name, symbol_counter++);
    sym->unique_name = strdup(buf);

    sym->dtype   = dtype;
    sym->scope_level = current_scope->level;
    unsigned int h = hash(name);
    sym->next    = current_scope->buckets[h];
    current_scope->buckets[h] = sym;
    return 1;
}

/* ── lookup: walk from current scope up to global ────────────────────── */
Symbol *sym_lookup(const char *name) {
    unsigned int h = hash(name);
    for (Scope *sc = current_scope; sc; sc = sc->parent) {
        for (Symbol *s = sc->buckets[h]; s; s = s->next)
            if (strcmp(s->name, name) == 0) return s;
    }
    return NULL;
}

/* ── lookup only in current scope ────────────────────────────────────── */
Symbol *sym_lookup_local(const char *name) {
    if (!current_scope) return NULL;
    unsigned int h = hash(name);
    for (Symbol *s = current_scope->buckets[h]; s; s = s->next)
        if (strcmp(s->name, name) == 0) return s;
    return NULL;
}

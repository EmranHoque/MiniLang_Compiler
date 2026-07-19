#ifndef SYMBOL_TABLE_H
#define SYMBOL_TABLE_H

#include "ast.h"

/* ── Symbol ──────────────────────────────────────────────────────────── */
typedef struct Symbol {
    char       *name;
    char       *unique_name;
    DataType    dtype;
    int         scope_level;
    struct Symbol *next;   /* chain in hash bucket */
} Symbol;

/* ── Scope stack entry ───────────────────────────────────────────────── */
#define SYM_TABLE_SIZE 64

typedef struct Scope {
    Symbol     *buckets[SYM_TABLE_SIZE];
    struct Scope *parent;
    int          level;
} Scope;

/* ── API ─────────────────────────────────────────────────────────────── */
void    sym_push_scope  (void);
void    sym_pop_scope   (void);
int     sym_declare     (const char *name, DataType dtype, int line);
Symbol *sym_lookup      (const char *name);           /* current + parents */
Symbol *sym_lookup_local(const char *name);           /* current scope only */
int     sym_current_level(void);

#endif

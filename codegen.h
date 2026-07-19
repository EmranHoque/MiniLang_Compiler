#ifndef CODEGEN_H
#define CODEGEN_H

#include "ast.h"
#include <stdio.h>

/* ── Three-Address Code instruction types ────────────────────────────── */
typedef enum {
    TAC_ASSIGN,     /* x = y              */
    TAC_BINOP,      /* x = y op z         */
    TAC_UNOP,       /* x = op y           */
    TAC_COPY,       /* x = y  (copy prop) */
    TAC_LABEL,      /* L:                 */
    TAC_GOTO,       /* goto L             */
    TAC_IF_GOTO,    /* if x goto L        */
    TAC_IFNOT_GOTO, /* ifnot x goto L     */
    TAC_PRINT,      /* print x            */
    TAC_NOP         /* removed instr      */
} TACKind;

typedef struct TACInstr {
    TACKind  kind;
    char    *result;   /* destination / label */
    char    *arg1;
    char    *arg2;
    char     op[4];
    struct TACInstr *next;
} TACInstr;

/* ── TAC list ─────────────────────────────────────────────────────────── */
typedef struct {
    TACInstr *head;
    TACInstr *tail;
} TACList;

/* ── Code generation ─────────────────────────────────────────────────── */
TACList *codegen       (ASTNode *root);
void     tac_emit_list (TACList *list, FILE *out);

/* ── Optimiser (operates in-place on TACList) ────────────────────────── */
void     optimize      (TACList *list);

/* ── Target code generation ──────────────────────────────────────────── */
void     target_gen    (TACList *list, FILE *out);

#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>
#include "codegen.h"
#include "ast.h"

/* ═══════════════════════════════════════════════════════════════════════
   §1  HELPER UTILITIES
   ═══════════════════════════════════════════════════════════════════════ */

static int temp_counter  = 0;
static int label_counter = 0;

static char *new_temp(void) {
    char buf[32];
    snprintf(buf, sizeof(buf), "t%d", temp_counter++);
    return strdup(buf);
}

static char *new_label(void) {
    char buf[32];
    snprintf(buf, sizeof(buf), "L%d", label_counter++);
    return strdup(buf);
}

static char *int_to_str(int v) {
    char buf[32];
    snprintf(buf, sizeof(buf), "%d", v);
    return strdup(buf);
}

/* ── TACInstr allocator ──────────────────────────────────────────────── */
static TACInstr *new_instr(TACKind kind) {
    TACInstr *i = calloc(1, sizeof(TACInstr));
    if (!i) { fprintf(stderr, "OOM\n"); exit(1); }
    i->kind = kind;
    return i;
}

/* ── Append to list ──────────────────────────────────────────────────── */
static void emit(TACList *L, TACInstr *i) {
    if (!L->head) { L->head = L->tail = i; }
    else          { L->tail->next = i; L->tail = i; }
}

/* ── Convenience emitters ────────────────────────────────────────────── */
static void emit_assign(TACList *L, const char *res, const char *arg1) {
    TACInstr *i = new_instr(TAC_ASSIGN);
    i->result = strdup(res);
    i->arg1   = strdup(arg1);
    emit(L, i);
}

static void emit_binop(TACList *L, const char *res,
                       const char *a1, const char *op, const char *a2) {
    TACInstr *i = new_instr(TAC_BINOP);
    i->result = strdup(res);
    i->arg1   = strdup(a1);
    i->arg2   = strdup(a2);
    strncpy(i->op, op, 3); i->op[3] = '\0';
    emit(L, i);
}

static void emit_unop(TACList *L, const char *res, const char *op, const char *a1) {
    TACInstr *i = new_instr(TAC_UNOP);
    i->result = strdup(res);
    i->arg1   = strdup(a1);
    strncpy(i->op, op, 3); i->op[3] = '\0';
    emit(L, i);
}

static void emit_label(TACList *L, const char *lbl) {
    TACInstr *i = new_instr(TAC_LABEL);
    i->result = strdup(lbl);
    emit(L, i);
}

static void emit_goto(TACList *L, const char *lbl) {
    TACInstr *i = new_instr(TAC_GOTO);
    i->result = strdup(lbl);
    emit(L, i);
}

static void emit_if_goto(TACList *L, const char *cond, const char *lbl) {
    TACInstr *i = new_instr(TAC_IF_GOTO);
    i->arg1   = strdup(cond);
    i->result = strdup(lbl);
    emit(L, i);
}

static void emit_ifnot_goto(TACList *L, const char *cond, const char *lbl) {
    TACInstr *i = new_instr(TAC_IFNOT_GOTO);
    i->arg1   = strdup(cond);
    i->result = strdup(lbl);
    emit(L, i);
}

static void emit_print(TACList *L, const char *val) {
    TACInstr *i = new_instr(TAC_PRINT);
    i->arg1 = strdup(val);
    emit(L, i);
}

/* ═══════════════════════════════════════════════════════════════════════
   §2  EXPRESSION CODE-GEN  (returns name of result temporary/var)
   ═══════════════════════════════════════════════════════════════════════ */

static char *gen_expr(TACList *L, ASTNode *n) {
    if (!n) return strdup("0");

    switch (n->type) {

        case NODE_INT_LIT:
            return int_to_str(n->ival);

        case NODE_BOOL_LIT:
            return int_to_str(n->ival);   /* 0 / 1 */

        case NODE_ID:
            return strdup(n->sval);

        case NODE_UNOP: {
            char *a  = gen_expr(L, n->left);
            char *t  = new_temp();
            emit_unop(L, t, n->op, a);
            free(a);
            return t;
        }

        case NODE_BINOP: {
            char *a = gen_expr(L, n->left);
            char *b = gen_expr(L, n->right);
            char *t = new_temp();
            emit_binop(L, t, a, n->op, b);
            free(a); free(b);
            return t;
        }

        default:
            return strdup("0");
    }
}

/* ═══════════════════════════════════════════════════════════════════════
   §3  STATEMENT CODE-GEN
   ═══════════════════════════════════════════════════════════════════════ */

static void gen_stmt(TACList *L, ASTNode *n) {
    if (!n) return;

    switch (n->type) {

        case NODE_PROGRAM:
        case NODE_BLOCK:
            gen_stmt(L, n->left);
            break;

        case NODE_DECL:
            if (n->left) {
                /* int x = expr  →  x = <expr result> */
                char *val = gen_expr(L, n->left);
                emit_assign(L, n->sval, val);
                free(val);
            }
            break;

        case NODE_ASSIGN: {
            char *val = gen_expr(L, n->left);
            emit_assign(L, n->sval, val);
            free(val);
            break;
        }

        case NODE_IF: {
            char *cond = gen_expr(L, n->left);
            if (n->extra) {
                /* if-else */
                char *lbl_else = new_label();
                char *lbl_end  = new_label();
                emit_ifnot_goto(L, cond, lbl_else);
                gen_stmt(L, n->right);          /* then */
                emit_goto(L, lbl_end);
                emit_label(L, lbl_else);
                gen_stmt(L, n->extra);          /* else */
                emit_label(L, lbl_end);
                free(lbl_else); free(lbl_end);
            } else {
                /* if only */
                char *lbl_end = new_label();
                emit_ifnot_goto(L, cond, lbl_end);
                gen_stmt(L, n->right);
                emit_label(L, lbl_end);
                free(lbl_end);
            }
            free(cond);
            break;
        }

        case NODE_WHILE: {
            char *lbl_start = new_label();
            char *lbl_end   = new_label();
            emit_label(L, lbl_start);
            char *cond = gen_expr(L, n->left);
            emit_ifnot_goto(L, cond, lbl_end);
            gen_stmt(L, n->right);
            emit_goto(L, lbl_start);
            emit_label(L, lbl_end);
            free(cond); free(lbl_start); free(lbl_end);
            break;
        }

        case NODE_PRINT: {
            char *val = gen_expr(L, n->left);
            emit_print(L, val);
            free(val);
            break;
        }

        default:
            break;
    }

    gen_stmt(L, n->next);
}

/* ── public entry ────────────────────────────────────────────────────── */
TACList *codegen(ASTNode *root) {
    TACList *L = calloc(1, sizeof(TACList));
    gen_stmt(L, root);
    return L;
}

/* ═══════════════════════════════════════════════════════════════════════
   §4  TAC PRINTER
   ═══════════════════════════════════════════════════════════════════════ */
void tac_emit_list(TACList *list, FILE *out) {
    for (TACInstr *i = list->head; i; i = i->next) {
        if (i->kind == TAC_NOP) continue;
        switch (i->kind) {
            case TAC_ASSIGN:
                fprintf(out, "    %s = %s\n", i->result, i->arg1);
                break;
            case TAC_BINOP:
                fprintf(out, "    %s = %s %s %s\n",
                        i->result, i->arg1, i->op, i->arg2);
                break;
            case TAC_UNOP:
                fprintf(out, "    %s = %s%s\n", i->result, i->op, i->arg1);
                break;
            case TAC_COPY:
                fprintf(out, "    %s = %s\n", i->result, i->arg1);
                break;
            case TAC_LABEL:
                fprintf(out, "%s:\n", i->result);
                break;
            case TAC_GOTO:
                fprintf(out, "    goto %s\n", i->result);
                break;
            case TAC_IF_GOTO:
                fprintf(out, "    if %s goto %s\n", i->arg1, i->result);
                break;
            case TAC_IFNOT_GOTO:
                fprintf(out, "    ifnot %s goto %s\n", i->arg1, i->result);
                break;
            case TAC_PRINT:
                fprintf(out, "    print %s\n", i->arg1);
                break;
            default: break;
        }
    }
}

/* ═══════════════════════════════════════════════════════════════════════
   §5  OPTIMISER
   ═══════════════════════════════════════════════════════════════════════ */

/* ── helpers ─────────────────────────────────────────────────────────── */
static int is_int_str(const char *s, int *out) {
    if (!s) return 0;
    char *end;
    long v = strtol(s, &end, 10);
    if (*end == '\0' && end != s) { *out = (int)v; return 1; }
    return 0;
}

static int is_temp(const char *s) {
    return s && s[0] == 't' && s[1] >= '0' && s[1] <= '9';
}

/* ── Pass 1: constant folding ────────────────────────────────────────── */
static void pass_const_fold(TACList *L) {
    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind != TAC_BINOP) continue;
        int a, b;
        if (!is_int_str(i->arg1, &a) || !is_int_str(i->arg2, &b)) continue;
        int res = 0;
        int valid = 1;
        char *op = i->op;
        if      (strcmp(op,"+")==0)  res = a + b;
        else if (strcmp(op,"-")==0)  res = a - b;
        else if (strcmp(op,"*")==0)  res = a * b;
        else if (strcmp(op,"/")==0)  { if (b==0){valid=0;} else res=a/b; }
        else if (strcmp(op,"<")==0)  res = a <  b;
        else if (strcmp(op,">")==0)  res = a >  b;
        else if (strcmp(op,"==")==0) res = a == b;
        else if (strcmp(op,"!=")==0) res = a != b;
        else valid = 0;
        if (valid) {
            i->kind = TAC_ASSIGN;
            free(i->arg1); free(i->arg2);
            i->arg1 = int_to_str(res);
            i->arg2 = NULL;
            memset(i->op, 0, sizeof(i->op));
        }
    }
}

/* ── Pass 2: copy propagation ────────────────────────────────────────── */
#define MAX_COPIES 256
static void pass_copy_prop(TACList *L) {
    char *from[MAX_COPIES], *to[MAX_COPIES];
    int  ncopy = 0;

    /* collect copies: t = literal-or-var */
    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind != TAC_ASSIGN) continue;
        if (!is_temp(i->result))   continue;
        if (ncopy < MAX_COPIES) {
            from[ncopy] = i->result;
            to[ncopy]   = i->arg1;
            ncopy++;
        }
    }

    /* replace uses */
    for (TACInstr *i = L->head; i; i = i->next) {
        for (int k = 0; k < ncopy; k++) {
            #define SUB(field) \
                if (i->field && strcmp(i->field, from[k])==0) { \
                    free(i->field); i->field = strdup(to[k]); }
            SUB(arg1) SUB(arg2)
            #undef SUB
        }
    }
}

/* ── Pass 3: algebraic simplifications ──────────────────────────────── */
static void pass_algebraic(TACList *L) {
    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind != TAC_BINOP) continue;
        char *op = i->op;
        int a, b;
        int a_const = is_int_str(i->arg1, &a);
        int b_const = is_int_str(i->arg2, &b);

        /* x * 0 = 0 */
        if (strcmp(op,"*")==0 && b_const && b==0) {
            i->kind = TAC_ASSIGN; free(i->arg1); free(i->arg2);
            i->arg1 = strdup("0"); i->arg2 = NULL;
        }
        /* 0 * x = 0 */
        else if (strcmp(op,"*")==0 && a_const && a==0) {
            i->kind = TAC_ASSIGN; free(i->arg1); free(i->arg2);
            i->arg1 = strdup("0"); i->arg2 = NULL;
        }
        /* x * 1 = x */
        else if (strcmp(op,"*")==0 && b_const && b==1) {
            i->kind = TAC_ASSIGN; free(i->arg2); i->arg2 = NULL;
        }
        /* 1 * x = x */
        else if (strcmp(op,"*")==0 && a_const && a==1) {
            i->kind = TAC_ASSIGN; free(i->arg1);
            i->arg1 = i->arg2; i->arg2 = NULL;
        }
        /* x + 0 = x  or  x - 0 = x */
        else if ((strcmp(op,"+")==0||strcmp(op,"-")==0) && b_const && b==0) {
            i->kind = TAC_ASSIGN; free(i->arg2); i->arg2 = NULL;
        }
        /* 0 + x = x */
        else if (strcmp(op,"+")==0 && a_const && a==0) {
            i->kind = TAC_ASSIGN; free(i->arg1);
            i->arg1 = i->arg2; i->arg2 = NULL;
        }
    }
}

/* ── Pass 4: dead temporary elimination ─────────────────────────────── */
static void pass_dead_temp(TACList *L) {
    /* Mark temporaries that are used anywhere as args */
#define USED_SET 512
    char *used[USED_SET];
    int   nused = 0;

    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind == TAC_NOP) continue;
        #define MARK(f) \
            if (i->f && is_temp(i->f) && nused < USED_SET) { \
                int found = 0; \
                for (int k=0;k<nused;k++) if(strcmp(used[k],i->f)==0){found=1;break;} \
                if (!found) used[nused++] = i->f; \
            }
        MARK(arg1) MARK(arg2)
        #undef MARK
        /* result of IF/IFNOT/PRINT/GOTO/LABEL is used by control-flow */
        if (i->kind==TAC_IF_GOTO||i->kind==TAC_IFNOT_GOTO)
            if (i->arg1 && is_temp(i->arg1)) {
                int found=0;
                for(int k=0;k<nused;k++) if(strcmp(used[k],i->arg1)==0){found=1;break;}
                if(!found && nused<USED_SET) used[nused++]=i->arg1;
            }
    }

    /* Remove TAC_ASSIGN/BINOP/UNOP whose result temp is never used */
    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind!=TAC_ASSIGN && i->kind!=TAC_BINOP && i->kind!=TAC_UNOP) continue;
        if (!i->result || !is_temp(i->result)) continue;
        int found = 0;
        for (int k = 0; k < nused; k++)
            if (strcmp(used[k], i->result)==0) { found=1; break; }
        if (!found) i->kind = TAC_NOP;
    }
}

/* ── Pass 5: unreachable code after unconditional goto ───────────────── */
static void pass_unreachable(TACList *L) {
    int dead = 0;
    for (TACInstr *i = L->head; i; i = i->next) {
        if (i->kind == TAC_LABEL) { dead = 0; continue; }
        if (dead) { i->kind = TAC_NOP; continue; }
        if (i->kind == TAC_GOTO) dead = 1;
    }
}

/* ── public optimiser entry ──────────────────────────────────────────── */
void optimize(TACList *list) {
    /* Run multiple passes until no further change (simple fixed-point) */
    for (int iter = 0; iter < 4; iter++) {
        pass_const_fold(list);
        pass_algebraic(list);
        pass_copy_prop(list);
        pass_dead_temp(list);
        pass_unreachable(list);
    }
}

/* ═══════════════════════════════════════════════════════════════════════
   §6  TARGET CODE GENERATION  (simplified stack-machine pseudo-assembly)
   ═══════════════════════════════════════════════════════════════════════ */

/*  Register model: we use a simple accumulator (ACC) + stack.
    Instructions emitted:
      LOAD  x      ; ACC = x  (var or literal)
      STORE x      ; x = ACC
      PUSH         ; push ACC
      POP          ; ACC = top of stack, pop
      ADD / SUB / MUL / DIV
      CMP_LT / CMP_GT / CMP_EQ / CMP_NE
      NEG          ; ACC = -ACC
      NOT          ; ACC = !ACC
      JMP  L
      JZ   L       ; jump if ACC == 0
      JNZ  L       ; jump if ACC != 0
      PRINT        ; output ACC
      LABEL L:
*/

void target_gen(TACList *list, FILE *out) {
    fprintf(out, "\n; ======= Target Code (Stack-Machine Assembly) =======\n");
    for (TACInstr *i = list->head; i; i = i->next) {
        if (i->kind == TAC_NOP) continue;
        switch (i->kind) {

            case TAC_ASSIGN:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    STORE %s\n", i->result);
                break;

            case TAC_COPY:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    STORE %s\n", i->result);
                break;

            case TAC_BINOP: {
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    PUSH\n");
                fprintf(out, "    LOAD  %s\n", i->arg2);
                char *op = i->op;
                if      (strcmp(op,"+")==0)  fprintf(out, "    ADD\n");
                else if (strcmp(op,"-")==0)  fprintf(out, "    SUB\n");
                else if (strcmp(op,"*")==0)  fprintf(out, "    MUL\n");
                else if (strcmp(op,"/")==0)  fprintf(out, "    DIV\n");
                else if (strcmp(op,"<")==0)  fprintf(out, "    CMP_LT\n");
                else if (strcmp(op,">")==0)  fprintf(out, "    CMP_GT\n");
                else if (strcmp(op,"==")==0) fprintf(out, "    CMP_EQ\n");
                else if (strcmp(op,"!=")==0) fprintf(out, "    CMP_NE\n");
                else if (strcmp(op,"&&")==0) fprintf(out, "    AND\n");
                else if (strcmp(op,"||")==0) fprintf(out, "    OR\n");
                fprintf(out, "    STORE %s\n", i->result);
                break;
            }

            case TAC_UNOP:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                if (strcmp(i->op,"-")==0) fprintf(out, "    NEG\n");
                else                      fprintf(out, "    NOT\n");
                fprintf(out, "    STORE %s\n", i->result);
                break;

            case TAC_LABEL:
                fprintf(out, "%s:\n", i->result);
                break;

            case TAC_GOTO:
                fprintf(out, "    JMP   %s\n", i->result);
                break;

            case TAC_IF_GOTO:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    JNZ   %s\n", i->result);
                break;

            case TAC_IFNOT_GOTO:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    JZ    %s\n", i->result);
                break;

            case TAC_PRINT:
                fprintf(out, "    LOAD  %s\n", i->arg1);
                fprintf(out, "    PRINT\n");
                break;

            default: break;
        }
    }
    fprintf(out, "    HALT\n");
}

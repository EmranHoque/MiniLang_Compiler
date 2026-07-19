#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "semantic.h"
#include "symbol_table.h"

static int error_count = 0;

static void sem_error(int line, const char *msg) {
    fprintf(stderr, "Semantic Error (line %d): %s\n", line, msg);
    error_count++;
}

/* Forward declaration */
static DataType check_expr(ASTNode *n);
static void     check_stmt(ASTNode *n);

/* ── expression type-checker ─────────────────────────────────────────── */
static DataType check_expr(ASTNode *n) {
    if (!n) return TYPE_UNKNOWN;

    switch (n->type) {

        case NODE_INT_LIT:
            n->data_type = TYPE_INT;
            return TYPE_INT;

        case NODE_BOOL_LIT:
            n->data_type = TYPE_BOOL;
            return TYPE_BOOL;

        case NODE_ID: {
            Symbol *sym = sym_lookup(n->sval);
            if (!sym) {
                char buf[256];
                snprintf(buf, sizeof(buf), "undeclared variable '%s'", n->sval);
                sem_error(n->line, buf);
                n->data_type = TYPE_UNKNOWN;
                return TYPE_UNKNOWN;
            }
            n->data_type = sym->dtype;
            if (sym->unique_name) {
                free(n->sval);
                n->sval = strdup(sym->unique_name);
            }
            return sym->dtype;
        }

        case NODE_UNOP: {
            DataType t = check_expr(n->left);
            if (strcmp(n->op, "-") == 0) {
                if (t != TYPE_INT && t != TYPE_UNKNOWN)
                    sem_error(n->line, "unary '-' requires int operand");
                n->data_type = TYPE_INT;
                return TYPE_INT;
            }
            if (strcmp(n->op, "!") == 0) {
                if (t != TYPE_BOOL && t != TYPE_UNKNOWN)
                    sem_error(n->line, "unary '!' requires bool operand");
                n->data_type = TYPE_BOOL;
                return TYPE_BOOL;
            }
            n->data_type = TYPE_UNKNOWN;
            return TYPE_UNKNOWN;
        }

        case NODE_BINOP: {
            DataType lt = check_expr(n->left);
            DataType rt = check_expr(n->right);
            char *op = n->op;

            /* arithmetic: +  -  *  / */
            if (strcmp(op,"+")==0 || strcmp(op,"-")==0 ||
                strcmp(op,"*")==0 || strcmp(op,"/")==0) {
                if ((lt != TYPE_INT && lt != TYPE_UNKNOWN) ||
                    (rt != TYPE_INT && rt != TYPE_UNKNOWN))
                    sem_error(n->line, "arithmetic operator requires int operands");
                n->data_type = TYPE_INT;
                return TYPE_INT;
            }
            /* relational: <  >  ==  != */
            if (strcmp(op,"<")==0 || strcmp(op,">")==0 ||
                strcmp(op,"==")==0|| strcmp(op,"!=")==0) {
                /* == and != allow same-type comparison; < > require int */
                if (strcmp(op,"<")==0 || strcmp(op,">")==0) {
                    if ((lt != TYPE_INT && lt != TYPE_UNKNOWN) ||
                        (rt != TYPE_INT && rt != TYPE_UNKNOWN))
                        sem_error(n->line, "relational '<'/'>' require int operands");
                } else {
                    if (lt != TYPE_UNKNOWN && rt != TYPE_UNKNOWN && lt != rt)
                        sem_error(n->line, "type mismatch in equality comparison");
                }
                n->data_type = TYPE_BOOL;
                return TYPE_BOOL;
            }
            /* logical: && || */
            if (strcmp(op,"&&")==0 || strcmp(op,"||")==0) {
                if ((lt != TYPE_BOOL && lt != TYPE_UNKNOWN) ||
                    (rt != TYPE_BOOL && rt != TYPE_UNKNOWN))
                    sem_error(n->line, "logical operator requires bool operands");
                n->data_type = TYPE_BOOL;
                return TYPE_BOOL;
            }
            n->data_type = TYPE_UNKNOWN;
            return TYPE_UNKNOWN;
        }

        default:
            return TYPE_UNKNOWN;
    }
}

/* ── statement checker ───────────────────────────────────────────────── */
static void check_stmt(ASTNode *n) {
    if (!n) return;

    switch (n->type) {

        case NODE_PROGRAM:
            sym_push_scope();
            check_stmt(n->left);
            sym_pop_scope();
            break;

        case NODE_BLOCK:
            sym_push_scope();
            check_stmt(n->left);
            sym_pop_scope();
            break;

        case NODE_DECL: {
            /* Declare the variable; optional initializer check */
            if (n->left) {
                DataType init_t = check_expr(n->left);
                if (init_t != TYPE_UNKNOWN && init_t != n->data_type) {
                    char buf[256];
                    snprintf(buf, sizeof(buf),
                             "type mismatch: cannot initialise '%s' (%s) with %s expression",
                             n->sval,
                             n->data_type == TYPE_INT ? "int" : "bool",
                             init_t == TYPE_INT ? "int" : "bool");
                    sem_error(n->line, buf);
                }
            }
            if (sym_declare(n->sval, n->data_type, n->line)) {
                Symbol *sym = sym_lookup_local(n->sval);
                if (sym && sym->unique_name) {
                    free(n->sval);
                    n->sval = strdup(sym->unique_name);
                }
            } else {
                error_count++;
            }
            break;
        }

        case NODE_ASSIGN: {
            Symbol *sym = sym_lookup(n->sval);
            if (!sym) {
                char buf[256];
                snprintf(buf, sizeof(buf), "assignment to undeclared variable '%s'", n->sval);
                sem_error(n->line, buf);
            } else {
                DataType et = check_expr(n->left);
                if (et != TYPE_UNKNOWN && sym->dtype != et) {
                    char buf[256];
                    snprintf(buf, sizeof(buf),
                             "type mismatch: cannot assign %s to '%s' (%s)",
                             et == TYPE_INT ? "int" : "bool",
                             n->sval,
                             sym->dtype == TYPE_INT ? "int" : "bool");
                    sem_error(n->line, buf);
                }
                /* annotate node for code-gen */
                n->data_type = sym ? sym->dtype : TYPE_UNKNOWN;
                if (sym->unique_name) {
                    free(n->sval);
                    n->sval = strdup(sym->unique_name);
                }
            }
            break;
        }

        case NODE_IF: {
            DataType ct = check_expr(n->left);
            if (ct != TYPE_BOOL && ct != TYPE_UNKNOWN)
                sem_error(n->line, "if condition must be bool");
            check_stmt(n->right);
            if (n->extra) check_stmt(n->extra);
            break;
        }

        case NODE_WHILE: {
            DataType ct = check_expr(n->left);
            if (ct != TYPE_BOOL && ct != TYPE_UNKNOWN)
                sem_error(n->line, "while condition must be bool");
            check_stmt(n->right);
            break;
        }

        case NODE_PRINT: {
            check_expr(n->left);  /* any type is printable */
            break;
        }

        default:
            /* walk sibling list */
            break;
    }

    /* process sibling statements */
    check_stmt(n->next);
}

/* ── public entry ────────────────────────────────────────────────────── */
int semantic_check(ASTNode *root) {
    error_count = 0;
    check_stmt(root);
    if (error_count > 0) {
        fprintf(stderr, "Semantic analysis: %d error(s) found.\n", error_count);
        return 0;
    }
    return 1;
}

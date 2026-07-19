#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

/* ── internal allocator ──────────────────────────────────────────────── */
static ASTNode *new_node(NodeType type, int line) {
    ASTNode *n = calloc(1, sizeof(ASTNode));
    if (!n) { fprintf(stderr, "Out of memory\n"); exit(1); }
    n->type      = type;
    n->data_type = TYPE_UNKNOWN;
    n->line      = line;
    return n;
}

/* ── constructors ────────────────────────────────────────────────────── */
ASTNode *ast_program(ASTNode *stmts) {
    ASTNode *n = new_node(NODE_PROGRAM, 0);
    n->left = stmts;
    return n;
}

ASTNode *ast_stmt_list(ASTNode *head, ASTNode *tail) {
    if (!head) return tail;
    /* append tail to end of head list */
    ASTNode *cur = head;
    while (cur->next) cur = cur->next;
    cur->next = tail;
    return head;
}

ASTNode *ast_decl(const char *name, DataType dtype, ASTNode *init, int line) {
    ASTNode *n = new_node(NODE_DECL, line);
    n->sval      = strdup(name);
    n->data_type = dtype;
    n->left      = init;   /* optional initializer */
    return n;
}

ASTNode *ast_assign(const char *name, ASTNode *expr, int line) {
    ASTNode *n = new_node(NODE_ASSIGN, line);
    n->sval = strdup(name);
    n->left = expr;
    return n;
}

ASTNode *ast_if(ASTNode *cond, ASTNode *then_b, ASTNode *else_b, int line) {
    ASTNode *n = new_node(NODE_IF, line);
    n->left  = cond;
    n->right = then_b;
    n->extra = else_b;
    return n;
}

ASTNode *ast_while(ASTNode *cond, ASTNode *body, int line) {
    ASTNode *n = new_node(NODE_WHILE, line);
    n->left  = cond;
    n->right = body;
    return n;
}

ASTNode *ast_print(ASTNode *expr, int line) {
    ASTNode *n = new_node(NODE_PRINT, line);
    n->left = expr;
    return n;
}

ASTNode *ast_block(ASTNode *stmts, int line) {
    ASTNode *n = new_node(NODE_BLOCK, line);
    n->left = stmts;
    return n;
}

ASTNode *ast_binop(const char *op, ASTNode *l, ASTNode *r, int line) {
    ASTNode *n = new_node(NODE_BINOP, line);
    strncpy(n->op, op, 3); n->op[3] = '\0';
    n->left  = l;
    n->right = r;
    return n;
}

ASTNode *ast_unop(const char *op, ASTNode *operand, int line) {
    ASTNode *n = new_node(NODE_UNOP, line);
    strncpy(n->op, op, 3); n->op[3] = '\0';
    n->left = operand;
    return n;
}

ASTNode *ast_id(const char *name, int line) {
    ASTNode *n = new_node(NODE_ID, line);
    n->sval = strdup(name);
    return n;
}

ASTNode *ast_int_lit(int val, int line) {
    ASTNode *n = new_node(NODE_INT_LIT, line);
    n->ival      = val;
    n->data_type = TYPE_INT;
    return n;
}

ASTNode *ast_bool_lit(int val, int line) {
    ASTNode *n = new_node(NODE_BOOL_LIT, line);
    n->ival      = val;
    n->data_type = TYPE_BOOL;
    return n;
}

/* ── free ────────────────────────────────────────────────────────────── */
void ast_free(ASTNode *n) {
    if (!n) return;
    ast_free(n->left);
    ast_free(n->right);
    ast_free(n->extra);
    ast_free(n->next);
    if (n->sval) free(n->sval);
    free(n);
}

/* ── debug printer ───────────────────────────────────────────────────── */
static const char *dtype_str(DataType t) {
    switch (t) {
        case TYPE_INT:  return "int";
        case TYPE_BOOL: return "bool";
        default:        return "?";
    }
}

void ast_print_tree(ASTNode *n, int depth) {
    if (!n) return;
    for (int i = 0; i < depth; i++) printf("  ");
    switch (n->type) {
        case NODE_PROGRAM:   printf("PROGRAM\n");                             break;
        case NODE_BLOCK:     printf("BLOCK\n");                               break;
        case NODE_DECL:      printf("DECL %s:%s\n", n->sval, dtype_str(n->data_type)); break;
        case NODE_ASSIGN:    printf("ASSIGN %s\n", n->sval);                  break;
        case NODE_IF:        printf("IF\n");                                  break;
        case NODE_WHILE:     printf("WHILE\n");                               break;
        case NODE_PRINT:     printf("PRINT\n");                               break;
        case NODE_BINOP:     printf("BINOP(%s)\n", n->op);                    break;
        case NODE_UNOP:      printf("UNOP(%s)\n", n->op);                     break;
        case NODE_ID:        printf("ID(%s)\n", n->sval);                     break;
        case NODE_INT_LIT:   printf("INT(%d)\n", n->ival);                    break;
        case NODE_BOOL_LIT:  printf("BOOL(%s)\n", n->ival ? "true":"false");  break;
        default:             printf("NODE(%d)\n", n->type);
    }
    ast_print_tree(n->left,  depth + 1);
    ast_print_tree(n->right, depth + 1);
    ast_print_tree(n->extra, depth + 1);
    ast_print_tree(n->next,  depth);     /* siblings at same level */
}

#ifndef AST_H
#define AST_H

/* ─────────────────────────────────────────────
   Node type enumeration for the AST
   ───────────────────────────────────────────── */
typedef enum {
    NODE_PROGRAM,
    NODE_STMT_LIST,
    NODE_DECL,          /* int/bool declaration          */
    NODE_ASSIGN,        /* x = expr                      */
    NODE_IF,            /* if (cond) then [else]          */
    NODE_WHILE,         /* while (cond) body              */
    NODE_PRINT,         /* print(expr)                   */
    NODE_BLOCK,         /* { stmt_list }                 */
    NODE_BINOP,         /* binary operation               */
    NODE_UNOP,          /* unary minus / not              */
    NODE_ID,            /* identifier                     */
    NODE_INT_LIT,       /* integer literal                */
    NODE_BOOL_LIT       /* true / false                  */
} NodeType;

/* Data type tags */
typedef enum {
    TYPE_INT,
    TYPE_BOOL,
    TYPE_UNKNOWN
} DataType;

/* ─────────────────────────────────────────────
   AST Node
   ───────────────────────────────────────────── */
typedef struct ASTNode {
    NodeType    type;
    DataType    data_type;   /* filled in by semantic pass  */
    int         line;        /* source line for errors      */

    /* Payload – one of the following is used */
    int         ival;        /* NODE_INT_LIT / NODE_BOOL_LIT */
    char       *sval;        /* NODE_ID / NODE_DECL (name)  */
    char        op[4];       /* NODE_BINOP / NODE_UNOP      */

    /* Children */
    struct ASTNode *left;
    struct ASTNode *right;
    struct ASTNode *extra;   /* else-branch or init in decl */
    struct ASTNode *next;    /* sibling in stmt list        */
} ASTNode;

/* ─────────────────────────────────────────────
   Constructor helpers
   ───────────────────────────────────────────── */
ASTNode *ast_program   (ASTNode *stmts);
ASTNode *ast_stmt_list (ASTNode *head, ASTNode *tail);
ASTNode *ast_decl      (const char *name, DataType dtype, ASTNode *init, int line);
ASTNode *ast_assign    (const char *name, ASTNode *expr, int line);
ASTNode *ast_if        (ASTNode *cond, ASTNode *then_b, ASTNode *else_b, int line);
ASTNode *ast_while     (ASTNode *cond, ASTNode *body, int line);
ASTNode *ast_print     (ASTNode *expr, int line);
ASTNode *ast_block     (ASTNode *stmts, int line);
ASTNode *ast_binop     (const char *op, ASTNode *l, ASTNode *r, int line);
ASTNode *ast_unop      (const char *op, ASTNode *operand, int line);
ASTNode *ast_id        (const char *name, int line);
ASTNode *ast_int_lit   (int val, int line);
ASTNode *ast_bool_lit  (int val, int line);

void     ast_free      (ASTNode *node);
void     ast_print_tree(ASTNode *node, int depth);

#endif /* AST_H */

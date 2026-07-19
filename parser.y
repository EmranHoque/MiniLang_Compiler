%{
/* ─────────────────────────────────────────────────────────────────────
   MiniLang Parser  –  produces an AST
   ───────────────────────────────────────────────────────────────────── */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"

extern int  yylex(void);
extern int  yylineno;
void yyerror(const char *msg);

/* Root of the AST – filled in by the start rule */
ASTNode *parse_root = NULL;
%}

/* ── value types ──────────────────────────────────────────────────────── */
%union {
    int      ival;
    char    *sval;
    ASTNode *node;
    int      dtype;   /* DataType */
}

/* ── tokens ───────────────────────────────────────────────────────────── */
%token TOK_INT TOK_BOOL TOK_IF TOK_ELSE TOK_WHILE TOK_PRINT
%token <sval> TOK_ID
%token <ival> TOK_INT_LIT TOK_BOOL_LIT
%token TOK_PLUS TOK_MINUS TOK_STAR TOK_SLASH
%token TOK_LT TOK_GT TOK_EQ TOK_NEQ
%token TOK_AND TOK_OR TOK_NOT
%token TOK_ASSIGN TOK_SEMI TOK_COMMA
%token TOK_LPAREN TOK_RPAREN TOK_LBRACE TOK_RBRACE

/* ── types for non-terminals ─────────────────────────────────────────── */
%type <node>  program stmt_list stmt block
%type <node>  decl_stmt assign_stmt if_stmt while_stmt print_stmt
%type <node>  expr
%type <dtype> type_spec

/* ── precedence (lowest → highest) ──────────────────────────────────── */
%right TOK_ASSIGN
%left  TOK_OR
%left  TOK_AND
%left  TOK_EQ TOK_NEQ
%left  TOK_LT TOK_GT
%left  TOK_PLUS TOK_MINUS
%left  TOK_STAR TOK_SLASH
%right TOK_NOT UMINUS

%nonassoc LOWER_THAN_ELSE
%nonassoc TOK_ELSE

%start program

%%

/* ── program ─────────────────────────────────────────────────────────── */
program
    : stmt_list
        { parse_root = ast_program($1); }
    ;

stmt_list
    : /* empty */
        { $$ = NULL; }
    | stmt_list stmt
        { $$ = ast_stmt_list($1, $2); }
    ;

/* ── statements ──────────────────────────────────────────────────────── */
stmt
    : decl_stmt   { $$ = $1; }
    | assign_stmt { $$ = $1; }
    | if_stmt     { $$ = $1; }
    | while_stmt  { $$ = $1; }
    | print_stmt  { $$ = $1; }
    | block       { $$ = $1; }
    ;

block
    : TOK_LBRACE stmt_list TOK_RBRACE
        { $$ = ast_block($2, yylineno); }
    ;

decl_stmt
    : type_spec TOK_ID TOK_SEMI
        { $$ = ast_decl($2, $1, NULL, yylineno); free($2); }
    | type_spec TOK_ID TOK_ASSIGN expr TOK_SEMI
        { $$ = ast_decl($2, $1, $4, yylineno); free($2); }
    ;

assign_stmt
    : TOK_ID TOK_ASSIGN expr TOK_SEMI
        { $$ = ast_assign($1, $3, yylineno); free($1); }
    ;

if_stmt
    : TOK_IF TOK_LPAREN expr TOK_RPAREN stmt %prec LOWER_THAN_ELSE
        { $$ = ast_if($3, $5, NULL, yylineno); }
    | TOK_IF TOK_LPAREN expr TOK_RPAREN stmt TOK_ELSE stmt
        { $$ = ast_if($3, $5, $7, yylineno); }
    ;

while_stmt
    : TOK_WHILE TOK_LPAREN expr TOK_RPAREN stmt
        { $$ = ast_while($3, $5, yylineno); }
    ;

print_stmt
    : TOK_PRINT TOK_LPAREN expr TOK_RPAREN TOK_SEMI
        { $$ = ast_print($3, yylineno); }
    ;

/* ── type specifiers ─────────────────────────────────────────────────── */
type_spec
    : TOK_INT  { $$ = TYPE_INT;  }
    | TOK_BOOL { $$ = TYPE_BOOL; }
    ;

/* ── expressions ─────────────────────────────────────────────────────── */
expr
    : expr TOK_PLUS  expr  { $$ = ast_binop("+",  $1, $3, yylineno); }
    | expr TOK_MINUS expr  { $$ = ast_binop("-",  $1, $3, yylineno); }
    | expr TOK_STAR  expr  { $$ = ast_binop("*",  $1, $3, yylineno); }
    | expr TOK_SLASH expr  { $$ = ast_binop("/",  $1, $3, yylineno); }
    | expr TOK_LT    expr  { $$ = ast_binop("<",  $1, $3, yylineno); }
    | expr TOK_GT    expr  { $$ = ast_binop(">",  $1, $3, yylineno); }
    | expr TOK_EQ    expr  { $$ = ast_binop("==", $1, $3, yylineno); }
    | expr TOK_NEQ   expr  { $$ = ast_binop("!=", $1, $3, yylineno); }
    | expr TOK_AND   expr  { $$ = ast_binop("&&", $1, $3, yylineno); }
    | expr TOK_OR    expr  { $$ = ast_binop("||", $1, $3, yylineno); }
    | TOK_NOT expr         { $$ = ast_unop("!",  $2,     yylineno); }
    | TOK_MINUS expr %prec UMINUS
                           { $$ = ast_unop("-",  $2,     yylineno); }
    | TOK_LPAREN expr TOK_RPAREN { $$ = $2; }
    | TOK_ID               { $$ = ast_id($1, yylineno); free($1); }
    | TOK_INT_LIT          { $$ = ast_int_lit($1, yylineno); }
    | TOK_BOOL_LIT         { $$ = ast_bool_lit($1, yylineno); }
    ;

%%

void yyerror(const char *msg) {
    fprintf(stderr, "Syntax Error (line %d): %s\n", yylineno, msg);
}

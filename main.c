#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "semantic.h"
#include "codegen.h"

/* Bison/Flex externals */
extern FILE *yyin;
extern int   yyparse(void);
extern ASTNode *parse_root;
extern int lex_error_count;

static void usage(const char *prog) {
    fprintf(stderr, "Usage: %s <source.ml>\n", prog);
    exit(1);
}

int main(int argc, char **argv) {
    if (argc < 2) usage(argv[0]);

    /* ── Open source file ────────────────────────────────────────────── */
    FILE *src = fopen(argv[1], "r");
    if (!src) {
        fprintf(stderr, "Error: cannot open '%s'\n", argv[1]);
        return 1;
    }
    yyin = src;

    printf("=== MiniLang Compiler ===\n");
    printf("[1] Lexical + Syntactic Analysis...\n");

    /* ── Parse (lexer + parser) ──────────────────────────────────────── */
    int parse_ok = (yyparse() == 0);
    fclose(src);

    if (lex_error_count > 0) {
        fprintf(stderr, "Compilation aborted due to %d lexical error(s).\n", lex_error_count);
        return 1;
    }

    if (!parse_ok || !parse_root) {
        fprintf(stderr, "Compilation aborted due to parse errors.\n");
        return 1;
    }
    printf("    Parse successful.\n");

    /* ── Print AST (to stderr so it doesn't pollute output files) ─────── */
    fprintf(stderr, "\n--- Abstract Syntax Tree ---\n");
    ast_print_tree(parse_root, 0);
    fprintf(stderr, "----------------------------\n\n");

    /* ── Semantic Analysis ───────────────────────────────────────────── */
    printf("[2] Semantic Analysis...\n");
    if (!semantic_check(parse_root)) {
        fprintf(stderr, "Compilation aborted due to semantic errors.\n");
        ast_free(parse_root);
        return 1;
    }
    printf("    Semantic analysis passed.\n");

    /* ── TAC Generation ──────────────────────────────────────────────── */
    printf("[3] Intermediate Code Generation (TAC)...\n");
    TACList *tac = codegen(parse_root);

    /* write raw TAC */
    FILE *tac_out = fopen("output.tac", "w");
    if (!tac_out) { perror("output.tac"); return 1; }

    fprintf(tac_out, "; ===== MiniLang Three-Address Code =====\n");
    fprintf(tac_out, "; Source: %s\n\n", argv[1]);
    fprintf(tac_out, "; ----- Unoptimised TAC -----\n");
    tac_emit_list(tac, tac_out);

    printf("    TAC written.\n");

    /* ── Optimisation ────────────────────────────────────────────────── */
    printf("[4] Optimisation...\n");
    optimize(tac);

    fprintf(tac_out, "\n; ----- Optimised TAC -----\n");
    tac_emit_list(tac, tac_out);
    printf("    Optimisation done.\n");

    /* ── Target Code ─────────────────────────────────────────────────── */
    printf("[5] Target Code Generation...\n");
    target_gen(tac, tac_out);
    printf("    Target code written.\n");

    fclose(tac_out);
    printf("\n==> Output written to 'output.tac'\n");

    /* ── Clean up ────────────────────────────────────────────────────── */
    ast_free(parse_root);
    return 0;
}

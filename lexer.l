%{
/* ─────────────────────────────────────────────────────────────────────
   MiniLang Lexer
   ───────────────────────────────────────────────────────────────────── */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "parser.tab.h"

int lex_error_count = 0;

void lex_error(const char *ch) {
    fprintf(stderr, "Lexical Error (line %d): unexpected character '%s'\n",
            yylineno, ch);
    lex_error_count++;
}
%}

%option noyywrap
%option yylineno

DIGIT       [0-9]
LETTER      [a-zA-Z_]
ID          {LETTER}({LETTER}|{DIGIT})*
INT_LIT     {DIGIT}+
WS          [ \t\r]+

%%

"int"       { return TOK_INT;   }
"bool"      { return TOK_BOOL;  }
"if"        { return TOK_IF;    }
"else"      { return TOK_ELSE;  }
"while"     { return TOK_WHILE; }
"print"     { return TOK_PRINT; }
"true"      { yylval.ival = 1; return TOK_BOOL_LIT; }
"false"     { yylval.ival = 0; return TOK_BOOL_LIT; }

{INT_LIT}   { yylval.ival = atoi(yytext); return TOK_INT_LIT; }

{ID}        { yylval.sval = strdup(yytext); return TOK_ID; }

"=="        { return TOK_EQ;  }
"!="        { return TOK_NEQ; }
"<"         { return TOK_LT;  }
">"         { return TOK_GT;  }
"&&"        { return TOK_AND; }
"||"        { return TOK_OR;  }
"!"         { return TOK_NOT; }
"+"         { return TOK_PLUS;   }
"-"         { return TOK_MINUS;  }
"*"         { return TOK_STAR;   }
"/"         { return TOK_SLASH;  }
"="         { return TOK_ASSIGN; }
";"         { return TOK_SEMI;   }
","         { return TOK_COMMA;  }
"("         { return TOK_LPAREN; }
")"         { return TOK_RPAREN; }
"{"         { return TOK_LBRACE; }
"}"         { return TOK_RBRACE; }

"//"[^\n]*  { /* single-line comment – ignore */ }
"/*"        {
                /* multi-line comment */
                int c, prev = 0;
                while ((c = input()) != EOF) {
                    if (prev == '*' && c == '/') break;
                    if (c == '\n') yylineno++;
                    prev = c;
                }
            }

\n          { /* yylineno already incremented by %option yylineno */ }
{WS}        { /* ignore whitespace */ }

.           { lex_error(yytext); }

%%

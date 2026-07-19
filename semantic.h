#ifndef SEMANTIC_H
#define SEMANTIC_H

#include "ast.h"

/* Returns 0 if any semantic error was found, 1 otherwise */
int semantic_check(ASTNode *root);

#endif

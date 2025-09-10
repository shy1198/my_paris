#ifndef SEMANTIC_H
#define SEMANTIC_H


#include "table_symbol.h"
#include "error.h"
#include "types.h"

// Semantic check result macros
#define SEM_OK   1
#define SEM_FAIL 0




int checkSem(Table* globals, FunctionCollection* funcs, Node* root);

#endif // SEMANTIC_H

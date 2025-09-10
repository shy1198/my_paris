#ifndef GENERATE_H
#define GENERATE_H

#include "tree.h"
#include "table_symbol.h"


void generateNasm(char* output, const Table* symbols, const FunctionCollection* functions, const Node* node);

#endif


#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#include "semantic.h"


// Sort symbol table entries alphabetically 
static void sortSymTbl(Table* tbl);

// Sort all function local symbol tables 
static void sortFuncCol(FunctionCollection* funcs);

// Apply sorting to global and local symbols 
static void sortAllTables(Table* globalTbl, FunctionCollection* funcs);

// Validate main() function signature 
static int validateMainFunc(const FunctionCollection* funcs);

// Check unused identifiers in a table 
static void warnUnusedInTbl(const Table* tbl, const char* ctx);

// Check all unused symbols in program 
static void warnUnusedSymbols(const Table* globals, const FunctionCollection* funcs);

// Validate type correctness in assignment 
static int checkAssignTypes(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Check return type consistency 
static int validateReturnType(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Check function call argument match 
static int checkFuncArgs(const Table* globals, const FunctionCollection* funcs, const Function* func, const Function* callee, Node* node);

// Verify identifier usage correctness (variable) 
static int verifyEntryUse(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node, const Entry* entry);

// Verify identifier usage correctness (function) 
static int verifyFuncUse(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node, const Function* callee);

// Identify type of identifier (var or function) 
static int resolveIdentType(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Validate arithmetic expression types 
static int validateArithmExpr(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Validate condition expression types 
static int validateCondExpr(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Recursive type checking on tree node 
static int validateNodeTree(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Recursively check sequence of instructions 
static int validateInstrSeq(const Table* globals, const FunctionCollection* funcs, const Function* func, Node* node);

// Perform full type validation across program 
static int validateAllTypes(const Table* globals, const FunctionCollection* funcs, Node* root);

// --- Entry point for semantic checking ---
int checkSem(Table* globals, FunctionCollection* funcs, Node* root) {
    sortAllTables(globals, funcs);
    if (!validateMainFunc(funcs)) return SEM_FAIL;
    warnUnusedSymbols(globals, funcs);
    return validateAllTypes(globals, funcs, root);
}

static void sortSymTbl(Table* tbl) {
    qsort(tbl->array, tbl->cur_len, sizeof(Entry), entry_cmp);
    tbl->sorted = true;
}

static void warnUnusedInTbl(const Table* tbl, const char* ctx) {
    for (int i = 0; i < tbl->cur_len; ++i) {
        const Entry e = tbl->array[i];
        if (!e.is_used) {
            if (ctx)
                report_unused_in_function(ctx, e.name, e.decl_line, e.decl_col);
            else
                report_unused(e.name, e.decl_line, e.decl_col);
        }
    }
}

static int validateMainFunc(const FunctionCollection* funcs) {
    Function* mainFunc = lookup_function_by_name(funcs, "main");
    if (!mainFunc) {
        log_message(LEVEL_ERROR, "missing main function");
        return SEM_FAIL;
    }
    if (mainFunc->r_type != INT_T) {
        report_return_mismatch(LEVEL_ERROR, "main", mainFunc->r_type, INT_T,
                          mainFunc->decl_line, mainFunc->decl_col);
        return SEM_FAIL;
    }
    if (mainFunc->parameters.cur_len > 0) {
        log_message(LEVEL_ERROR, "main must not have parameters");
        return SEM_FAIL;
    }
    return SEM_OK;
}

static int validateCondExpr(const Table* globals, const FunctionCollection* funcs,
                            const Function* func, Node* node) {
    if (!validateNodeTree(globals, funcs, func, FIRSTCHILD(node))) return SEM_FAIL;
    int condType = FIRSTCHILD(node)->type;
    if (condType != INT_T && condType != CHAR_T ) {
        report_invalid_condition_type(condType, node->lineno, node->colno);
        return SEM_FAIL;
    }
    if (!validateInstrSeq(globals, funcs, func, SECONDCHILD(node))) return SEM_FAIL;
    if (node->label == If && !validateInstrSeq(globals, funcs, func, THIRDCHILD(node))) return SEM_FAIL;
    return SEM_OK;
}

static void warnUnusedSymbols(const Table* globals, const FunctionCollection* funcs) {
    warnUnusedInTbl(globals, NULL);
    for (int i = 0; i < funcs->cur_len; ++i) {
        Function f = funcs->funcs[i];
        warnUnusedInTbl(&f.parameters, f.name);
        warnUnusedInTbl(&f.locals, f.name);
    }
}

static int verifyFuncUse(const Table* globals, const FunctionCollection* funcs,
                         const Function* func, Node* node, const Function* callee) {
    if (!FIRSTCHILD(node)) {
        report_symbol_usage_mismatch(callee->name, FUNCTION_T, ARRAY_T, node->lineno, node->colno);
        return SEM_FAIL;
    }
    if (FIRSTCHILD(node)->label == NoParametres) {
        if (callee->parameters.cur_len > 0) {
            report_wrong_function_call(callee->name, node->lineno, node->colno);
            return SEM_FAIL;
        }
    } else if (FIRSTCHILD(node)->label == ListExp) {
        if (!checkFuncArgs(globals, funcs, func, callee, FIRSTCHILD(FIRSTCHILD(node))))
            return SEM_FAIL;
    } else {
        report_symbol_usage_mismatch(callee->name, FUNCTION_T, ARRAY_T, node->lineno, node->colno);
        return SEM_FAIL;
    }
    node->type = callee->r_type;
    return SEM_OK;
}

static void sortFuncCol(FunctionCollection* funcs) {
    qsort(funcs->funcs, funcs->cur_len, sizeof(Function), function_cmp);
    funcs->sorted = true;
}

static int validateInstrSeq(const Table* globals, const FunctionCollection* funcs,
                            const Function* func, Node* node) {
    while (node) {
        if (!validateNodeTree(globals, funcs, func, node)) return SEM_FAIL;
        node = node->nextSibling;
    }
    return SEM_OK;
}

static int checkFuncArgs(const Table* globals, const FunctionCollection* funcs,
                         const Function* func, const Function* callee, Node* node) {
    Node* argNode = node;
    for (int i = 0; argNode && i < callee->parameters.cur_len; ++i) {
        if (!validateNodeTree(globals, funcs, func, argNode)) return SEM_FAIL;
        int expected = callee->parameters.array[i].type;
        int given = argNode->type;
        if (checkIsArray(expected) || checkIsArray(given)) {
            if (!(checkIsArray(expected) && checkIsArray(given)) ||
                (checkIsInt(given) && checkIsChar(expected)) ||
                (checkIsChar(given) && checkIsInt(expected))) {
                report_invalid_parameter_type(LEVEL_ERROR, callee->name,
                                       callee->parameters.array[i].name,
                                       expected, given,
                                       argNode->lineno, argNode->colno);
                return SEM_FAIL;
            }
        } else if (expected != given) {
            if (expected == INT_T && given == CHAR_T ) {
                argNode = argNode->nextSibling;
                continue;
            }
            ErrorLevel errType = (expected == CHAR_T  && given == INT_T) ? LEVEL_WARNING : LEVEL_ERROR;
            report_invalid_parameter_type(errType, callee->name,
                                   callee->parameters.array[i].name,
                                   expected, given,
                                   argNode->lineno, argNode->colno);
            return errType == LEVEL_WARNING ? SEM_OK : SEM_FAIL;
        }
        argNode = argNode->nextSibling;
    }
    if (argNode || callee->parameters.cur_len != 0) {
        report_wrong_function_call(callee->name, node->lineno, node->colno);
        return SEM_FAIL;
    }
    return SEM_OK;
}

static int checkAssignTypes(const Table* globals, const FunctionCollection* funcs,
                            const Function* func, Node* node) {
    if (!validateNodeTree(globals, funcs, func, FIRSTCHILD(node))) return SEM_FAIL;
    if (!validateNodeTree(globals, funcs, func, SECONDCHILD(node))) return SEM_FAIL;
    int lhs = FIRSTCHILD(node)->type;
    int rhs = SECONDCHILD(node)->type;
    if (lhs == CHAR_T  && rhs == INT_T) {
        report_assignment_mismatch(LEVEL_WARNING, FIRSTCHILD(node)->val.ident, lhs, rhs,
                          node->lineno, node->colno);
        return SEM_OK;
    }
    if (lhs != rhs || (checkIsArray(lhs) && checkIsArray(rhs))) {
        if ((lhs != INT_T && rhs != CHAR_T ) || checkIsArray(lhs) || checkIsArray(rhs) || rhs == VOID_T) {
            report_assignment_mismatch(LEVEL_ERROR, FIRSTCHILD(node)->val.ident, lhs, rhs,
                              node->lineno, node->colno);
            return SEM_FAIL;
        }
    }
    return SEM_OK;
}

static int resolveIdentType(const Table* globals, const FunctionCollection* funcs,
                            const Function* func, Node* node) {
    Entry* e = lookup_entry_in_scope(globals, func, node->val.ident);
    if (e) return verifyEntryUse(globals, funcs, func, node, e);
    Function* f = lookup_function_by_name(funcs, node->val.ident);
    if (!f) {
        report_unknown_identifier(LEVEL_ERROR, node->val.ident, node->lineno, node->colno);
        return SEM_FAIL;
    }
    return verifyFuncUse(globals, funcs, func, node, f);
}

static int verifyEntryUse(const Table* globals, const FunctionCollection* funcs,
                          const Function* func, Node* node, const Entry* entry) {
    if (FIRSTCHILD(node)) {
        if (FIRSTCHILD(node)->label == NoParametres || FIRSTCHILD(node)->label == ListExp) {
            report_symbol_usage_mismatch(entry->name, entry->type, FUNCTION_T, node->lineno, node->colno);
            return SEM_FAIL;
        }
        if (checkIsArray(entry->type)) {
            if (!validateNodeTree(globals, funcs, func, FIRSTCHILD(node))) return SEM_FAIL;
            int idxType = FIRSTCHILD(node)->type;
            if (idxType != INT_T && idxType != CHAR_T ) {
                report_invalid_array_access(entry->name, idxType, node->lineno, node->colno);
                return SEM_FAIL;
            }
            node->type = checkIsChar(entry->type) ? CHAR_T  : INT_T;
            return SEM_OK;
        } else {
            report_symbol_usage_mismatch(entry->name, entry->type, ARRAY_T, node->lineno, node->colno);
            return SEM_FAIL;
        }
    }
    node->type = entry->type;
    return SEM_OK;
}

static int validateReturnType(const Table* globals, const FunctionCollection* funcs,
                              const Function* func, Node* node) {
    int exprType = VOID_T;
    if (FIRSTCHILD(node)) {
        if (func->r_type == VOID_T) {
            log_message_with_location(LEVEL_ERROR, "cannot return a value from void function", node->lineno, node->colno);
            return SEM_FAIL;
        }
        if (!validateNodeTree(globals, funcs, func, FIRSTCHILD(node))) return SEM_FAIL;
        exprType = FIRSTCHILD(node)->type;
    }
    if (func->r_type != exprType) {
        if (func->r_type == CHAR_T  && exprType == INT_T) {
            report_return_mismatch(LEVEL_WARNING, func->name, exprType, func->r_type,
                              node->lineno, node->colno);
            return SEM_OK;
        } else if (!(func->r_type == INT_T && exprType == CHAR_T )) {
            report_return_mismatch(LEVEL_ERROR, func->name, exprType, func->r_type,
                              node->lineno, node->colno);
            return SEM_FAIL;
        }
    }
    return SEM_OK;
}

static int validateArithmExpr(const Table* globals, const FunctionCollection* funcs,
                              const Function* func, Node* node) {
    if (!validateNodeTree(globals, funcs, func, FIRSTCHILD(node))) return SEM_FAIL;
    if (!validateNodeTree(globals, funcs, func, SECONDCHILD(node))) return SEM_FAIL;
    int ltype = FIRSTCHILD(node)->type;
    if (node->label == AddSub && !SECONDCHILD(node)) {
        if (ltype != INT_T && ltype != CHAR_T ) {
            report_invalid_operation(node->val.ident, ltype, node->lineno, node->colno);
            return SEM_FAIL;
        }
        node->type = ltype;
        return SEM_OK;
    }
    if (node->label == Negation) {
        if (ltype != INT_T && ltype != CHAR_T ) {
            report_invalid_operation(node->val.ident, ltype, node->lineno, node->colno);
            return SEM_FAIL;
        }
        node->type = ltype;
        return SEM_OK;
    }
    int rtype = SECONDCHILD(node)->type;
    if ((ltype != INT_T && ltype != CHAR_T ) || (rtype != INT_T && rtype != CHAR_T )) {
        report_invalid_operation(node->val.ident, ltype, node->lineno, node->colno);
        return SEM_FAIL;
    }
    node->type = INT_T;
    return SEM_OK;
}

static void sortAllTables(Table* globalTbl, FunctionCollection* funcs) {
    sortSymTbl(globalTbl);
    sortFuncCol(funcs);
    for (int i = 0; i < funcs->cur_len; ++i) {
        sortSymTbl(&funcs->funcs[i].locals);
    }
}

static int validateAllTypes(const Table* globals, const FunctionCollection* funcs, Node* root) {
    Node* funcDeclNode = FIRSTCHILD(SECONDCHILD(root));
    while (funcDeclNode) {
        Node* identNode = SECONDCHILD(FIRSTCHILD(funcDeclNode));
        Function* f = lookup_function_by_name(funcs, identNode->val.ident);
        if (!f) {
            report_unknown_identifier(LEVEL_ERROR, identNode->val.ident, identNode->lineno, identNode->colno);
            return SEM_FAIL;
        }
        Node* instrNode = FIRSTCHILD(SECONDCHILD(SECONDCHILD(funcDeclNode)));
        if (!validateInstrSeq(globals, funcs, f, instrNode)) return SEM_FAIL;
        funcDeclNode = funcDeclNode->nextSibling;
    }
    return SEM_OK;
}

static int validateNodeTree(const Table* globals, const FunctionCollection* funcs,
                            const Function* func, Node* node) {
    if (!node) return SEM_OK;
    switch (node->label) {
        case SuiteInstr: return validateInstrSeq(globals, funcs, func, FIRSTCHILD(node));
        case Assignation: return checkAssignTypes(globals, funcs, func, node);
        case Character: node->type = setTypeFlag(node->type, CHAR_T ); return SEM_OK;
        case Num: node->type = setTypeFlag(node->type, INT_T); return SEM_OK;
        case Ident: return resolveIdentType(globals, funcs, func, node);
        case Return: return validateReturnType(globals, funcs, func, node);
        case Eq: case Order: case Or: case And:
        case Negation: case DivStar: case AddSub: return validateArithmExpr(globals, funcs, func, node);
        case If: case While: return validateCondExpr(globals, funcs, func, node);
        case Else: return validateInstrSeq(globals, funcs, func, FIRSTCHILD(node));
        default: return SEM_OK;
    }
}
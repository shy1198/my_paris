//
// Created by xuanshuo liu on 29/04/2025.
//
#include <stdlib.h>
#include <stdio.h>
#include "types.h"
#include "table_symbol.h"
#include "error.h"
#include <string.h>

#define CALL_OFFSET 16
#define N_REG_PARAM 6
#define SEM_ERR  0
#define SEM_GOOD 1

static int compute_size(int type, Node* node);

static int init_entry(Entry* entry, int type, Node* node);

static int expand_symbol_table(Table* tbl);

static int insert_entry(Table* table, Entry entry, int new_address);

static void set_function_return_type(Function* func, Node* type_node);

static int build_param_list(Table* tbl, Node* param_node);

static int init_function(Function* fun, Node* node, Table* globals);

static int expand_function_list(FunctionCollection* fc);

static int register_function_def(FunctionCollection* fc, Function f);

static int process_variable_declarations(Table* table, FunctionCollection* coll, int type,
                    Node* node, Table* parameters);

static int get_type(char ident[64]);

static int handle_variable_blocks(Table* scope, FunctionCollection* funcs,
    Node* decl_node, Table* param_ctx);

static int init_builtin_function_struct(Function* fun, builtin spe);

static int load_builtin_function_set(FunctionCollection* coll);


int entry_cmp(const void* a, const void* b) {
    if (!a || !b) return 0;
    return strcmp(((Entry*)a)->name, ((Entry*)b)->name);
}

int function_cmp(const void* a, const void* b) {
    if (!a || !b) return 0;
    const Function* f1 = (const Function*)a;
    const Function* f2 = (const Function*)b;
    return strcmp(f1->name, f2->name);
}

int ident_entry_cmp(const void* ident_ptr, const void* entry_ptr) {
    if (!ident_ptr || !entry_ptr) return 0;
    const char* ident = (const char*)ident_ptr;
    const Entry* entry = (const Entry*)entry_ptr;
    return strcmp(ident, entry->name);
}

int ident_function_cmp(const void* ident_ptr, const void* func_ptr) {
    if (!ident_ptr || !func_ptr) return 0;
    const char* ident = (const char*)ident_ptr;
    const Function* func = (const Function*)func_ptr;
    return strcmp(ident, func->name);
}

static int compute_size(int type, Node* node) {
    if (!node) return 0;  // 安全防御：空节点返回 0
    const int base_type_size = 8;
    int element_count = 1;  // 默认一个元素

    // 如果是数组并且子节点表示长度存在，则提取长度
    if (checkIsArray(node->type)) {
        Node* size_node = FIRSTCHILD(node);
        if (size_node) {
            element_count = size_node->val.num;
        }
    }

    return base_type_size * element_count;
}

static int init_entry(Entry* entry, int type, Node* node) {
    if (!entry || !node) return SEM_ERR;

    entry->decl_line = node->lineno;
    entry->decl_col = node->colno;
    entry->is_used = false;
    entry->type = setTypeFlag(type, node->type);

    strncpy(entry->name, node->val.ident, sizeof(entry->name) - 1);
    entry->name[sizeof(entry->name) - 1] = '\0';

    entry->size = compute_size(type, node);
    if (!entry->size) {
        report_invalid_array_declaration(entry->name, node->lineno, node->colno);
        return SEM_ERR;
    }

    entry->address = -1;  // To be set during table insertion
    return SEM_GOOD;
}

static int expand_symbol_table(Table* tbl) {
    if (!tbl) return SEM_ERR;

    size_t new_capacity = tbl->max_len + DEFAULT_LENGTH;

    Entry* resized = realloc(tbl->array, sizeof(Entry) * new_capacity);
    if (!resized) {
        report_memory_failure();
        return SEM_ERR;
    }

    tbl->array = resized;
    tbl->max_len = new_capacity;
    return SEM_GOOD;
}

static int insert_entry(Table* tbl, Entry ent, int addr) {
    if (!tbl) return SEM_ERR;

    // 检查是否已声明
    int existing_index = get_symbol_index_by_name(tbl, ent.name);
    if (existing_index != -1) {
        report_redeclaration(ent.name, ent.decl_line, ent.decl_col,
                             tbl->array[existing_index].decl_col);
        return SEM_ERR;
    }

    // 表满则扩容
    if (tbl->cur_len >= tbl->max_len) {
        if (expand_symbol_table(tbl) != SEM_GOOD) return SEM_ERR;
    }

    // 设置地址
    ent.address = addr;

    // 插入 entry
    tbl->array[tbl->cur_len] = ent;
    tbl->cur_len++;
    tbl->total_bytes += ent.size;

    return SEM_GOOD;
}

static void set_function_return_type(Function* func, Node* type_node) {
    const char* typename = type_node->val.ident;

    if (strcmp(typename, "int") == 0) {
        func->r_type = INT_T;
    } else if (strcmp(typename, "char") == 0) {
        func->r_type = CHAR_T;
    } else {
        func->r_type = VOID_T;
    }
}

static int build_param_list(Table* tbl, Node* param_node) {
    if (param_node == NULL) return SEM_GOOD;

    Entry param;
    int addr = 0;
    int param_type = get_type(param_node->val.ident);

    if (init_entry(&param, param_type, FIRSTCHILD(param_node)) != SEM_GOOD) {
        return SEM_ERR;
    }

    if (tbl->cur_len < N_REG_PARAM) {
        addr = tbl->total_bytes + param.size;
        tbl->offset += param.size;
    } else {
        if (tbl->cur_len == N_REG_PARAM) {
            addr = CALL_OFFSET;
        } else {
            Entry* prev = &tbl->array[tbl->cur_len - 1];
            addr = prev->address + param.size;
        }
    }

    if (insert_entry(tbl, param, addr) != SEM_GOOD) {
        return SEM_ERR;
    }

    return build_param_list(tbl, param_node->nextSibling);
}

static int init_function(Function* fun, Node* node, Table* globals) {
    fun->is_used = false;                             // set function as unsused
    fun->decl_line = node->lineno;                    // set declaration line
    fun->decl_col = node->colno;                      // set declaration column
    set_function_return_type(fun, node);                          // set return type
    strcpy(fun->name, node->nextSibling->val.ident);  // set name

    int index;
    // check if a function or a global variable with the same name is already 
    // declared
    if ((index = get_symbol_index_by_name(globals, fun->name)) != -1) {
        // trigger a semantic error
        report_redeclaration(fun->name, fun->decl_line, fun->decl_col,
                               globals->array[index].decl_line);
        return SEM_ERR;
    }

    // create table to store parameter entries
    if (!init_table(&fun->parameters)) {
        // memory error while creating the parameters table
        return SEM_ERR;
    }
    if (node->nextSibling->nextSibling->label == ListTypVar) {
        // insert parameter entries
        if (!build_param_list(&fun->parameters,
                             node->nextSibling->nextSibling->firstChild)) {
            free(&fun->parameters);
            return SEM_ERR;
        }
    }

    // create table to store local entries
    if (!init_table(&fun->locals)) {
        free(fun->parameters.array);
        return SEM_ERR;
    }

    // add an offset of 8 to prevent going on the wrong stack address
    fun->locals.total_bytes = 8;
    return SEM_GOOD;
}

static int expand_function_list(FunctionCollection* fc) {
    if (!fc) return SEM_ERR;

    int new_capacity = fc->max_len + DEFAULT_LENGTH;

    Function* resized = realloc(fc->funcs, new_capacity * sizeof(Function));
    if (!resized) {
        report_memory_failure();
        return SEM_ERR;
    }

    fc->funcs = resized;
    fc->max_len = new_capacity;
    return SEM_GOOD;
}

static int register_function_def(FunctionCollection* fc, Function f) {
    if (fc == NULL) return SEM_ERR;

    // 查重：若存在重定义，立即报错
    int idx = find_function_index_by_name(fc, f.name);
    if (idx >= 0) {
        int prev_line = fc->funcs[idx].decl_line;
        report_redeclaration(f.name, f.decl_line, f.decl_col, prev_line);
        return SEM_ERR;
    }

    // 如果空间不够，尝试扩容
    int full = (fc->cur_len >= fc->max_len);
    if (full) {
        int status = expand_function_list(fc);
        if (status != SEM_GOOD) return SEM_ERR;
    }

    // 添加函数到末尾
    fc->funcs[fc->cur_len++] = f;
    return SEM_GOOD;
}

static int process_variable_declarations(Table* scope, FunctionCollection* funs,
                                         int base_type, Node* current, Table* param_scope) {
    if (current == NULL) return SEM_GOOD;

    Entry var;
    int pos;
    if (init_entry(&var, base_type, current) != SEM_GOOD) {
        return SEM_ERR;
    }

    if (param_scope != NULL) {
        // 局部变量声明，检查参数冲突
        pos = get_symbol_index_by_name(param_scope, var.name);
        if (pos >= 0) {
            report_redeclaration(var.name, var.decl_line, var.decl_col,
                                 param_scope->array[pos].decl_line);
            return SEM_ERR;
        }
        if (insert_entry(scope, var, scope->total_bytes) != SEM_GOOD) {
            return SEM_ERR;
        }
    } else {
        // 全局变量声明，检查与函数冲突
        pos = find_function_index_by_name(funs, var.name);
        if (pos >= 0) {
            report_builtin_redefinition(var.name, var.decl_line, var.decl_col);
            return SEM_ERR;
        }
        if (insert_entry(scope, var, scope->total_bytes) != SEM_GOOD) {
            return SEM_ERR;
        }
    }

    return process_variable_declarations(scope, funs, base_type, current->nextSibling, param_scope);
}

static int get_type(char ident[IDENT_LEN]) {
    if (!strcmp("int", ident)) return INT_T;
    return CHAR_T; 
}

static int handle_variable_blocks(Table* scope, FunctionCollection* funcs,
                                  Node* decl_node, Table* param_ctx) {
    if (decl_node == NULL) return SEM_GOOD;

    int base_type = get_type(decl_node->val.ident);
    Node* var_list = FIRSTCHILD(decl_node);

    if (process_variable_declarations(scope, funcs, base_type, var_list, param_ctx) != SEM_GOOD) {
        return SEM_ERR;
    }

    return handle_variable_blocks(scope, funcs, decl_node->nextSibling, param_ctx);
}

static int scan_usage_flags(Table* global_scope, Function* current_fn,
                            FunctionCollection* fn_pool, Node* n) {
    if (n == NULL) return SEM_GOOD;

    if (n->label == Ident) {
        const char* id_name = n->val.ident;

        // 判断是否是函数调用（有参数子节点）
        Node* child = FIRSTCHILD(n);
        if (child && (child->label == Arguments || child->label == ListExp)) {
            Function* f = lookup_function_by_name(fn_pool, id_name);
            if (!f) {
                report_unknown_identifier(LEVEL_WARNING, id_name, n->lineno, n->colno);
            } else if (f->decl_line != n->lineno) {
                f->is_used = true;
            }
            return SEM_GOOD;
        }

        // 否则认为是变量引用
        Entry* e = lookup_entry_in_scope(global_scope, current_fn, id_name);
        if (!e) {
            report_unknown_identifier(LEVEL_ERROR, id_name, n->lineno, n->colno);
            return SEM_ERR;
        }
        if (e->decl_line != n->lineno) {
            e->is_used = true;
        }
    }

    if (scan_usage_flags(global_scope, current_fn, fn_pool, FIRSTCHILD(n)) != SEM_GOOD)
        return SEM_ERR;
    return scan_usage_flags(global_scope, current_fn, fn_pool, n->nextSibling);
}

static int init_builtin_function_struct(Function* fn, builtin builtin_def) {
    if (!fn) return SEM_ERR;

    // 初始化基础字段
    fn->decl_line = -1;
    fn->decl_col = -1;
    fn->is_used = false;
    fn->r_type = builtin_def.return_type;

    strncpy(fn->name, builtin_def.name, sizeof(fn->name) - 1);
    fn->name[sizeof(fn->name) - 1] = '\0';

    // 初始化参数表
    if (!init_table(&fn->parameters)) {
        return SEM_ERR;
    }

    // 如有参数，添加默认参数项
    if (builtin_def.param_type != VOID_T) {
        Entry param = {
            .address = -1,
            .decl_col = -1,
            .decl_line = -1,
            .is_used = true,
            .size = 8,
            .type = builtin_def.param_type
        };
        strncpy(param.name, "arg", sizeof(param.name) - 1);
        param.name[sizeof(param.name) - 1] = '\0';

        if (!insert_entry(&fn->parameters, param, 0)) {
            free_table(&fn->parameters);
            return SEM_ERR;
        }
    }

    // 初始化局部变量表
    if (!init_table(&fn->locals)) {
        free_table(&fn->parameters);
        return SEM_ERR;
    }

    return SEM_GOOD;
}

static int load_builtin_function_set(FunctionCollection* target) {
    const size_t builtin_count = sizeof(builtin_funcs) / sizeof(builtin_funcs[0]);

    for (size_t idx = 0; idx < builtin_count; ++idx) {
        Function fn;
        int status = init_builtin_function_struct(&fn, builtin_funcs[idx]);
        if (status != SEM_GOOD) return SEM_ERR;

        if (register_function_def(target, fn) != SEM_GOOD) return SEM_ERR;
    }

    return SEM_GOOD;
}

int init_table(Table* table) {
    if (!table) return SEM_ERR;

    // set table default values
    table->total_bytes = 0;
    table->sorted = false;
    table->cur_len = 0;
    table->offset = 0;

    table->array = (Entry*)malloc(sizeof(Entry)*DEFAULT_LENGTH);
    if (!table->array) {
        report_memory_failure();
        table->max_len = 0;
        return SEM_ERR;
    }
    table->max_len = DEFAULT_LENGTH;
    return SEM_GOOD;
}

int get_symbol_index_by_name(const Table* tbl, const char name[IDENT_LEN]) {
    if (tbl == NULL || tbl->cur_len == 0) return -1;

    for (int idx = 0; idx < tbl->cur_len; ++idx) {
        const Entry* e = &tbl->array[idx];
        if (strcmp(e->name, name) == 0) {
            return idx;
        }
    }

    return -1;
}

Entry* lookup_entry_in_scope(const Table* globals, const Function* func,
                             const char ident[IDENT_LEN]) {
    Entry* result = NULL;

    // 先查参数表
    result = search_entry_in_table(&func->parameters, ident);
    if (result) return result;

    // 再查局部表
    result = search_entry_in_table(&func->locals, ident);
    if (result) return result;

    // 最后查全局
    return search_entry_in_table(globals, ident);
}

Entry* search_entry_in_table(const Table* tbl, const char name[IDENT_LEN]) {
    if (!tbl || tbl->cur_len == 0) return NULL;

    if (tbl->sorted) {
        return bsearch(name, tbl->array, tbl->cur_len, sizeof(Entry),
                       ident_function_cmp);
    }

    int idx = get_symbol_index_by_name(tbl, name);
    return (idx >= 0) ? &tbl->array[idx] : NULL;
}

int init_function_collection(FunctionCollection* collection) {
    if (!collection) return SEM_ERR;

    // collection default values
    collection->sorted = false;
    collection->cur_len = 0;

    collection->funcs = (Function*)malloc(sizeof(Function)*DEFAULT_LENGTH);
    if (!collection->funcs) {
        report_memory_failure();
        collection->max_len = 0;
        return SEM_ERR;
    }
    collection->max_len = DEFAULT_LENGTH;
    
    if (!load_builtin_function_set(collection)) {
        report_memory_failure();
        free_collection(collection);
        return SEM_ERR;
    }
    return SEM_GOOD;
}

int find_function_index_by_name(const FunctionCollection* fc,
                                const char name[IDENT_LEN]) {
    if (fc == NULL || fc->cur_len == 0) return -1;

    for (int idx = 0; idx < fc->cur_len; ++idx) {
        const Function* f = &fc->funcs[idx];
        if (strcmp(f->name, name) == 0) {
            return idx;
        }
    }

    return -1;
}

Function* lookup_function_by_name(const FunctionCollection* fc, const char name[IDENT_LEN]) {
    if (!fc || fc->cur_len == 0) return NULL;

    if (fc->sorted) {
        // 使用二分查找（按字典序）
        return bsearch(name, fc->funcs, fc->cur_len,
                       sizeof(Function), ident_function_cmp);
    }

    int idx = find_function_index_by_name(fc, name);
    if (idx == -1) return NULL;

    return &fc->funcs[idx];
}

void free_table(Table* table) {
    if (!table) return;
    free(table->array); 
}

void free_collection(FunctionCollection* collection) {
    if (!collection) return;

    for (int i = 0; i < collection->cur_len; i++) {
        free(collection->funcs[i].parameters.array);
        free(collection->funcs[i].locals.array);
    }
    free(collection->funcs);
}

int build_symbol_tables(Table* global_scope, FunctionCollection* fn_reg, Node* root) {
    static bool globals_built = false;

    if (!root) return SEM_GOOD;

    int status = SEM_GOOD;

    // --- 处理变量声明 ---
    if (root->label == DeclVars) {
        Node* var_list = FIRSTCHILD(root);

        if (!globals_built) {
            status = handle_variable_blocks(global_scope, fn_reg, var_list, NULL);
            globals_built = true;
        } else {
            Function* current_fn = &fn_reg->funcs[fn_reg->cur_len - 1];
            status = handle_variable_blocks(&current_fn->locals, fn_reg, var_list, &current_fn->parameters);
        }

        if (status != SEM_GOOD) return SEM_ERR;
        return build_symbol_tables(global_scope, fn_reg, root->nextSibling);
    }

    // --- 处理函数声明 ---
    if (root->label == DeclFonct) {
        Node* header = FIRSTCHILD(FIRSTCHILD(root));
        Node* decl_block = FIRSTCHILD(FIRSTCHILD(SECONDCHILD(root)));
        Node* body = SECONDCHILD(root);

        Function fn;
        if (!init_function(&fn, header, global_scope)) return SEM_ERR;
        if (!handle_variable_blocks(&fn.locals, fn_reg, decl_block, &fn.parameters)) return SEM_ERR;
        if (!register_function_def(fn_reg, fn)) return SEM_ERR;
        if (!scan_usage_flags(global_scope, &fn, fn_reg, body)) return SEM_ERR;

        return build_symbol_tables(global_scope, fn_reg, root->nextSibling);
    }

    // --- 默认递归 ---
    return build_symbol_tables(global_scope, fn_reg, FIRSTCHILD(root)) &&
           build_symbol_tables(global_scope, fn_reg, root->nextSibling);
}

void print_table(Table table) {
    for (int i = 0; i < table.cur_len; i++) {
        printf("type: %4s | decl_line: %3d | size: %5d | array: %s | name: %s\n",
            table.array[i].type == INT_T ? "int": "char",
            table.array[i].decl_line, 
            table.array[i].size,
            checkIsArray(table.array[i].type) ? "true": "false",
            table.array[i].name);
    }
}

void display_function_definitions(const FunctionCollection* fc) {
    if (!fc) return;

    for (int i = 0; i < fc->cur_len; ++i) {
        const Function* f = &fc->funcs[i];

        // 跳过内建函数（无定义位置）
        if (f->decl_line == -1) continue;

        const char* typename =
            (f->r_type == INT_T)  ? "int"  :
            (f->r_type == CHAR_T) ? "char" : "void";

        putchar('\n');
        printf("%s %s() - Parameters:\n", typename, f->name);
        print_table(f->parameters);

        printf("%s %s() - Locals:\n", typename, f->name);
        print_table(f->locals);
    }
}


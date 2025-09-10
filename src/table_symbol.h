/* table_alt.h - 替代版符号表接口，适配语义分析阶段 */
#ifndef TABLE_ALT_H
#define TABLE_ALT_H

#define IDENT_LEN 64

#define DEFAULT_LENGTH 10

#include "tree.h"
#include "types.h"


typedef struct {            // variable
    bool is_used;           // if used
    int address;            // address
    int decl_line;          // declaration line
    int decl_col;           // declaration column
    int size;               // size in bytes
    int type;            // type of variable
    char name[64];   // variable name
} Entry;

typedef struct {            // symbol table
    bool sorted;            // if entries has been sorted by name
    int cur_len;            // curent length of the table
    int max_len;            // maximum length of the table
    int total_bytes;        // bytes used in the table
    int offset;             // offset in bytes
    Entry* array;           // entry array
} Table;

typedef struct {            // symbol table for functions
    bool is_used;           // if the function is used
    int decl_line;          // declaration line
    int decl_col;           // declaration column
    int r_type;          // returned type
    char name[64];   // function name
    Table parameters;       // parameters
    Table locals;           // locals
} Function;


typedef struct {            // array of symbol table for functions
    bool sorted;            // if functions has been sorted by name
    int cur_len;            // current number of stored functions
    int max_len;            // maximum length
    Function* funcs;        // functions array
} FunctionCollection;

typedef struct {
    char* name;
    int return_type;
    int param_type;
}builtin;

static const builtin builtin_funcs[4] = {
    { "getint",  INT_T,  VOID_T },
    { "putint",  VOID_T, INT_T  },
    { "getchar", CHAR_T, VOID_T },
    { "putchar", VOID_T, CHAR_T }
};

int entry_cmp(const void* a, const void* b);

int function_cmp(const void* a, const void* b);
int ident_entry_cmp(const void* ident_ptr, const void* entry_ptr);
int ident_function_cmp(const void* ident_ptr, const void* func_ptr);

int init_table(Table* table);

int get_symbol_index_by_name(const Table* tbl, const char name[IDENT_LEN]);

Entry* search_entry_in_table(const Table* tbl, const char name[IDENT_LEN]);/*get_entry*/


Entry* lookup_entry_in_scope(const Table* globals, const Function* func, const char ident[IDENT_LEN]);/*find_enty*/

Function* lookup_function_by_name(const FunctionCollection* collection, const char ident[IDENT_LEN]);

void free_table(Table* table);

void free_collection(FunctionCollection* collection);

int build_symbol_tables(Table* globals, FunctionCollection* collection, Node* node);

void print_table(Table table);

void display_function_definitions(const FunctionCollection* fc);



int find_function_index_by_name(const FunctionCollection* fc, const char name[IDENT_LEN]);

int init_function_collection(FunctionCollection* collection);


#endif


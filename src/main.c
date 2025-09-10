#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "semantic.h"
#include "tree.h"
#include "error.h"

extern int yyparse(Node **tree);  // 修改后仍然兼容
extern FILE *yyin;

int main(int argc, char **argv) {
    Node *astRoot = NULL;
    int showTree = 0;
    int showSymtabs = 0;

    // 处理命令行选项
    for (int i = 1; i < argc; i++) {
        if (!strcmp(argv[i], "-t") || !strcmp(argv[i], "--tree")) {
            showTree = 1;
        } else if (!strcmp(argv[i], "-s") || !strcmp(argv[i], "--symtabs")) {
            showSymtabs = 1;
        } else if (!strcmp(argv[i], "-h") || !strcmp(argv[i], "--help")) {
            puts("Usage: tpcc [OPTIONS] < file.tpc");
            puts("Options:");
            puts("  -t, --tree       Print abstract syntax tree");
            puts("  -s, --symtabs    Print symbol tables");
            puts("  -h, --help       Show this help message and exit");
            return 0;
        } else {
            fprintf(stderr, "[ERROR] Unknown option: %s\n", argv[i]);
            return 3;
        }
    }


    // 调用解析器
    int syn = yyparse(&astRoot);
    if (syn) {
        fprintf(stderr, "[ERROR] Syntax error occurred.\n");
        return 1;
    }

    if (astRoot == NULL) {
        fprintf(stderr, "[ERROR] AST root is NULL.\n");
        return 3;
    }

/*
    // 初始化符号表
    Table globals;
    FunctionCollection functions;

    
    // 语义检查
    if (!checkSem(&globals, &functions, astRoot)) {
        dump_error_summary();
        free_table(&globals);
        free_collection(&functions);
        //return 2;
    }
*/

    // 打印语法树（如果有 -t）
    if (showTree) {
        printTree(astRoot);
    }

    dump_error_summary();
    return 0;



}

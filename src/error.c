


#include "error.h"
#include "types.h"

#include <stdio.h>
#include <string.h>

static bool initialized = false;
static char source_file[128];

static const char* level_strings[] = {
    [LEVEL_WARNING] = "\033[33mWarning\033[0m", // YELLOW
    [LEVEL_NOTE]    = "\033[32mNote\033[0m",    // GREEN
    [LEVEL_ERROR]   = "\033[31;1mError\033[0m"  // RED
};

static int level_counts[] = {0, 0, 0};

static const char* type_strings[] = {
    [NONE_T]           = "none",
    [CHAR_T]           = "char",
    [INT_T]            = "int",
    [VOID_T]           = "void",
    [ARRAY_T]          = "array",
    [ARRAY_T | CHAR_T] = "array[char]",
    [ARRAY_T | INT_T]  = "array[int]",
    [FUNCTION_T]       = "function"
};

static void print_diagnostic(const Diagnostic* diag) {
    if (diag->has_location) {
        fprintf(stderr, "%s:%d:%d: %s: %s\n",
                initialized ? source_file : "",
                diag->line,
                diag->column,
                level_strings[diag->level],
                diag->message);
    } else {
        fprintf(stderr, "%s: %s: %s\n",
                initialized ? source_file : "",
                level_strings[diag->level],
                diag->message);
    }
    level_counts[diag->level]++;
}

void report_invalid_array_declaration(const char* array_name, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "array '%s' declared with invalid size (zero)", array_name);
    print_diagnostic(&diag);
}

void report_unknown_identifier(ErrorLevel level, const char* id, int line, int column) {
    Diagnostic diag = { level, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "unknown identifier: '%s'", id);
    print_diagnostic(&diag);
}

void log_message(ErrorLevel level, const char* msg) {
    Diagnostic diag = { level, "", 0, 0, false };
    strncpy(diag.message, msg, sizeof(diag.message) - 1);
    diag.message[sizeof(diag.message) - 1] = '\0';
    print_diagnostic(&diag);
}

void report_invalid_array_access(const char* array_name, int expr_type, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "invalid access of array '%s' using type '%s'",
             array_name, type_strings[expr_type]);
    print_diagnostic(&diag);
}

void report_builtin_redefinition(const char* func_name, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "attempt to redefine builtin function '%s'", func_name);
    print_diagnostic(&diag);
}

void report_unused(const char* name, int line, int column) {
    Diagnostic diag = { LEVEL_NOTE, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "unused identifier: '%s'", name);
    print_diagnostic(&diag);
}

void report_wrong_function_call(const char* func_name, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "invalid function call to '%s'", func_name);
    print_diagnostic(&diag);
}

void report_invalid_parameter_type(ErrorLevel level, const char* function, const char* param, int expected, int actual, int line, int column) {
    Diagnostic diag = { level, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "parameter '%s' in call to '%s' should be '%s', but got '%s'",
             param, function, type_strings[expected], type_strings[actual]);
    print_diagnostic(&diag);
}

void report_symbol_usage_mismatch(const char* name, int symbol_type, int required_type, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "symbol '%s' of type '%s' used where '%s' is expected",
             name, type_strings[symbol_type], type_strings[required_type]);
    print_diagnostic(&diag);
}

void error_manager_init(const char* src_filename) {
    initialized = true;
    strncpy(source_file, src_filename, sizeof(source_file) - 1);
    source_file[sizeof(source_file) - 1] = '\0';
}

void report_assignment_mismatch(ErrorLevel level, const char* lhs, int lhs_type, int rhs_type, int line, int column) {
    Diagnostic diag = { level, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "cannot assign value of type '%s' to variable '%s' of type '%s'",
             type_strings[rhs_type], lhs, type_strings[lhs_type]);
    print_diagnostic(&diag);
}

void report_return_mismatch(ErrorLevel level, const char* func_name, int found, int expected, int line, int column) {
    Diagnostic diag = { level, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "function '%s' should return '%s' but returns '%s'",
             func_name, type_strings[expected], type_strings[found]);
    print_diagnostic(&diag);
}

void report_invalid_operation(const char* op, int operand_type, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "operation '%s' invalid for type '%s'",
             op, type_strings[operand_type]);
    print_diagnostic(&diag);
}

void log_message_with_location(ErrorLevel level, const char* msg, int line, int column) {
    Diagnostic diag = { level, "", line, column, true };
    strncpy(diag.message, msg, sizeof(diag.message) - 1);
    diag.message[sizeof(diag.message) - 1] = '\0';
    print_diagnostic(&diag);
}

void report_memory_failure(void) {
    Diagnostic diag = { LEVEL_ERROR, "memory allocation failed", 0, 0, false };
    print_diagnostic(&diag);
}

void dump_error_summary(void) {
    printf("\nError Summary:\n");
    printf("-------------------\n");
    for (int i = 0; i < 3; i++) {
        printf("%-12s : %d\n", level_strings[i], level_counts[i]);
    }
}

void report_redeclaration(const char* name, int line, int column, int previous_line) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "symbol '%s' redeclared (previous declaration at line %d)",
             name, previous_line);
    print_diagnostic(&diag);
}

void report_invalid_condition_type(int expr_type, int line, int column) {
    Diagnostic diag = { LEVEL_ERROR, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "invalid condition type: expected 'int', got '%s'",
             type_strings[expr_type]);
    print_diagnostic(&diag);
}

void report_unused_in_function(const char* function, const char* var, int line, int column) {
    Diagnostic diag = { LEVEL_NOTE, "", line, column, true };
    snprintf(diag.message, sizeof(diag.message),
             "unused variable '%s' inside function '%s'",
             var, function);
    print_diagnostic(&diag);
}

bool has_fatal_errors(void) {
    return level_counts[LEVEL_ERROR] > 0;
}

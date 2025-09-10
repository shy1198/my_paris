

#ifndef ERROR_H
#define ERROR_H


#include "types.h"

typedef enum {
    LEVEL_WARNING,
    LEVEL_NOTE,
    LEVEL_ERROR
} ErrorLevel;

typedef struct {
    ErrorLevel level;
    char message[256];
    int line;
    int column;
    bool has_location;
} Diagnostic;

void error_manager_init(const char* src_filename);
void report_memory_failure(void);
void report_redeclaration(const char* name, int line, int column, int previous_line);
void report_return_mismatch(ErrorLevel level, const char* func_name, int found, int expected, int line, int column);
void report_unknown_identifier(ErrorLevel level, const char* id, int line, int column);
void report_unused(const char* name, int line, int column);
void report_unused_in_function(const char* function, const char* var, int line, int column);
void report_assignment_mismatch(ErrorLevel level, const char* lhs, int lhs_type, int rhs_type, int line, int column);
void report_builtin_redefinition(const char* func_name, int line, int column);
void report_invalid_array_access(const char* array_name, int expr_type, int line, int column);
void report_invalid_operation(const char* op, int operand_type, int line, int column);
void report_invalid_condition_type(int expr_type, int line, int column);
void report_wrong_function_call(const char* func_name, int line, int column);
void report_invalid_parameter_type(ErrorLevel level, const char* function, const char* param, int expected, int actual, int line, int column);
void report_symbol_usage_mismatch(const char* name, int symbol_type, int required_type, int line, int column);
void report_invalid_array_declaration(const char* array_name, int line, int column);
void log_message(ErrorLevel level, const char* msg);
void log_message_with_location(ErrorLevel level, const char* msg, int line, int column);
bool has_fatal_errors(void);
void dump_error_summary(void);

#endif // ERROR_MANAGER_H

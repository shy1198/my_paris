

/*无需修改 已经完成*/


#ifndef TYPES_H
#define TYPES_H

#include <stdbool.h>

// 定义类型标志位（假设是宏定义）
#define NONE_T     0x00
#define INT_T      0x01
#define CHAR_T     0x02
#define VOID_T     0x04
#define ARRAY_T    0x08
#define FUNCTION_T 0x10

/* 基本类型枚举，与 makeBaseType 一致 
typedef enum { INT_T = 0, CHAR_T = 1, VOID_T = 2 } BaseType;
*/

/* 运算符枚举，随意编号即可，只要和代码生成阶段一致 */
enum {
    OR_OP = 10, AND_OP, EQ_OP, NE_OP,
    LT_OP,      /* < 或 <= … ORDER token 最后解析自己决定 */
    ADD_OP, SUB_OP,
    MUL_OP, DIV_OP, MOD_OP,
    NOT_OP = 30, NEG_OP
};

// 函数声明（与 .c 文件保持一致）
int setTypeFlag(int type, int flag);
bool hasTypeFlag(int type, int flag);

int markAsInt(int type);
int markAsChar(int type);
int markAsVoid(int type);
int markAsArray(int type);
int markAsFunction(int type);

bool checkIsInt(int type);
bool checkIsChar(int type);
bool checkIsVoid(int type);
bool checkIsArray(int type);
bool checkIsFunction(int type);

#endif // TYPES_H

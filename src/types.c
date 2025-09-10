
/*无需修改 已经完成*/


#include "types.h"

int setTypeFlag(int type, int flag) {
    return type | flag;
}

bool hasTypeFlag(int type, int flag) {
    return type & flag;
}

int markAsInt(int type) {
    return setTypeFlag(type, INT_T);
}

int markAsChar(int type) {
    return setTypeFlag(type, CHAR_T);
}

int markAsVoid(int type) {
    return setTypeFlag(type, VOID_T);
}

int markAsArray(int type) {
    return setTypeFlag(type, ARRAY_T);
}

int markAsFunction(int type) {
    return setTypeFlag(type, FUNCTION_T);
}

bool checkIsInt(int type) {
    return hasTypeFlag(type, INT_T);
}

bool checkIsChar(int type) {
    return hasTypeFlag(type, CHAR_T);
}

bool checkIsVoid(int type) {
    return hasTypeFlag(type, VOID_T);
}

bool checkIsArray(int type) {
    return hasTypeFlag(type, ARRAY_T);
}

bool checkIsFunction(int type) {
    return hasTypeFlag(type, FUNCTION_T);
}

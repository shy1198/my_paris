# ========= kit =========
CC      = gcc
FLEX    = flex
BISON   = bison
CFLAGS  = -Wall -g -Isrc -Iinclude

# ========= dir =========
SRC_DIR = src
OBJ_DIR = obj
BIN_DIR = bin

# ========= code and target =========
SRC_C     := $(wildcard $(SRC_DIR)/*.c)
OBJ_C_GEN := $(OBJ_DIR)/tpc.tab.c $(OBJ_DIR)/lex.yy.c           #  bison / flex produce
OBJ_O_GEN := $(OBJ_DIR)/tpc.tab.o  $(OBJ_DIR)/lex.yy.o

OBJ_O_SRC := $(patsubst $(SRC_DIR)/%.c,$(OBJ_DIR)/%.o,$(SRC_C))
OBJS      := $(OBJ_O_GEN) $(OBJ_O_SRC)

TARGET    := $(BIN_DIR)/tpcc

# ========= default =========
all: $(TARGET)

# =========  parser / lexer =========
$(OBJ_DIR)/tpc.tab.c $(OBJ_DIR)/tpc.tab.h: $(SRC_DIR)/tpc.y | $(OBJ_DIR)
	$(BISON) -d -o $(OBJ_DIR)/tpc.tab.c $<

$(OBJ_DIR)/lex.yy.c: $(SRC_DIR)/tpc.l $(OBJ_DIR)/tpc.tab.h | $(OBJ_DIR)
	$(FLEX) -o $@ $<

# ========= compiler .c → .o =========
$(OBJ_DIR)/%.o: $(SRC_DIR)/%.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/tpc.tab.o: $(OBJ_DIR)/tpc.tab.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

$(OBJ_DIR)/lex.yy.o: $(OBJ_DIR)/lex.yy.c | $(OBJ_DIR)
	$(CC) $(CFLAGS) -c $< -o $@

# ========= link =========
$(TARGET): $(OBJS) | $(BIN_DIR)
	$(CC) -o $@ $^

# ========= dir =========
$(OBJ_DIR) $(BIN_DIR):
	mkdir -p $@

# ========= clean =========
clean:
	rm -f $(OBJ_DIR)/*
	rm -f $(TARGET)


.PHONY: all clean
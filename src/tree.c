/* tree.c */
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "tree.h"
#include "types.h"

Node *tree = NULL;
extern int lineno;       /* from lexer */
extern int colno;        // from lexer
/* tree.c */
static const char *StringFromLabel[] = {
    [If] = "if",
    [Else] = "else",
    [While] = "while",
    [Return] = "return",
    [Type] = "type",
    [Void] = "void",
    [And] = "and",
    [Or] = "or",
    [Eq] = "eq",
    [Negation] = "negation",
    [Order] = "order",
    [AddSub] = "addsub",
    [DivStar] = "divstar",
    [Character] = "character",
    [Num] = "num",
    [Ident] = "ident",
    [Prog] = "prog",
    [DeclVars] = "declVars",
    [Declarateurs] = "declarateurs",
    [DeclFoncts] = "decl_foncts",
    [DeclFonct] = "decl_fonct",
    [EnTeteFonct] = "en_tete_fonct",
    [Parametres] = "parametres",
    [NoParametres] = "no_parametres",
    [ListTypVar] = "list_typ_var",
    [Corps] = "corps",
    [SuiteInstr] = "suiteInstr",
    [Instr] = "instr",
    [Exp] = "exp",
    [LValue] = "lvalue",
    [Arguments] = "arguments",
    [ListExp] = "list_exp",
    [Assignation] = "assignation", 
    [EmptyInstr] = "empty_instr",
    [StaticType] = "StaticType"
};
Node *makeNode(label_t label) {
    Node *node = malloc(sizeof(Node));
    if (!node) {
        printf("Run out of memory\n");
        exit(3);
    }
    node->label = label;
    node->firstChild = node->nextSibling = NULL;
    node->lineno = lineno;
    node->colno = colno;
    node->type = NONE_T;
    return node;
}

Node *makeNodeWithValue(Value val,label_t label){
    Node *node = makeNode(label);
    if (!node) {
        printf("Run out of memory\n");
        exit(3);
    }
    node->label = label;
    node->val = val;
    node->firstChild = node->nextSibling = NULL;
    node->lineno = lineno;
    node->colno = colno;
    node->type = NONE_T;
    return node;
}

void setAsArray(Node* node) {
    node->type = ARRAY_T;
}

void addSibling(Node *node, Node *sibling) {
    if (!node) return;               /* 防御式编程 */
    Node *curr = node;
    while (curr->nextSibling) curr = curr->nextSibling;
    curr->nextSibling = sibling;
}

void addChild(Node *parent, Node *child) {
    if (child->label == 28){
        printf("child ==> %d\n lineo ==> %d\n", child->label, child->lineno);
    }

  if (parent->firstChild == NULL) {
    parent->firstChild = child;
  }
  else {
    addSibling(parent->firstChild, child);
  }
}

void deleteTree(Node *node) {
  if (node->firstChild) {
    deleteTree(node->firstChild);
  }
  if (node->nextSibling) {
    deleteTree(node->nextSibling);
  }
  free(node);
}

static void printNode(Node* node) {
    switch (node->label) {
        case Num:
            printf("%d (Num)", node->val.num);
            break;
        case Character:
            printf("%s (Character)", node->val.ident);
            break;
        case Ident: case Type: case Or: case And:
        case Eq: case Order: case DivStar: case AddSub:
        case Negation: case Assignation:
            printf("%s (%s)", node->val.ident, StringFromLabel[node->label]);
            break;
        default:
            printf("%s", StringFromLabel[node->label]);
            break;
    }
    printf("\n");
}

void printTree(Node *node) {
    static bool rightmost[128]; // tells if node is rightmost sibling
    static int depth = 0;       // depth of current node
    for (int i = 1; i < depth; i++) { // 2502 = vertical line
        printf(rightmost[i] ? "    " : "\u2502   ");
    }
    if (depth > 0) { // 2514 = L form; 2500 = horizontal line; 251c = vertical line and right horiz 
        printf(rightmost[depth] ? "\u2514\u2500\u2500 " : "\u251c\u2500\u2500 ");
    }
    printNode(node);
    depth++;
    for (Node *child = node->firstChild; child != NULL; child = child->nextSibling) {
        rightmost[depth] = (child->nextSibling) ? false : true;
        printTree(child);
    }
    depth--;
}

void debug(Node *node, int n) {
    if (node == NULL) {
        printf("-------------Debug: Node is NULL.\n");
        return;
    }

    if (node->label%n == 0) {
        printf("Debug: Matched node with label %d--------------------------------\n", n);
    } else {
        printf("-------------Debug: Node label %d does not match %d\n", node->label%n, n);
    }
}

/* -------------------------------------------------
   Wrappers used by the updated Bison grammar
   -------------------------------------------------*/
/* Convenience: create type node ("int","char","void") */


/*
Node *makeBaseType(int base) {
    const char *names[]={"int","char","void"};
    return makeNodeWithValue(TYPE, strdup(names[base]));
}
*/
/* size==0 => scalar ; >0 => array of given size (stored as child literal) */

/*
Node *makeArrayType(int size){
    Node *arr = makeNode(ARRAY_FLAG);               
    if(size){
        char buf[16]; sprintf(buf,"%d",size);
        addChild(arr, makeNodeWithValue(NUM_LITERAL, strdup(buf)));
    }
    return arr;
}

Node *makeDeclNode(char *name, Node *arrInfo){
    Node *id = makeNodeWithValue(IDENTIFIER, strdup(name));
    if(arrInfo) addChild(id, arrInfo);
    return id;
}

Node *makeVarDeclList(Node *type, Node *declList, int isStatic){
    Node *node = makeNode(VAR_DECLS);           
    if(isStatic)
        addChild(node, makeNodeWithValue(IDENTIFIER, strdup("static")));
    addChild(node, type);
    addChild(node, declList);
    return node;
}

Node *makeParamNode(Node *type, char *name, Node *arrInfo){
    Node *p = makeNode(PARAM_DECL);              
    addChild(p, type);
    addChild(p, makeDeclNode(name, arrInfo));
    return p;
}

Node *makeFuncDefNode(Node *ret, char *name, Node *params, Node *body){
    Node *fn = makeNode(FUNC_DEF);             
    addChild(fn, makeNodeWithValue(IDENTIFIER, strdup(name)));
    addChild(fn, ret);
    addChild(fn, params?params:makeNode(EMPTY)); 
    addChild(fn, body);
    return fn;
}

Node *makeBinNode(int op, Node *lhs, Node *rhs){
    char buf[4]; sprintf(buf,"%d",op);
    Node *n = makeNodeWithValue(BIN_OP, strdup(buf)); 
    addChild(n, lhs); addChild(n, rhs);
    return n;
}

Node *makeUnNode(int op, Node *expr){
    char buf[4]; sprintf(buf,"%d",op);
    Node *n = makeNodeWithValue(UN_OP, strdup(buf)); 
    addChild(n, expr);
    return n;
}

Node *makeCallNode(char *fname, Node *args){
    Node *n = makeNode(CALL_EXPR);              
    addChild(n, makeNodeWithValue(IDENTIFIER, strdup(fname)));
    if(args) addChild(n, args);
    return n;
}

Node *makeSubscriptNode(Node *arrayExpr, Node *indexExpr){
    Node *n = makeNode(SUBSCRIPT);              
    addChild(n, arrayExpr); addChild(n, indexExpr);
    return n;
}

Node *makeIfNode(Node *cond, Node *thenBlk, Node *elseBlk){
    Node *n = makeNode(IF_NODE);              
    addChild(n, cond); addChild(n, thenBlk);
    if(elseBlk) addChild(n, elseBlk);
    return n;
}

Node *makeWhileNode(Node *cond, Node *body){
    Node *n = makeNode(WHILE_NODE);              
    addChild(n, cond); addChild(n, body);
    return n;
}

Node *makeBlockNode(Node *decls, Node *stmts){
    Node *n = makeNode(BLOCK_NODE);              
    if(decls) addChild(n, decls);
    if(stmts) addChild(n, stmts);
    return n;
}

Node *makeReturnNode(Node *expr){
    Node *n = makeNode(RETURN_NODE);              
    if(expr) addChild(n, expr);
    return n;
}

Node *makeAssignNode(Node *lhs, Node *rhs){
    Node *n = makeNode(ASSIGNMENT);               
    addChild(n, lhs); addChild(n, rhs);
    return n;
}

Node *makeExprStmt(Node *expr){
    Node *n = makeNode(EXPR_STMT);
    addChild(n, expr);
    return n;
}

Node *makeEmptyStmt(void){
    return makeNode(EMPTY);                 
}

Node *makeCommaNode(Node *lhs, Node *rhs){
    Node *n = makeNode(COMMA_NODE);              
    addChild(n, lhs); addChild(n, rhs);
    return n;
}

Node *makeArgList(Node *expr){
    return expr; 
}

Node *makeIdNode(char *name){
    return makeNodeWithValue(IDENTIFIER, strdup(name));
}

Node *makeIntNode(int v){
    char buf[32]; sprintf(buf,"%d",v);
    return makeNodeWithValue(NUM_LITERAL, strdup(buf));
}

Node *makeCharNode(int c){
    char buf[8]; sprintf(buf,"'%c'", c);
    return makeNodeWithValue(CHAR_LITERAL, strdup(buf));
}
    */

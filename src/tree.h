/* tree.h */
#ifndef TREE_H         
#define TREE_H

#define IDENT_LEN 64

typedef enum {
  If,
  Else,
  While,
  Return,
  Type,
  Void,
  And,
  Or,
  Eq,
  Negation,
  Order,
  AddSub,
  DivStar,
  Character,
  Num,
  Ident,
  Prog,
  DeclVars,
  Declarateurs,
  DeclFoncts,
  DeclFonct,
  EnTeteFonct,
  Parametres,
  NoParametres,
  ListTypVar,
  Corps,
  SuiteInstr,
  Instr,
  Exp,
  LValue,
  Arguments,
  ListExp,
  Assignation,
  EmptyInstr,
  StaticType
} label_t;

typedef union {
  int num;
  char ident[64];
} Value;

typedef struct Node {
  label_t label;
  struct Node *firstChild, *nextSibling;
  int lineno;
  int colno;
  int type;
  Value val;
} Node;



Node *makeNode(label_t label);
Node *makeNodeWithValue(Value value,label_t label);
void addSibling(Node *node, Node *sibling);
void addChild(Node *parent, Node *child);
void deleteTree(Node*node);
void printTree(Node *node);
void debug(Node *child, int n);

#define FIRSTCHILD(node) node->firstChild
#define SECONDCHILD(node) node->firstChild->nextSibling
#define THIRDCHILD(node) node->firstChild->nextSibling->nextSibling
/* ---------- global AST root ---------- */
extern Node *astRoot;

#endif
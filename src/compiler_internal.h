#ifndef COMPILER_INTERNAL_H
#define COMPILER_INTERNAL_H
#include "regextool.h"
#include <stddef.h>

#define AST_LIMIT 20000
#define SYMBOL_LIMIT 1024
#define IR_LIMIT 20000
#define SLOT_LIMIT 8192

typedef enum { N_NUM, N_VAR, N_UNARY, N_BINARY } NodeKind;
typedef enum { TYPE_UNKNOWN, TYPE_NUMBER, TYPE_BOOLEAN } ValueType;
typedef struct Node Node;
struct Node { NodeKind kind; ValueType type; double number; char name[128]; char op[3]; Node *left, *right; int slot; int su; };
typedef enum { S_LET, S_ASSIGN, S_PRINT, S_BLOCK, S_IF, S_WHILE } StmtKind;
typedef struct Stmt Stmt;
struct Stmt { StmtKind kind; char name[128]; Node *expr; Stmt *first, *next, *other; int slot; };
typedef struct { const RTToken *t; size_t n, i; int failed; int nodes; } Parser;
typedef struct { char name[128]; int slot; int depth; int active; } Symbol;
typedef struct { Symbol items[SYMBOL_LIMIT]; int count, depth, next_slot, failed; } Sem;
typedef enum { I_CONST, I_MOV, I_ADD, I_SUB, I_MUL, I_DIV, I_NEG, I_EQ, I_NE, I_LT, I_LE, I_GT, I_GE, I_PRINT, I_JZ, I_JMP, I_HALT } IOp;
typedef struct { IOp op; int dst, a, b, target; double value; } Instr;
typedef struct { Instr *code; int count, slots, var_slots; } Program;

Stmt *parse_program(Parser *p);
void free_stmts(Stmt *s);
void sem_block(Sem *m, Stmt *b);
void label_stmt(Stmt *s);
void lower_block(Program *p, Stmt *b);
int emit(Program *p, IOp op, int dst, int a, int b, double value, int target);
int optimize(Program *p);
void allocate_registers(Program *p);
void print_ast_stmt(Stmt *s, int depth);
void print_ir(const Program *p);
void print_cfg(const Program *p);
void print_target_code(const Program *p);
int execute(const Program *p);
#endif

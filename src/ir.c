#include "compiler_internal.h"
#include <string.h>
int emit(Program *p, IOp op, int dst, int a, int b, double value, int target) {
    if (p->count >= IR_LIMIT) return -1;
    Instr *i = &p->code[p->count]; i->op = op; i->dst = dst; i->a = a; i->b = b; i->value = value; i->target = target; return p->count++;
}
static int temp(Program *p) { if (p->slots >= SLOT_LIMIT) return -1; return p->slots++; }
static int lower_expr(Program *p, Node *n) {
    if (!n) return -1;
    if (n->kind == N_VAR) return n->slot;
    int d = temp(p); if (d < 0) return -1;
    if (n->kind == N_NUM) { emit(p, I_CONST, d, -1, -1, n->number, -1); return d; }
    if (n->kind == N_UNARY) { int a = lower_expr(p, n->left); emit(p, I_NEG, d, a, -1, 0, -1); return d; }
    int a, b;
    if (n->left && n->right && n->left->su < n->right->su) { b = lower_expr(p, n->right); a = lower_expr(p, n->left); }
    else { a = lower_expr(p, n->left); b = lower_expr(p, n->right); }
    IOp op = I_ADD;
    if (!strcmp(n->op, "+")) op=I_ADD; else if (!strcmp(n->op,"-")) op=I_SUB; else if (!strcmp(n->op,"*")) op=I_MUL; else if (!strcmp(n->op,"/")) op=I_DIV; else if (!strcmp(n->op,"==")) op=I_EQ; else if (!strcmp(n->op,"!=")) op=I_NE; else if (!strcmp(n->op,"<")) op=I_LT; else if (!strcmp(n->op,"<=")) op=I_LE; else if (!strcmp(n->op,">")) op=I_GT; else if (!strcmp(n->op,">=")) op=I_GE;
    emit(p, op, d, a, b, 0, -1); return d;
}
static void lower_stmt(Program *p, Stmt *s);
void lower_block(Program *p, Stmt *b) { for (Stmt *s=b?b->first:NULL;s;s=s->next) lower_stmt(p,s); }
static int label_su(Node *n) {
    if (!n) return 0;
    if (n->kind == N_NUM || n->kind == N_VAR) return n->su = 1;
    int l = label_su(n->left);
    if (n->kind == N_UNARY) return n->su = l;
    int r = label_su(n->right);
    return n->su = (l == r ? l + 1 : (l > r ? l : r));
}
void label_stmt(Stmt *s) { for (; s; s=s->next) { label_su(s->expr); label_stmt(s->first); label_stmt(s->other); } }
static void lower_stmt(Program *p, Stmt *s) {
    if (!s) return;
    if (s->kind == S_BLOCK) { lower_block(p,s); return; }
    if (s->kind == S_LET || s->kind == S_ASSIGN) { int a=lower_expr(p,s->expr); emit(p,I_MOV,s->slot,a,-1,0,-1); return; }
    if (s->kind == S_PRINT) { int a=lower_expr(p,s->expr); emit(p,I_PRINT,-1,a,-1,0,-1); return; }
    if (s->kind == S_IF) {
        int c=lower_expr(p,s->expr); int jf=emit(p,I_JZ,-1,c,-1,0,-1); lower_block(p,s->first);
        if (s->other) { int j=emit(p,I_JMP,-1,-1,-1,0,-1); p->code[jf].target=p->count; lower_block(p,s->other); p->code[j].target=p->count; }
        else p->code[jf].target=p->count;
        return;
    }
    if (s->kind == S_WHILE) { int start=p->count; int c=lower_expr(p,s->expr); int jf=emit(p,I_JZ,-1,c,-1,0,-1); lower_block(p,s->first); emit(p,I_JMP,-1,-1,-1,0,start); p->code[jf].target=p->count; }
}

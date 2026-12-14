#include "regextool.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct { const RTToken *t; size_t n, i; int failed; int temp, label; char vars[512][128]; int nv; } Parser;
static const char *kind(Parser *p){return p->i<p->n?p->t[p->i].lexeme:"<EOF>";}
static int is(Parser *p,const char *s){return p->i<p->n&&!strcmp(p->t[p->i].lexeme,s);}
static int is_kind(Parser *p,const char *s){return p->i<p->n&&!strcmp(p->t[p->i].name,s);}
static void error(Parser *p,const char *s){if(!p->failed){if(p->i<p->n)fprintf(stderr,"syntax/semantic error at %d:%d: %s near '%s'\n",p->t[p->i].line,p->t[p->i].column,s,kind(p));else fprintf(stderr,"syntax error at end of file: %s\n",s);}p->failed=1;}
static int take(Parser *p,const char *s){if(is(p,s)){p->i++;return 1;}return 0;}
static int expect(Parser *p,const char *s){if(take(p,s))return 1;error(p,"expected token");return 0;}
static int findvar(Parser *p,const char *s){for(int i=0;i<p->nv;i++)if(!strcmp(p->vars[i],s))return i;return -1;}
static char *expr(Parser *p);
static char *primary(Parser *p){if(p->failed)return "0";if(p->i<p->n&&!strcmp(p->t[p->i].name,"NUMBER")){char *v=(char*)kind(p);p->i++;return v;}if(p->i<p->n&&!strcmp(p->t[p->i].name,"IDENT")){const RTToken *t=&p->t[p->i++];if(findvar(p,t->lexeme)<0){fprintf(stderr,"semantic error at %d:%d: '%s' used before declaration\n",t->line,t->column,t->lexeme);p->failed=1;return "0";}return t->lexeme;}if(take(p,"(")){char *v=expr(p);expect(p,")");return v;}error(p,"expected number, variable, or parenthesized expression");return "0";}
static char *unary(Parser *p){if(take(p,"-")){char *a=unary(p);char *r=malloc(32);sprintf(r,"t%d",++p->temp);printf("  %s = - %s\n",r,a);return r;}return primary(p);}
static char *term(Parser *p){char *a=unary(p);while(!p->failed&&(is(p,"*")||is(p,"/"))){char op=*kind(p);p->i++;char *b=unary(p),*r=malloc(32);sprintf(r,"t%d",++p->temp);printf("  %s = %s %c %s\n",r,a,op,b);a=r;}return a;}
static char *add(Parser *p){char *a=term(p);while(!p->failed&&(is(p,"+")||is(p,"-"))){char op=*kind(p);p->i++;char *b=term(p),*r=malloc(32);sprintf(r,"t%d",++p->temp);printf("  %s = %s %c %s\n",r,a,op,b);a=r;}return a;}
static char *expr(Parser *p){char *a=add(p);if(!p->failed&&(is(p,"==")||is(p,"!="))){char *op=(char*)kind(p);p->i++;char *b=add(p),*r=malloc(32);sprintf(r,"t%d",++p->temp);printf("  %s = %s %s %s\n",r,a,op,b);a=r;}return a;}
static void block(Parser *p);
static void stmt(Parser *p){if(p->failed)return;if(take(p,"let")){if(!is_kind(p,"IDENT")){error(p,"expected variable name");return;}const RTToken *name=&p->t[p->i++];if(findvar(p,name->lexeme)>=0){fprintf(stderr,"semantic error at %d:%d: '%s' already declared\n",name->line,name->column,name->lexeme);p->failed=1;return;}if(p->nv>=512){error(p,"symbol table capacity exceeded");return;}snprintf(p->vars[p->nv++],128,"%s",name->lexeme);expect(p,"=");char *v=expr(p);expect(p,";");printf("  %s = %s\n",name->lexeme,v);return;}if(take(p,"print")){char *v=expr(p);expect(p,";");printf("  print %s\n",v);return;}if(take(p,"if")){expect(p,"(");char *c=expr(p);expect(p,")");int l1=++p->label,l2=++p->label;printf("  ifFalse %s goto L%d\n",c,l1);block(p);printf("  goto L%d\nL%d:\n",l2,l1);if(take(p,"else"))block(p);printf("L%d:\n",l2);return;}error(p,"expected let, print, or if statement");}
static void block(Parser *p){expect(p,"{");while(!p->failed&&p->i<p->n&&!is(p,"}"))stmt(p);expect(p,"}");}
int rt_compile(const RTToken *t,size_t n){Parser p={0};p.t=t;p.n=n;puts("Three-address code:");while(!p.failed&&p.i<p.n)stmt(&p);if(p.failed)return 0;puts("  halt");return 1;}

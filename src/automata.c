#include "regextool.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NMAX 12000
typedef struct { int eps[RT_MAX_RULES + 4], ne; unsigned char set[RT_ALPHABET]; int edge[RT_ALPHABET]; } NState;
typedef struct { int start, end; } Frag;
static NState ns[NMAX]; static int nn; static const char *rp; static char rerr[256];

static int node(void){ if(nn>=NMAX){snprintf(rerr,sizeof rerr,"NFA state limit (%d) exceeded",NMAX);return -1;} memset(&ns[nn],0,sizeof ns[nn]); for(int i=0;i<RT_ALPHABET;i++)ns[nn].edge[i]=-1; return nn++; }
static int eps(int a,int b){ if(a<0||b<0)return 0; if(ns[a].ne>=RT_MAX_RULES+4){snprintf(rerr,sizeof rerr,"too many epsilon edges");return 0;} ns[a].eps[ns[a].ne++]=b;return 1; }
static int esc(void){ int c=(unsigned char)*rp++; if(c=='n')return '\n'; if(c=='t')return '\t'; if(c=='r')return '\r'; if(c=='0')return 0; if(c=='x'){int a,b;if(!isxdigit((unsigned char)rp[0])||!isxdigit((unsigned char)rp[1])){snprintf(rerr,sizeof rerr,"expected two hex digits after \\\\x");return -1;}a=isdigit((unsigned char)rp[0])?rp[0]-'0':tolower((unsigned char)rp[0])-'a'+10;b=isdigit((unsigned char)rp[1])?rp[1]-'0':tolower((unsigned char)rp[1])-'a'+10;rp+=2;return a*16+b;} return c; }
static Frag expr(void);
static Frag atom(void){
  Frag f={-1,-1}; int s=node(),e=node(); if(s<0||e<0)return f;
  if(*rp=='('){rp++; f=expr(); if(*rp!=')'){snprintf(rerr,sizeof rerr,"expected ')' near %.20s",rp);return f;} rp++; return f;}
  if(*rp=='['){ unsigned char set[RT_ALPHABET]={0}; rp++; int invert=0;if(*rp=='^'){invert=1;rp++;} int any=0;
    while(*rp&&*rp!=']'){int lo;if(*rp=='\\'){rp++;lo=esc();}else lo=(unsigned char)*rp++; int hi=lo;
      if(*rp=='-'&&rp[1]&&rp[1]!=']'){rp++;if(*rp=='\\'){rp++;hi=esc();}else hi=(unsigned char)*rp++;if(hi<lo){snprintf(rerr,sizeof rerr,"reversed range in character class");return f;}}
      if(lo>=RT_ALPHABET||hi>=RT_ALPHABET){snprintf(rerr,sizeof rerr,"regex is ASCII only (0-127)");return f;} for(int c=lo;c<=hi;c++)set[c]=1;any=1;
    }
    if(*rp!=']'||!any){snprintf(rerr,sizeof rerr,"invalid or unclosed character class");return f;}rp++;if(invert)for(int c=0;c<RT_ALPHABET;c++)set[c]=!set[c];
    for(int c=0;c<RT_ALPHABET;c++){if(set[c])ns[s].edge[c]=e;}
    f.start=s;f.end=e;return f;
  }
  if(*rp=='.'){rp++;for(int c=0;c<RT_ALPHABET;c++)if(c!='\n')ns[s].edge[c]=e;f.start=s;f.end=e;return f;}
  if(*rp=='\\'){rp++;if(!*rp){snprintf(rerr,sizeof rerr,"trailing escape");return f;} int c=esc();if(c<0||c>=RT_ALPHABET){snprintf(rerr,sizeof rerr,"regex character outside ASCII range");return f;}ns[s].edge[c]=e;f.start=s;f.end=e;return f;}
  if(!*rp||strchr(")|*+?",*rp)){snprintf(rerr,sizeof rerr,"expected regex atom near %.20s",rp);return f;}
  int c=(unsigned char)*rp++;if(c>=RT_ALPHABET){snprintf(rerr,sizeof rerr,"regex is ASCII only (0-127)");return f;}ns[s].edge[c]=e;f.start=s;f.end=e;return f;
}
static Frag repeat(void){Frag f=atom();while(*rp=='*'||*rp=='+'||*rp=='?'){char op=*rp++;int s=node(),e=node();if(s<0||e<0)return f;
    if(op=='*'){eps(s,f.start);eps(s,e);eps(f.end,f.start);eps(f.end,e);}else if(op=='+'){eps(s,f.start);eps(f.end,f.start);eps(f.end,e);}else{eps(s,f.start);eps(s,e);eps(f.end,e);}f.start=s;f.end=e;}return f;}
static Frag concat(void){Frag f={-1,-1};int have=0;while(*rp&&*rp!=')'&&*rp!='|'){Frag g=repeat();if(g.start<0)return f;if(!have){f=g;have=1;}else{eps(f.end,g.start);f.end=g.end;}}if(!have){int s=node(),e=node();eps(s,e);f.start=s;f.end=e;}return f;}
static Frag expr(void){Frag f=concat();while(*rp=='|'){rp++;Frag g=concat();int s=node(),e=node();if(s<0||e<0)return f;eps(s,f.start);eps(s,g.start);eps(f.end,e);eps(g.end,e);f.start=s;f.end=e;}return f;}
static int compile_regex(const char *p,int *start,int *end,char *err,size_t cap){rp=p;rerr[0]=0;Frag f=expr();if(*rp&&!rerr[0])snprintf(rerr,sizeof rerr,"unexpected regex character '%c'",*rp);if(f.start<0||rerr[0]){snprintf(err,cap,"%s",rerr[0]?rerr:"invalid regular expression");return 0;}*start=f.start;*end=f.end;return 1;}
static int closure(const unsigned char *seed,unsigned char *out){int st[NMAX],top=0;if(seed!=out)memcpy(out,seed,(size_t)nn);for(int i=0;i<nn;i++)if(out[i])st[top++]=i;while(top){int s=st[--top];for(int j=0;j<ns[s].ne;j++){int t=ns[s].eps[j];if(!out[t]){out[t]=1;st[top++]=t;}}}return 1;}
static int same_set(const unsigned char *a,const unsigned char *b){return memcmp(a,b,(size_t)nn)==0;}
static int dfa_add(RTAutomaton *a,unsigned char sets[RT_MAX_STATES][NMAX],const unsigned char *set){for(int i=0;i<a->states;i++)if(same_set(sets[i],set))return i;if(a->states>=RT_MAX_STATES)return -1;int id=a->states++;memcpy(sets[id],set,(size_t)nn);for(int c=0;c<RT_ALPHABET;c++)a->trans[id][c]=-1;a->accept[id]=-1;return id;}

int rt_build(RTAutomaton *a,const char *path,char *err,size_t cap){
  memset(a,0,sizeof *a);FILE *fp=fopen(path,"r");if(!fp){snprintf(err,cap,"cannot open rules file '%s'",path);return 0;}
  int starts[RT_MAX_RULES],ends[RT_MAX_RULES];nn=0;char line[2048];int ln=0;
  while(fgets(line,sizeof line,fp)){ln++;char *p=line;while(isspace((unsigned char)*p))p++;if(!*p||*p=='#')continue;char *name=p;while(*p&&!isspace((unsigned char)*p))p++;if(!*p){snprintf(err,cap,"rules line %d: expected NAME and regex",ln);fclose(fp);return 0;}*p++=0;while(isspace((unsigned char)*p))p++;char *end=p+strlen(p);while(end>p&&isspace((unsigned char)end[-1]))*--end=0;if(a->rules>=RT_MAX_RULES){snprintf(err,cap,"too many rules (max %d)",RT_MAX_RULES);fclose(fp);return 0;}
    int s,e;if(!compile_regex(p,&s,&e,err,cap)){char detail[512];snprintf(detail,sizeof detail,"%s",err);snprintf(err,cap,"rules line %d (%s): %s",ln,name,detail);fclose(fp);return 0;}unsigned char mark[NMAX]={0},cl[NMAX];mark[s]=1;closure(mark,cl);int nullable=cl[e];if(nullable){snprintf(err,cap,"rules line %d (%s): token regex may not match empty text",ln,name);fclose(fp);return 0;}
    size_t namelen=strlen(name);if(namelen>=sizeof a->rule[a->rules].name){snprintf(err,cap,"rules line %d: token name is too long (max 63 characters)",ln);fclose(fp);return 0;}for(size_t k=0;k<namelen;k++)if(!(isalnum((unsigned char)name[k])||name[k]=='_')){snprintf(err,cap,"rules line %d: token name must contain only letters, digits, and underscores",ln);fclose(fp);return 0;}memcpy(a->rule[a->rules].name,name,namelen+1);a->rule[a->rules].pattern=(char*)malloc(strlen(p)+1);if(!a->rule[a->rules].pattern){snprintf(err,cap,"out of memory");fclose(fp);return 0;}strcpy(a->rule[a->rules].pattern,p);starts[a->rules]=s;ends[a->rules]=e;a->rules++;
  }fclose(fp);if(!a->rules){snprintf(err,cap,"rules file has no token rules");return 0;}
  int root=node();if(root<0){snprintf(err,cap,"NFA state limit exceeded");return 0;}for(int r=0;r<a->rules;r++)eps(root,starts[r]);unsigned char (*sets)[NMAX]=calloc(RT_MAX_STATES,sizeof *sets);if(!sets){snprintf(err,cap,"out of memory");return 0;}unsigned char initial[NMAX]={0};initial[root]=1;closure(initial,initial);dfa_add(a,sets,initial);
  for(int q=0;q<a->states;q++){
    for(int r=0;r<a->rules;r++)if(sets[q][ends[r]]){a->accept[q]=r;break;}
    for(int c=0;c<RT_ALPHABET;c++){unsigned char mov[NMAX]={0},cl[NMAX];for(int s=0;s<nn;s++)if(sets[q][s]&&ns[s].edge[c]>=0)mov[ns[s].edge[c]]=1;int nonempty=0;for(int s=0;s<nn;s++)if(mov[s]){nonempty=1;break;}if(!nonempty)continue;closure(mov,cl);int d=dfa_add(a,sets,cl);if(d<0){free(sets);snprintf(err,cap,"DFA state limit (%d) exceeded; simplify token patterns or increase RT_MAX_STATES",RT_MAX_STATES);return 0;}a->trans[q][c]=d;}
  }free(sets);return 1;
}

void rt_free_tokens(RTToken *t,size_t n){if(!t)return;for(size_t i=0;i<n;i++)free(t[i].lexeme);free(t);}
int rt_scan(const RTAutomaton *a,const char *src,RTToken **out,size_t *count,char *err,size_t cap){RTToken *v=calloc(RT_MAX_TOKENS,sizeof *v);if(!v){snprintf(err,cap,"out of memory");return 0;}size_t n=0,pos=0;int line=1,col=1;while(src[pos]){size_t start=pos,best=pos;int startline=line,startcol=col,q=0,br=-1,bline=line,bcol=col,bl=line,bc=col;while(src[pos]){unsigned char ch=(unsigned char)src[pos];if(ch>=RT_ALPHABET)break;int d=a->trans[q][ch];if(d<0)break;q=d;pos++;if(a->accept[q]>=0){best=pos;br=a->accept[q];bl=bline;bc=bcol;}if(ch=='\n'){bline++;bcol=1;}else bcol++;}if(br<0){unsigned char bad=(unsigned char)src[start];snprintf(err,cap,"lexical error at %d:%d: unexpected byte 0x%02X",startline,startcol,bad);rt_free_tokens(v,n);return 0;}pos=best;line=bl;col=bc;for(size_t k=start;k<best;k++){if(src[k]=='\n'){line++;col=1;}else col++;}size_t len=best-start;int is_skip=!strcmp(a->rule[br].name,"SKIP");if(!is_skip){if(n>=RT_MAX_TOKENS){snprintf(err,cap,"token limit (%d) exceeded",RT_MAX_TOKENS);rt_free_tokens(v,n);return 0;}v[n].kind=br;snprintf(v[n].name,sizeof v[n].name,"%s",a->rule[br].name);v[n].lexeme=malloc(len+1);if(!v[n].lexeme){snprintf(err,cap,"out of memory");rt_free_tokens(v,n);return 0;}memcpy(v[n].lexeme,src+start,len);v[n].lexeme[len]=0;v[n].offset=start;v[n].line=bl;v[n].column=bc;n++;}if(!len){snprintf(err,cap,"internal error: zero-length token");rt_free_tokens(v,n);return 0;}}
  *out=v;*count=n;return 1;}
void rt_print_dfa(const RTAutomaton *a){printf("DFA: %d states, %d rules (ASCII 0..127)\n",a->states,a->rules);for(int q=0;q<a->states;q++){printf("S%-3d",q);if(a->accept[q]>=0)printf(" accept=%s",a->rule[a->accept[q]].name);putchar('\n');for(int c=0;c<RT_ALPHABET;c++)if(a->trans[q][c]>=0)printf("  %-4s -> S%d\n",c>=32&&c<127?(char[2]){(char)c,0}:"?",a->trans[q][c]);}}
int rt_emit_c(const RTAutomaton *a,const char *path,char *err,size_t cap){FILE *f=fopen(path,"w");if(!f){snprintf(err,cap,"cannot write '%s'",path);return 0;}fprintf(f,"/* Generated by REGEXTOOL. Include this C file or compile it separately. */\n#include <stddef.h>\n#include <stdlib.h>\n#include <stdio.h>\n#include <string.h>\n#define RT_STATES %d\n#define RT_RULES %d\n",a->states,a->rules);fprintf(f,"typedef struct { int kind; char name[64]; char *lexeme; size_t offset; int line,column; } RTToken;\n");fprintf(f,"static const short rt_transition[RT_STATES][128]={\n");for(int q=0;q<a->states;q++){fprintf(f,"{");for(int c=0;c<RT_ALPHABET;c++)fprintf(f,"%s%d",c?",":"",a->trans[q][c]);fprintf(f,"},\n");}fprintf(f,"};\nstatic const short rt_accept[RT_STATES]={");for(int q=0;q<a->states;q++)fprintf(f,"%s%d",q?",":"",a->accept[q]);fprintf(f,"};\nstatic const char *rt_names[RT_RULES]={");for(int r=0;r<a->rules;r++)fprintf(f,"%s\"%s\"",r?",":"",a->rule[r].name);fprintf(f,"};\n");
  fprintf(f,"int rt_scan(const char *src, RTToken **out, size_t *count){ size_t cap=64,n=0,pos=0; int line=1,col=1; RTToken *v=(RTToken*)calloc(cap,sizeof *v); if(!v)return 0; while(src[pos]){ size_t start=pos,best=pos; int q=0,br=-1,ln=line,cl=col,bl=line,bc=col; while(src[pos]){ unsigned char c=(unsigned char)src[pos]; if(c>=128||rt_transition[q][c]<0)break; q=rt_transition[q][c]; pos++; if(rt_accept[q]>=0){best=pos;br=rt_accept[q];bl=ln;bc=cl;} if(c=='\\n'){ln++;cl=1;}else cl++; } if(br<0){for(size_t i=0;i<n;i++)free(v[i].lexeme);free(v);return 0;} pos=best;line=bl;col=bc;for(size_t i=start;i<best;i++){if(src[i]=='\\n'){line++;col=1;}else col++;} size_t len=best-start; if(strcmp(rt_names[br],\"SKIP\")){if(n==cap){cap*=2;RTToken *w=(RTToken*)realloc(v,cap*sizeof *v);if(!w)return 0;v=w;}v[n].kind=br;v[n].lexeme=(char*)malloc(len+1);if(!v[n].lexeme)return 0;memcpy(v[n].lexeme,src+start,len);v[n].lexeme[len]=0;v[n].offset=start;v[n].line=bl;v[n].column=bc;n++;} } *out=v;*count=n;return 1;}\nvoid rt_free_tokens(RTToken *v,size_t n){if(v){for(size_t i=0;i<n;i++)free(v[i].lexeme);free(v);}}\n");fclose(f);return 1;}

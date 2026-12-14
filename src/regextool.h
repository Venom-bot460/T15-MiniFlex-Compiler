#ifndef REGEXTOOL_H
#define REGEXTOOL_H
#include <stddef.h>

#define RT_MAX_STATES 256
#define RT_ALPHABET 128
#define RT_MAX_RULES 64
#define RT_MAX_TOKENS 8192

typedef struct { int kind; char name[64]; char *lexeme; size_t offset; int line, column; } RTToken;
typedef struct { char name[64]; char *pattern; } RTRule;
typedef struct { int states, rules; int trans[RT_MAX_STATES][RT_ALPHABET]; int accept[RT_MAX_STATES]; RTRule rule[RT_MAX_RULES]; } RTAutomaton;

int rt_build(RTAutomaton *a, const char *path, char *err, size_t errcap);
int rt_scan(const RTAutomaton *a, const char *src, RTToken **out, size_t *count, char *err, size_t errcap);
void rt_free_tokens(RTToken *tokens, size_t count);
void rt_print_dfa(const RTAutomaton *a);
int rt_emit_c(const RTAutomaton *a, const char *path, char *err, size_t errcap);
int rt_compile(const RTToken *tokens, size_t count);

#endif

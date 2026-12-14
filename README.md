# REGEXTOOL — Group 15

REGEXTOOL is a small C implementation of the scanner-generation pipeline:

1. regular expressions → Thompson NFA
2. NFA → DFA by subset construction
3. DFA transition table → generated C scanner
4. generated scanner → tokenizer/parser/semantic checker/TAC for a tiny language

The project is self-contained and uses only the C standard library. DFA construction is capped at 256 states; exceeding the cap reports an error instead of exhausting memory. Minimization is not implemented; the explicit bound addresses state explosion as allowed by the brief.

## Build and quick run

Run `make`, then:

```sh
./regextool scan examples/tokens.rules examples/sample.rt
./regextool compile examples/tokens.rules examples/sample.rt
./regextool dfa examples/tokens.rules
./regextool emit examples/tokens.rules generated_scanner.c
```

On Windows with MinGW, use `mingw32-make` and run `regextool.exe`.

## Language

Programs use `let name = expression;`, `print expression;`, and `if (expression) { ... } else { ... }`. Expressions support integer/decimal numbers, variables, parentheses, unary minus, and `+ - * /` with conventional precedence. Values are numeric doubles. A variable must be declared before use. The scanner rules live in `examples/tokens.rules` and can be edited/reordered; longest match wins, with earlier rules winning equal-length ties.

## Regex notation

Supports grouping `(...)`, alternation `|`, concatenation, Kleene `*`, one-or-more `+`, optional `?`, character classes `[abc]`, ranges `[a-z]`, negated classes `[^0-9]`, dot `.`, escapes (`\n`, `\t`, `\r`, `\\`), and epsilon `ε`. Empty alternatives are accepted. Matching is byte/ASCII based; character classes and dot are compiled over bytes 0–127. Token patterns cannot match the empty string.

Each nonblank rules file line is `TOKEN_NAME REGEX`. A token named `SKIP` is recognized but omitted from output (used for whitespace and comments).

## Commands

- `scan RULES SOURCE`: print each token with line and column; lexical errors fail the command.
- `dfa RULES`: print the combined DFA state table and accepting token names.
- `emit RULES OUT.c`: write a self-contained C scanner function and tables to `OUT.c`.
- `compile RULES SOURCE`: tokenize and compile the tiny language, then print three-address code. Reports lexical, syntax, and semantic errors with positions.

The generated scanner exposes `rt_scan(const char *src, RTToken **out, size_t *count)` and `rt_free_tokens(RTToken *, size_t)`. It returns `1` on success and `0` on a lexical error. Tokens include kind, lexeme, byte offset, line, and column.

## Grammar

```text
program    := statement* EOF
statement  := 'let' IDENT '=' expr ';'
            | 'print' expr ';'
            | 'if' '(' expr ')' block ('else' block)?
block      := '{' statement* '}'
expr       := equality
equality   := additive (('==' | '!=') additive)?
additive   := term (('+' | '-') term)*
term       := unary (('*' | '/') unary)*
unary      := '-' unary | primary
primary    := NUMBER | IDENT | '(' expr ')'
```

## Project map

- `src/automata.c`: regex parser, Thompson NFA, epsilon-closure/subset construction, table output, C scanner emitter.
- `src/compiler.c`: scanner integration, recursive-descent parser, symbol table/type checks, three-address code.
- `src/main.c`: CLI and diagnostics.
- `examples/`: token rules and valid/invalid programs.
- `docs/`: implementation notes and hand-checkable automata walkthrough.

This is a compact teaching implementation; it does not perform optimization or machine-code generation. The scanner-generation and front-end pipeline are executable, while the shared assignment asks the group to extend the tiny compiler through the remaining course phases.

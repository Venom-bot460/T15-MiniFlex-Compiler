# MiniLang Grammar Analysis

## 1. Grammar (EBNF)

```text
Program     -> StmtList
StmtList    -> Stmt StmtList | ε
Stmt        -> let IDENT = Expr ;
             | IDENT = Expr ;
             | print Expr ;
             | if ( Expr ) Block ElseOpt
             | while ( Expr ) Block
             | Block
ElseOpt     -> else Block | ε
Block       -> { StmtList }
Expr        -> Add CompareTail
CompareTail -> (== | != | < | <= | > | >=) Add | ε
Add         -> Term AddTail
AddTail     -> (+ | -) Term AddTail | ε
Term        -> Unary TermTail
TermTail    -> (* | /) Unary TermTail | ε
Unary       -> - Unary | Primary
Primary     -> NUMBER | IDENT | ( Expr )
```

The grammar separates precedence levels. `*` and `/` bind more tightly than `+` and `-`; comparisons have lower precedence than arithmetic. The parser permits at most one comparison operator per expression.

## 2. FIRST sets

- FIRST(Program) = { `let`, IDENT, `print`, `if`, `while`, `{`, ε }
- FIRST(StmtList) = { `let`, IDENT, `print`, `if`, `while`, `{`, ε }
- FIRST(Stmt) = { `let`, IDENT, `print`, `if`, `while`, `{` }
- FIRST(ElseOpt) = { `else`, ε }
- FIRST(Block) = { `{` }
- FIRST(Expr) = { `-`, NUMBER, IDENT, `(` }
- FIRST(CompareTail) = { `==`, `!=`, `<`, `<=`, `>`, `>=`, ε }
- FIRST(Add) = { `-`, NUMBER, IDENT, `(` }
- FIRST(AddTail) = { `+`, `-`, ε }
- FIRST(Term) = { `-`, NUMBER, IDENT, `(` }
- FIRST(TermTail) = { `*`, `/`, ε }
- FIRST(Unary) = { `-`, NUMBER, IDENT, `(` }
- FIRST(Primary) = { NUMBER, IDENT, `(` }

## 3. FOLLOW sets

- FOLLOW(Program) = { EOF }
- FOLLOW(StmtList) = { `}`, EOF }
- FOLLOW(Stmt) = { `let`, IDENT, `print`, `if`, `while`, `{`, `}`, EOF }
- FOLLOW(ElseOpt) = { `let`, IDENT, `print`, `if`, `while`, `{`, `}`, EOF }
- FOLLOW(Block) = { `else`, `let`, IDENT, `print`, `if`, `while`, `{`, `}`, EOF }
- FOLLOW(Expr) = { `;`, `)` }
- FOLLOW(CompareTail) = { `;`, `)` }
- FOLLOW(Add) = { `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }
- FOLLOW(AddTail) = { `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }
- FOLLOW(Term) = { `+`, `-`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }
- FOLLOW(TermTail) = { `+`, `-`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }
- FOLLOW(Unary) = { `*`, `/`, `+`, `-`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }
- FOLLOW(Primary) = { `*`, `/`, `+`, `-`, `==`, `!=`, `<`, `<=`, `>`, `>=`, `;`, `)` }

## 4. Predictive parsing considerations

The grammar removes left recursion from additive and multiplicative expressions by using tail nonterminals. The parser is recursive descent: `parse_compare` calls `parse_add`, which calls `parse_term`, then `parse_unary`, then `parse_primary`. This call hierarchy directly implements operator precedence.

The optional `else` is recognized after parsing the `if` block. Blocks delimit statement sequences and are also the units of lexical scope during semantic analysis.

## 5. AST representation

Expression nodes are numbers, identifiers, unary operations or binary operations. Statement nodes are declarations, assignments, print statements, blocks, conditionals and loops. `compile` prints the constructed AST, including resolved variable slots and Sethi–Ullman labels, before showing intermediate code.

## 6. Example leftmost derivation

For the expression statement `print 3 + 4 * 2;`, the derivation follows the grammar's precedence levels:

```text
Stmt
=> print Expr ;
=> print Add CompareTail ;
=> print Term AddTail CompareTail ;
=> print Unary TermTail AddTail CompareTail ;
=> print Primary TermTail AddTail CompareTail ;
=> print NUMBER TermTail AddTail CompareTail ;
=> print 3 AddTail CompareTail ;
=> print 3 + Term AddTail CompareTail ;
=> print 3 + Unary TermTail AddTail CompareTail ;
=> print 3 + Primary TermTail AddTail CompareTail ;
=> print 3 + 4 * Unary TermTail AddTail CompareTail ;
=> print 3 + 4 * 2 ;
```

The multiplication is grouped inside `Term` before addition is completed by `Add`. This is how the grammar encodes precedence rather than relying on an after-the-fact precedence correction.

## 7. Corresponding abstract syntax tree

The AST for the expression is:

```text
Print
└── Binary(+)
    ├── Number(3)
    └── Binary(*)
        ├── Number(4)
        └── Number(2)
```

The compiler's `compile` command prints the actual AST for the supplied source, including resolved variable slots, semantic expression types and Sethi–Ullman labels.

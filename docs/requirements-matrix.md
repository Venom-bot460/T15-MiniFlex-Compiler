# Project Requirements Coverage Matrix

This matrix maps the project implementation to the Topic 15 brief and the shared compiler-construction learning outcomes previously identified for this assignment. It is a technical implementation map, not a substitute for the lecturer's original PDF.

| Requirement area | Implementation evidence | Status / qualification |
|---|---|---|
| Regex token-rule input | `examples/tokens.rules`, `rt_build` | Implemented |
| Thompson NFA from scratch | `node`, `eps`, `atom`, `repeat`, `concat`, `expr` in `src/automata.c` | Implemented |
| NFA epsilon closure | `closure` | Implemented |
| Subset-construction DFA | `dfa_add`, `rt_build` | Implemented |
| DFA transition/accept tables | `RTAutomaton.trans`, `RTAutomaton.accept` | Implemented |
| DFA state explosion | 256-state explicit limit and diagnostic | Bounded; minimisation is not implemented |
| Generated scanner | `rt_emit_c` and generated-scanner harness tests | Implemented |
| Generated scanner drives compiler | Internal scanner feeds `rt_compile` | Implemented end-to-end |
| Grammar specification/analysis | EBNF, FIRST/FOLLOW documentation and `regextool grammar` | Implemented |
| Parsing | Recursive-descent parser builds AST | Implemented |
| AST / parse structure | Expression and statement nodes; AST printed by `compile` | Implemented |
| Semantic analysis | Scope-aware symbol table, declaration-before-use, duplicate checks, assignment validation | Implemented for numeric-only language |
| Intermediate code | Three-address-style instruction stream | Implemented |
| Basic blocks and CFG | Leaders, branch targets and successor reporting | Implemented |
| Optimisation | Constant folding/propagation and dead temporary elimination | Implemented; constant propagation is local to basic blocks |
| Code generation | Register-VM target instruction generation | Implemented for project VM, not native machine code |
| Sethi–Ullman | Expression labels guide child evaluation order | Implemented |
| Register allocation | Linear-scan reuse of temporary registers | Implemented for expression temporaries; variable slots persist |
| Runtime | Register VM with arithmetic, branches, print, halt and runtime guards | Implemented |
| Integration and testing | `make test`, generated-scanner harnesses and sanitizer target | Implemented; see test log/procedure |
| DFA minimisation | Not implemented | Explicitly disclosed; DFA state cap used |
| Native code generation | Not implemented | VM is the target architecture |

## Important scope note

The MiniLang subset is deliberately bounded: numeric variables, assignments, arithmetic, comparisons, `print`, `if/else`, `while`, braces and comments. Strings, arrays, functions, classes and user-defined types are outside this implementation. The project does not claim those features.

# Design notes and hand-checkable walkthrough

## Pipeline

Each token rule is parsed independently into a Thompson NFA fragment. Thompson construction uses two states for a literal, epsilon edges for concatenation, and wrapper/split states for alternation and repetition. The fragments are joined under one new start state. The accepting state for each fragment retains its rule number.

Subset construction starts with the epsilon-closure of the combined start state. For each reachable subset and each ASCII input byte, it follows all matching NFA edges, takes the epsilon-closure, and interns that subset as a DFA state. A DFA state's accepting rule is the lowest numbered accepting rule in the original rule list. At scan time the scanner remembers the last accepting state while it continues forward, implementing maximal munch; rule order resolves equal-length matches.

The generated scanner stores the DFA transition table and accepting-rule array as C constants. The runtime scanner uses those tables to recognize tokens; regex parsing and NFA construction are not needed in the generated program.

## Small hand calculation: a(b|c)*

Use these Thompson fragments:

1. a: state 0 --a--> state 1.
2. b: state 2 --b--> state 3; c: state 4 --c--> state 5.
3. Alternation b|c: new state 6 has epsilon edges to 2 and 4; states 3 and 5 lead by epsilon to new state 7.
4. Star: new state 8 has epsilon edges to 6 and 9; state 7 has epsilon edges back to 6 and to 9.
5. Concatenate with a: state 1 has an epsilon edge to 8. State 9 is accepting.

Subset construction begins at {0}. On a, it reaches {1,8,6,2,4,9} after epsilon closure, which is accepting because it contains 9. From that subset, b reaches a subset containing states 3, 6, 2, 4, 7, 9, and c reaches the corresponding subset containing 5; both remain accepting after closure. Thus a, ab, ac, abbc, and so on are accepted. b is rejected because no transition on b exists from the start subset.

This walkthrough is illustrative; DFA state numbering in the program follows its state-interning order and may differ.

## Limits and design decisions

- The alphabet is ASCII bytes 0–127. Non-ASCII input is a lexical error.
- The DFA has a hard cap of 256 states. If subset construction would exceed it, the tool fails clearly; patterns can be simplified or the bound raised.
- The scanner rejects nullable token rules to avoid zero-length-token loops.
- Longest match wins; ties go to the first rule. Put keywords before the general identifier rule.
- SKIP is an ordinary rule name with special behavior: its matches are consumed and omitted.
- The compiler demo uses numeric values and a flat symbol table. It produces TAC for declarations, arithmetic, printing, and if/else; the broader course pipeline is an extension point.

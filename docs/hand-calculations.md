# Hand Calculation: Thompson NFA and Subset DFA

This example illustrates the algorithm for the regular expression `a(b|c)*`. State names below are illustrative and need not match internal numeric IDs.

## 1. Thompson construction

- Build a literal fragment for `a`.
- Build literal fragments for `b` and `c`.
- Combine `b` and `c` with alternation: a new entry epsilon-branches to both literals, and both literal ends epsilon-join at a new exit.
- Apply Kleene star to that alternation: add a new entry and exit; the entry can bypass the repeated fragment or enter it; the repeated fragment's exit can loop or leave.
- Concatenate the `a` fragment with the starred fragment using an epsilon edge.

The language is `a`, `ab`, `ac`, `abb`, `abc`, `aca`, and so on: one initial `a`, followed by zero or more `b` or `c` bytes.

## 2. Subset construction (conceptual)

Let `ε-closure(S)` mean all states reachable from set S using only epsilon edges.

1. `D0 = ε-closure({NFA_start})`.
2. On input `a`, calculate `ε-closure(move(D0, a))`; call the resulting subset `D1`.
3. From `D1`, transitions on `b` and `c` return to the subset representing the repeated `(b|c)` fragment.
4. Any subset containing the NFA final state is accepting.
5. Reuse an existing DFA subset whenever the same set is reached again.

This is the key reason DFA construction terminates for finite input automata: a subset is inserted at most once. The worst-case number of possible subsets is exponential, so the implementation enforces a state cap.

## 3. Scanner trace

With rules:

```text
IF if
IDENT [a-z]+
SKIP [\\x20\\t\\r\\n]+
```

Input `if iffy` is scanned as:

| Start position | Candidate | Selected token | Reason |
|---|---|---|---|
| 1:1 | `if` | IF | IF and IDENT both accept length 2; IF appears first |
| 1:4 | `iffy` | IDENT | IDENT accepts a longer lexeme than IF |

The scanner's saved best-accepting position is what makes this behaviour possible.

## 4. Fully worked subset-construction example for `a|b`

The expression `a|b` is a compact example whose NFA and DFA can be listed completely.

### NFA states and transitions

| NFA state | Input/epsilon transition | Destination |
|---|---|---|
| q0 | ε | q1, q3 |
| q1 | `a` | q2 |
| q2 | ε | q5 |
| q3 | `b` | q4 |
| q4 | ε | q5 |
| q5 | — | accepting |

q0 is the NFA start state and q5 is the final state. The epsilon closure of the start is:

`D0 = ε-closure({q0}) = {q0, q1, q3}`.

### DFA transition calculations

- From D0 on `a`: `move(D0,a) = {q2}`; epsilon closure gives `D1 = {q2,q5}`.
- From D0 on `b`: `move(D0,b) = {q4}`; epsilon closure gives `D2 = {q4,q5}`.
- D1 and D2 have no outgoing transitions for this expression.

### DFA table

| DFA state | NFA subset | on `a` | on `b` | Accepting? |
|---|---|---|---|---|
| D0 | {q0,q1,q3} | D1 | D2 | No |
| D1 | {q2,q5} | — | — | Yes |
| D2 | {q4,q5} | — | — | Yes |

The accepting subsets are those containing q5. The DFA recognises exactly the one-character strings `a` and `b`.

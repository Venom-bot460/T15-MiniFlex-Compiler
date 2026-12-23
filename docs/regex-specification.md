# Regular-Expression and Token-Rule Specification

## Token-rule file

Each nonblank line contains a token name followed by one regular expression. Lines beginning with `#` after leading whitespace are comments. A token called `SKIP` is scanned but not returned to the parser.

Example:

```text
IF if
IDENT [A-Za-z_][A-Za-z0-9_]*
NUMBER [0-9]+(\.[0-9]+)?
ASSIGN =
EQ ==
SKIP [\x20\t\r\n]+
```

Rule order resolves ties only after longest-match selection. Thus `==` is selected over `=` because it is longer; if two rules accept the same lexeme length, the earlier rule wins.

## Supported syntax

| Syntax | Meaning |
|---|---|
| `a` | literal byte |
| `ab` | concatenation |
| `a|b` | alternation |
| `(ab)` | grouping |
| `a*` | zero or more |
| `a+` | one or more |
| `a?` | optional |
| `[abc]` | character class |
| `[a-z]` | inclusive range |
| `[^0-9]` | negated class over ASCII 0–127 |
| `.` | any ASCII byte except newline |
| `\n`, `\t`, `\r` | newline, tab, carriage return |
| `\xHH` | byte from two hexadecimal digits |

An empty alternative is represented by an empty regex branch, such as `a|` or `|a`; this is epsilon. A token rule whose complete language includes the empty string is rejected to prevent a scanner loop that consumes no input.

## Limits

- Alphabet: ASCII byte values 0 through 127.
- Maximum rules: `RT_MAX_RULES` (64).
- Maximum DFA states: `RT_MAX_STATES` (256).
- Maximum NFA states: 12,000.
- Maximum returned tokens: `RT_MAX_TOKENS` (8,192).
- Rule line buffer: 2,048 bytes; longer lines are rejected.

## Scanner contract

At each source offset, the scanner starts at DFA state zero and follows transitions while possible. It remembers the most recent accepting state. When a transition fails, it returns the longest remembered match. If no accepting state was reached, it reports a lexical error at the token's starting line and column. After selecting the token, it advances the source position only to the end of that accepted lexeme. This backtracking to the remembered best position is essential when a longer prefix was explored but did not accept.

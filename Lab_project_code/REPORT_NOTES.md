# Chatty - notes for the report

## Size
~1,750 lines of C across 7 modules (lexer, parser, interp, ast, value, common, main) plus 25 tests.

## Pipeline
source text -> lexer (tokens + line numbers) -> parser (syntax tree) -> interp (tree walk)
`chatty --tokens f.cht` and `chatty --tree f.cht` show the stages (good for screenshots;
`show 2 + 3 * 4` gives the precedence tree for section 3 of the report).

## Design choices worth explaining in the viva
- Parser: recursive descent, one function per grammar rule; precedence comes from which
  function calls which (or -> and -> not -> compare -> sum -> term -> unary -> postfix -> primary).
- Values: tagged union. eval() always returns a value the caller owns; reading a variable
  returns a deep copy, so there is never shared memory to track.
- Control flow: stop / skip / give back travel up as a Status flag (S_STOP, S_SKIP, S_GIVE), no longjmp.
- Scopes: a function gets a brand-new scope, so it cannot see outside variables.
- Errors: one function (chatty_error) prints "Oops (line N): ..." and exits with code 1.
- Safety: recursion depth limit (500), borrowed reads so `nums at i` doesn't copy the list.

## Spec gaps I had to decide (flip any of these if you disagree)
1. `ask x` creates x if it doesn't exist (the sample program needs this), otherwise overwrites it.
2. `repeat for each n in ...` creates n, or overwrites it if it already exists.
3. `+` with text joins only text and numbers; joining text with yeah/nope or a list is an error.
4. `size of` works only on lists, `length of` only on text.
5. Functions are registered when the `teach` line runs, so call them after defining them.
6. `let` inside a loop body fails on round 2 (the name already exists in that scope) - as the spec says.
7. Text can't be edited letter by letter (`set word at 0 to ...` is an error).
8. `random` needs whole numbers with a <= b.

## Limitations (for section 6)
Lists and call arguments must fit on one line; only one comparison per condition;
no chained `at` assignment (`set m at 0 at 1 to 5`); `add` only appends to a named variable;
no mutual-recursion issue at runtime, but a function must be taught before it is called.

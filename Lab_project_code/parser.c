/* parser.c - stage 2 of the interpreter.
   A recursive descent parser: one function per rule of the grammar in
   section 8 of the guide. Each function looks at the next token(s), decides
   what to do, and builds a syntax tree node. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "parser.h"
#include "common.h"

/* The parser's state: the tokens, where we are in them, and a few counters
   that let us give friendly errors ("stop" outside a loop, and so on). */
typedef struct {
    const Token *tokens;
    int pos;            /* index of the next token to look at            */
    int depth;          /* how many when/repeat/teach blocks we are in   */
    int loop_depth;     /* how many repeat loops we are inside           */
    int in_function;    /* 1 while parsing the body of a teach           */
} Parser;

static Node *parse_expr(Parser *p);
static Node *parse_statement(Parser *p);

/* ------------------------------------------------------------------ */
/* Small helpers for looking at tokens                                  */
/* ------------------------------------------------------------------ */

static const Token *peek(const Parser *p) { return &p->tokens[p->pos]; }

/* Returns the current token and moves on (never moves past the EOF token). */
static const Token *advance(Parser *p) {
    const Token *t = &p->tokens[p->pos];
    if (t->type != T_EOF) p->pos++;
    return t;
}

static int is_kw(const Token *t, const char *word) {
    return t->type == T_KEYWORD && strcmp(t->text, word) == 0;
}

static int is_sym(const Token *t, const char *sym) {
    return t->type == T_SYMBOL && strcmp(t->text, sym) == 0;
}

/* If the next token is this symbol, consume it and return 1. */
static int match_sym(Parser *p, const char *sym) {
    if (is_sym(peek(p), sym)) { advance(p); return 1; }
    return 0;
}

/* Describes a token for an error message. */
static const char *describe(const Token *t) {
    static char buf[160];
    if (t->type == T_NEWLINE) return "the end of the line";
    if (t->type == T_EOF)     return "the end of the program";
    snprintf(buf, sizeof buf, "\"%s\"", t->text);
    return buf;
}

/* Demands a keyword. 'where' finishes the message: expected "be" <where>. */
static void expect_kw(Parser *p, const char *word, const char *where) {
    if (!is_kw(peek(p), word))
        chatty_error(peek(p)->line, "expected \"%s\" %s", word, where);
    advance(p);
}

/* Demands a name and returns a copy of it. Reserved words get a special
   message, since "let size be 5" is an easy mistake to make. */
static char *expect_name(Parser *p, const char *where) {
    const Token *t = peek(p);
    if (t->type == T_KEYWORD)
        chatty_error(t->line, "\"%s\" is a reserved word, so it can't be used as a name", t->text);
    if (t->type != T_NAME)
        chatty_error(t->line, "expected a name %s", where);
    advance(p);
    return xstrdup(t->text);
}

/* A statement must be followed by a newline (one statement per line). */
static void end_of_line(Parser *p) {
    const Token *t = peek(p);
    if (t->type == T_NEWLINE) { advance(p); return; }
    if (t->type == T_EOF) return;
    chatty_error(t->line, "didn't expect %s here (one statement per line)", describe(t));
}

/* Demands the "end" that closes a when / repeat / teach block. */
static void expect_end(Parser *p, const char *what, int start_line) {
    const Token *t = peek(p);
    if (is_kw(t, "end")) { advance(p); end_of_line(p); return; }
    if (t->type == T_EOF)
        chatty_error(start_line, "this \"%s\" never gets its \"end\"", what);
    chatty_error(t->line, "expected \"end\" to finish the \"%s\" from line %d, but found %s",
                 what, start_line, describe(t));
}

/* ------------------------------------------------------------------ */
/* Expressions (lowest precedence first, as in the guide)               */
/* ------------------------------------------------------------------ */

/* args -> expr ( "," expr )*   Reads items up to and including 'close'.
   Used for function calls and for list literals. */
static void parse_args(Parser *p, Node *node, const char *close) {
    if (!is_sym(peek(p), close)) {
        do {
            node_add_kid(node, parse_expr(p));
        } while (match_sym(p, ","));
    }
    if (!is_sym(peek(p), close))
        chatty_error(peek(p)->line, "expected \"%s\" here but found %s", close, describe(peek(p)));
    advance(p);
}

/* primary -> NUMBER | STRING | yeah | nope | NAME | [list] | (expr)
            | size of primary | length of primary | builtin(args) */
static Node *parse_primary(Parser *p) {
    const Token *t = peek(p);
    Node *n;

    if (t->type == T_NUMBER) {
        advance(p);
        n = new_node(N_NUMBER, t->line);
        n->number = t->number;
        return n;
    }
    if (t->type == T_STRING) {
        advance(p);
        n = new_node(N_STRING, t->line);
        n->text = xstrdup(t->text);
        return n;
    }
    if (t->type == T_NAME) {
        advance(p);
        n = new_node(N_VAR, t->line);
        n->text = xstrdup(t->text);
        return n;
    }
    if (is_sym(t, "(")) {                          /* ( expr ) */
        advance(p);
        n = parse_expr(p);
        if (!is_sym(peek(p), ")"))
            chatty_error(peek(p)->line, "expected \")\" to close the bracket but found %s",
                         describe(peek(p)));
        advance(p);
        return n;
    }
    if (is_sym(t, "[")) {                          /* [ items ] */
        advance(p);
        n = new_node(N_LIST, t->line);
        parse_args(p, n, "]");
        return n;
    }
    if (t->type == T_KEYWORD) {
        if (is_kw(t, "yeah") || is_kw(t, "nope")) {
            advance(p);
            n = new_node(N_BOOL, t->line);
            n->number = is_kw(t, "yeah") ? 1 : 0;
            return n;
        }
        if (is_kw(t, "size") || is_kw(t, "length")) {   /* size of x */
            advance(p);
            n = new_node(is_kw(t, "size") ? N_SIZE : N_LENGTH, t->line);
            expect_kw(p, "of", "after \"size\" or \"length\"");
            n->a = parse_primary(p);
            return n;
        }
        if (is_builtin_name(t->text)) {                 /* random(1, 6) */
            int wanted = strcmp(t->text, "random") == 0 ? 2 : 1;
            advance(p);
            n = new_node(N_BUILTIN, t->line);
            n->text = xstrdup(t->text);
            if (!match_sym(p, "("))
                chatty_error(t->line, "expected \"(\" after \"%s\"", t->text);
            parse_args(p, n, ")");
            if (n->nkids != wanted)
                chatty_error(t->line, "\"%s\" needs %d value%s", t->text, wanted,
                             wanted == 1 ? "" : "s");
            return n;
        }
    }
    chatty_error(t->line, "expected a value but found %s", describe(t));
}

/* postfix -> primary ( "at" primary | "(" args ")" )*
   "nums at 0" is an index; "factorial(5)" is a call. */
static Node *parse_postfix(Parser *p) {
    Node *n = parse_primary(p);
    for (;;) {
        const Token *t = peek(p);
        if (is_kw(t, "at")) {
            advance(p);
            Node *idx = new_node(N_INDEX, t->line);
            idx->a = n;
            idx->b = parse_primary(p);
            n = idx;
        } else if (is_sym(t, "(")) {
            if (n->kind != N_VAR)
                chatty_error(t->line, "only a name can be called like a function");
            advance(p);
            n->kind = N_CALL;           /* the name node becomes a call node */
            parse_args(p, n, ")");
        } else {
            break;
        }
    }
    return n;
}

/* unary -> "-" unary | postfix */
static Node *parse_unary(Parser *p) {
    const Token *t = peek(p);
    if (is_sym(t, "-")) {
        advance(p);
        Node *n = new_node(N_NEG, t->line);
        n->a = parse_unary(p);
        return n;
    }
    return parse_postfix(p);
}

/* term -> unary ( ("*" | "/" | "%") unary )* */
static Node *parse_term(Parser *p) {
    Node *left = parse_unary(p);
    while (is_sym(peek(p), "*") || is_sym(peek(p), "/") || is_sym(peek(p), "%")) {
        const Token *t = advance(p);
        Node *n = new_node(N_BINARY, t->line);
        n->op = t->text[0] == '*' ? OP_MUL : t->text[0] == '/' ? OP_DIV : OP_MOD;
        n->a = left;
        n->b = parse_unary(p);
        left = n;
    }
    return left;
}

/* sum -> term ( ("+" | "-") term )* */
static Node *parse_sum(Parser *p) {
    Node *left = parse_term(p);
    while (is_sym(peek(p), "+") || is_sym(peek(p), "-")) {
        const Token *t = advance(p);
        Node *n = new_node(N_BINARY, t->line);
        n->op = t->text[0] == '+' ? OP_ADD : OP_SUB;
        n->a = left;
        n->b = parse_term(p);
        left = n;
    }
    return left;
}

/* If t is a comparison word, store its operator in *op and return 1. */
static int comparison_op(const Token *t, BinOp *op) {
    static const struct { const char *word; BinOp op; } table[] = {
        { "is", OP_IS }, { "isnt", OP_ISNT }, { "above", OP_ABOVE },
        { "below", OP_BELOW }, { "atleast", OP_ATLEAST }, { "atmost", OP_ATMOST }
    };
    if (t->type != T_KEYWORD) return 0;
    for (size_t i = 0; i < sizeof table / sizeof table[0]; i++)
        if (strcmp(t->text, table[i].word) == 0) { *op = table[i].op; return 1; }
    return 0;
}

/* compare -> sum [ comparison-word sum ]   (only one comparison, no chains) */
static Node *parse_compare(Parser *p) {
    Node *left = parse_sum(p);
    BinOp op;
    if (comparison_op(peek(p), &op)) {
        const Token *t = advance(p);
        Node *n = new_node(N_BINARY, t->line);
        n->op = op;
        n->a = left;
        n->b = parse_sum(p);
        BinOp ignored;
        if (comparison_op(peek(p), &ignored))
            chatty_error(peek(p)->line,
                         "can't chain comparisons, use and (like: a below b and b below c)");
        return n;
    }
    return left;
}

/* notexpr -> "not" notexpr | compare */
static Node *parse_not(Parser *p) {
    const Token *t = peek(p);
    if (is_kw(t, "not")) {
        advance(p);
        Node *n = new_node(N_NOT, t->line);
        n->a = parse_not(p);
        return n;
    }
    return parse_compare(p);
}

/* andexpr -> notexpr ( "and" notexpr )* */
static Node *parse_and(Parser *p) {
    Node *left = parse_not(p);
    while (is_kw(peek(p), "and")) {
        const Token *t = advance(p);
        Node *n = new_node(N_AND, t->line);
        n->a = left;
        n->b = parse_not(p);
        left = n;
    }
    return left;
}

/* orexpr -> andexpr ( "or" andexpr )* */
static Node *parse_or(Parser *p) {
    Node *left = parse_and(p);
    while (is_kw(peek(p), "or")) {
        const Token *t = advance(p);
        Node *n = new_node(N_OR, t->line);
        n->a = left;
        n->b = parse_and(p);
        left = n;
    }
    return left;
}

static Node *parse_expr(Parser *p) { return parse_or(p); }

/* ------------------------------------------------------------------ */
/* Statements                                                           */
/* ------------------------------------------------------------------ */

/* block -> statement*   Stops (without consuming) at "end", "otherwise"
   or the end of the program; the caller decides if that is allowed. */
static Node *parse_block(Parser *p, int line) {
    Node *block = new_node(N_BLOCK, line);
    for (;;) {
        while (peek(p)->type == T_NEWLINE) advance(p);        /* blank lines */
        const Token *t = peek(p);
        if (t->type == T_EOF || is_kw(t, "end") || is_kw(t, "otherwise")) break;
        node_add_kid(block, parse_statement(p));
    }
    return block;
}

/* let -> "let" NAME "be" expr */
static Node *parse_let(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_LET, kw->line);
    n->text = expect_name(p, "after \"let\"");
    expect_kw(p, "be", "after the name");
    n->a = parse_expr(p);
    end_of_line(p);
    return n;
}

/* set -> "set" NAME [ "at" expr ] "to" expr */
static Node *parse_set(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_SET, kw->line);
    n->text = expect_name(p, "after \"set\"");
    if (is_kw(peek(p), "at")) {
        advance(p);
        n->b = parse_expr(p);                    /* the position */
    }
    expect_kw(p, "to", n->b ? "after the position" : "after the name");
    n->a = parse_expr(p);
    end_of_line(p);
    return n;
}

/* show -> "show" expr ( "," expr )* */
static Node *parse_show(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_SHOW, kw->line);
    do {
        node_add_kid(n, parse_expr(p));
    } while (match_sym(p, ","));
    end_of_line(p);
    return n;
}

/* ask -> "ask" NAME */
static Node *parse_ask(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_ASK, kw->line);
    n->text = expect_name(p, "after \"ask\"");
    end_of_line(p);
    return n;
}

/* add -> "add" expr "to" NAME */
static Node *parse_add(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_ADD, kw->line);
    n->a = parse_expr(p);
    expect_kw(p, "to", "after the value");
    n->text = expect_name(p, "after \"to\"");
    end_of_line(p);
    return n;
}

/* when -> "when" expr block [ "otherwise" block ] "end" */
static Node *parse_when(Parser *p) {
    const Token *kw = advance(p);
    Node *n = new_node(N_WHEN, kw->line);
    n->a = parse_expr(p);
    end_of_line(p);
    p->depth++;
    n->b = parse_block(p, kw->line);
    if (is_kw(peek(p), "otherwise")) {
        advance(p);
        end_of_line(p);
        n->c = parse_block(p, kw->line);
    }
    p->depth--;
    expect_end(p, "when", kw->line);
    return n;
}

/* repeat -> "repeat" ( "while" expr | expr "times"
                      | "for" "each" NAME "in" expr ) block "end" */
static Node *parse_repeat(Parser *p) {
    const Token *kw = advance(p);
    Node *n;
    if (is_kw(peek(p), "while")) {
        advance(p);
        n = new_node(N_WHILE, kw->line);
        n->a = parse_expr(p);
    } else if (is_kw(peek(p), "for")) {
        advance(p);
        n = new_node(N_FOREACH, kw->line);
        expect_kw(p, "each", "after \"for\"");
        n->text = expect_name(p, "after \"each\"");
        expect_kw(p, "in", "after the name");
        n->a = parse_expr(p);
    } else {
        n = new_node(N_TIMES, kw->line);
        n->a = parse_expr(p);
        expect_kw(p, "times", "after the number");
    }
    end_of_line(p);
    p->depth++;
    p->loop_depth++;
    n->b = parse_block(p, kw->line);
    p->loop_depth--;
    p->depth--;
    expect_end(p, "repeat", kw->line);
    return n;
}

/* stop / skip (only legal inside a loop) */
static Node *parse_stop_or_skip(Parser *p) {
    const Token *kw = advance(p);
    if (p->loop_depth == 0)
        chatty_error(kw->line, "\"%s\" only works inside a repeat loop", kw->text);
    Node *n = new_node(is_kw(kw, "stop") ? N_STOP : N_SKIP, kw->line);
    end_of_line(p);
    return n;
}

/* teach -> "teach" NAME [ "with" NAME ( "," NAME )* ] block "end" */
static Node *parse_teach(Parser *p) {
    const Token *kw = advance(p);
    if (p->depth > 0)
        chatty_error(kw->line, "\"teach\" can only be used at the top level, not inside a block");
    Node *n = new_node(N_TEACH, kw->line);
    n->text = expect_name(p, "after \"teach\"");

    if (is_kw(peek(p), "with")) {
        advance(p);
        do {
            const Token *pt = peek(p);
            char *param = expect_name(p, "for the parameter");
            for (int i = 0; i < n->nparams; i++)
                if (strcmp(n->params[i], param) == 0)
                    chatty_error(pt->line, "the parameter \"%s\" is listed twice", param);
            n->params = xrealloc(n->params, sizeof(char *) * (size_t)(n->nparams + 1));
            n->params[n->nparams++] = param;
        } while (match_sym(p, ","));
    }
    end_of_line(p);

    p->depth++;
    p->in_function = 1;
    n->b = parse_block(p, kw->line);
    p->in_function = 0;
    p->depth--;
    expect_end(p, "teach", kw->line);
    return n;
}

/* giveback -> "give" "back" expr (only legal inside a teach) */
static Node *parse_give(Parser *p) {
    const Token *kw = advance(p);
    expect_kw(p, "back", "after \"give\"");
    if (!p->in_function)
        chatty_error(kw->line, "\"give back\" only works inside a teach block");
    Node *n = new_node(N_GIVE, kw->line);
    n->a = parse_expr(p);
    end_of_line(p);
    return n;
}

/* callstmt -> NAME "(" [ args ] ")" */
static Node *parse_callstmt(Parser *p) {
    const Token *name = advance(p);
    if (!is_sym(peek(p), "("))
        chatty_error(name->line,
                     "I don't know what to do with \"%s\" here (use let or set for variables)",
                     name->text);
    advance(p);
    Node *call = new_node(N_CALL, name->line);
    call->text = xstrdup(name->text);
    parse_args(p, call, ")");
    Node *n = new_node(N_CALLSTMT, name->line);
    n->a = call;
    end_of_line(p);
    return n;
}

/* statement -> let | set | show | ask | when | repeat | stop | skip
              | teach | giveback | add | callstmt */
static Node *parse_statement(Parser *p) {
    const Token *t = peek(p);
    if (t->type == T_KEYWORD) {
        const char *w = t->text;
        if (strcmp(w, "let") == 0)    return parse_let(p);
        if (strcmp(w, "set") == 0)    return parse_set(p);
        if (strcmp(w, "show") == 0)   return parse_show(p);
        if (strcmp(w, "ask") == 0)    return parse_ask(p);
        if (strcmp(w, "when") == 0)   return parse_when(p);
        if (strcmp(w, "repeat") == 0) return parse_repeat(p);
        if (strcmp(w, "stop") == 0 || strcmp(w, "skip") == 0) return parse_stop_or_skip(p);
        if (strcmp(w, "teach") == 0)  return parse_teach(p);
        if (strcmp(w, "give") == 0)   return parse_give(p);
        if (strcmp(w, "add") == 0)    return parse_add(p);
        chatty_error(t->line, "a statement can't start with \"%s\"", w);
    }
    if (t->type == T_NAME) return parse_callstmt(p);
    chatty_error(t->line, "a statement can't start with %s", describe(t));
}

/* program -> statement* */
Node *parse(const TokenList *tokens) {
    Parser p = { tokens->tokens, 0, 0, 0, 0 };
    Node *program = parse_block(&p, 1);
    const Token *t = peek(&p);
    if (t->type != T_EOF) {          /* a stray "end" or "otherwise" at the top */
        if (is_kw(t, "end"))
            chatty_error(t->line, "this \"end\" has nothing to close");
        chatty_error(t->line, "\"otherwise\" without a matching \"when\"");
    }
    return program;
}

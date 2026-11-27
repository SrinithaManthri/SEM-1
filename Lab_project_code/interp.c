/* interp.c - stage 3 of the interpreter.
   A tree-walking evaluator: eval() works out the value of an expression
   node, exec() runs a statement node.

   Ownership rule (keeps memory simple): eval() always returns a Value that
   the caller owns and must val_free(). Reading a variable returns a copy. */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "interp.h"
#include "common.h"
#include "value.h"

/* Deep recursion would overflow the C stack, so we stop politely instead.
   Kept modest so it is safe even where the C stack is small (e.g. Windows). */
#define MAX_CALL_DEPTH 500

/* ------------------------------------------------------------------ */
/* Scopes: a table of variable names to values                          */
/* ------------------------------------------------------------------ */

typedef struct { char *name; Value value; } Variable;

typedef struct {
    Variable *vars;
    int count;
    int capacity;
} Scope;

/* How a statement finished. Used instead of longjmp so the code stays
   easy to follow: stop / skip / give back travel up as a status flag. */
typedef enum { S_NORMAL, S_STOP, S_SKIP, S_GIVE } Status;

typedef struct {
    const Node **funcs;     /* every taught function (N_TEACH nodes)  */
    int nfuncs, capfuncs;
    Scope *current;         /* the scope the running code can see     */
    Value ret;              /* value carried by "give back"           */
    int depth;              /* how many function calls are active     */
} Interp;

static Value *scope_find(Scope *s, const char *name) {
    for (int i = 0; i < s->count; i++)
        if (strcmp(s->vars[i].name, name) == 0) return &s->vars[i].value;
    return NULL;
}

/* Adds a new variable; the scope takes ownership of v. */
static void scope_add(Scope *s, const char *name, Value v) {
    if (s->count == s->capacity) {
        s->capacity = s->capacity ? s->capacity * 2 : 8;
        s->vars = xrealloc(s->vars, sizeof(Variable) * (size_t)s->capacity);
    }
    s->vars[s->count].name = xstrdup(name);
    s->vars[s->count].value = v;
    s->count++;
}

static void scope_free(Scope *s) {
    for (int i = 0; i < s->count; i++) {
        free(s->vars[i].name);
        val_free(&s->vars[i].value);
    }
    free(s->vars);
}

/* Creates the variable, or replaces its value if it already exists. */
static void set_variable(Interp *in, const char *name, Value v) {
    Value *existing = scope_find(in->current, name);
    if (existing) { val_free(existing); *existing = v; }
    else scope_add(in->current, name, v);
}

/* ------------------------------------------------------------------ */
/* Type-checking helpers (all report errors in the Chatty style)        */
/* ------------------------------------------------------------------ */

static const char *expr_name(const Node *e) {
    return (e && e->kind == N_VAR) ? e->text : NULL;
}

/* "age" is text, I need a number here */
#if defined(__GNUC__)
__attribute__((noreturn))
#endif
static void type_error(int line, const char *name, const Value *v, const char *need) {
    if (name) chatty_error(line, "\"%s\" is %s, I need %s here", name, val_type_name(v), need);
    chatty_error(line, "this is %s, I need %s here", val_type_name(v), need);
}

static double need_number(const Value *v, const Node *e, int line) {
    if (v->type != V_NUMBER) type_error(line, expr_name(e), v, "a number");
    return v->number;
}

static int need_bool(const Value *v, const Node *e, int line) {
    if (v->type != V_BOOL) type_error(line, expr_name(e), v, "yeah or nope");
    return v->boolean;
}

/* Turns a position number into a C index, or stops with a friendly error. */
static int position(double d, int count, int is_text, int line) {
    if (d != floor(d)) chatty_error(line, "a position must be a whole number, not %g", d);
    if (d < 0 || d >= count) {
        if (is_text)
            chatty_error(line, "text has %d letter%s, so there is no letter %.0f",
                         count, count == 1 ? "" : "s", d);
        chatty_error(line, "list has %d item%s, so there is no item %.0f",
                     count, count == 1 ? "" : "s", d);
    }
    return (int)d;
}

/* ------------------------------------------------------------------ */
/* Expressions                                                          */
/* ------------------------------------------------------------------ */

static Value eval(Interp *in, const Node *n);
static Status exec_block(Interp *in, const Node *block);

/* Looks at a value without copying it when it is just a variable (so
   "nums at i" in a loop does not copy the whole list every time).
   The caller must val_free(tmp) afterwards; it is empty if we borrowed. */
static const Value *eval_borrow(Interp *in, const Node *e, Value *tmp) {
    *tmp = val_nothing();
    if (e->kind == N_VAR) {
        Value *v = scope_find(in->current, e->text);
        if (!v) chatty_error(e->line, "I don't know \"%s\"", e->text);
        return v;
    }
    *tmp = eval(in, e);
    return tmp;
}

/* One-letter text for item i of a text value. */
static Value letter_at(const char *s, int i) {
    char buf[2] = { s[i], '\0' };
    return val_text(buf);
}

/* Calls a user function and returns what it gave back (maybe nothing). */
static Value call_function(Interp *in, const Node *call) {
    const Node *fn = NULL;
    for (int i = 0; i < in->nfuncs; i++)
        if (strcmp(in->funcs[i]->text, call->text) == 0) { fn = in->funcs[i]; break; }
    if (!fn) chatty_error(call->line, "I don't know a function called \"%s\"", call->text);

    if (call->nkids != fn->nparams)
        chatty_error(call->line, "\"%s\" needs %d value%s but got %d", fn->text,
                     fn->nparams, fn->nparams == 1 ? "" : "s", call->nkids);
    if (in->depth >= MAX_CALL_DEPTH)
        chatty_error(call->line, "too many calls inside calls (does \"%s\" ever stop calling itself?)",
                     fn->text);

    /* Work out the arguments in the caller's scope first... */
    Value *args = xmalloc(sizeof(Value) * (size_t)(call->nkids + 1));
    for (int i = 0; i < call->nkids; i++) args[i] = eval(in, call->kids[i]);

    /* ...then give the function its own fresh scope with the parameters. */
    Scope scope = { NULL, 0, 0 };
    for (int i = 0; i < fn->nparams; i++) scope_add(&scope, fn->params[i], args[i]);
    free(args);

    Scope *saved = in->current;
    in->current = &scope;
    in->depth++;
    Status st = exec_block(in, fn->b);
    in->depth--;
    in->current = saved;

    Value result = val_nothing();
    if (st == S_GIVE) { result = in->ret; in->ret = val_nothing(); }
    scope_free(&scope);
    return result;
}

/* random(a, b), sqrt(x), round(x), absolute(x) */
static Value eval_builtin(Interp *in, const Node *n) {
    Value a = eval(in, n->kids[0]);
    double x = need_number(&a, n->kids[0], n->line);
    val_free(&a);

    if (strcmp(n->text, "random") == 0) {
        Value b = eval(in, n->kids[1]);
        double y = need_number(&b, n->kids[1], n->line);
        val_free(&b);
        if (x != floor(x) || y != floor(y))
            chatty_error(n->line, "random needs whole numbers");
        if (y < x)
            chatty_error(n->line, "random: the first number can't be bigger than the second");
        double span = y - x + 1;
        return val_number(x + floor(((double)rand() / ((double)RAND_MAX + 1.0)) * span));
    }
    if (strcmp(n->text, "sqrt") == 0) {
        if (x < 0) chatty_error(n->line, "can't take the square root of a negative number");
        return val_number(sqrt(x));
    }
    if (strcmp(n->text, "round") == 0) return val_number(round(x));
    return val_number(fabs(x));                      /* absolute */
}

/* + - * / % and the six comparison words */
static Value eval_binary(Interp *in, const Node *n) {
    Value l = eval(in, n->a);
    Value r = eval(in, n->b);
    Value result;

    if (n->op == OP_IS || n->op == OP_ISNT) {
        /* works on any values; different types are simply not equal */
        result = val_bool(val_equal(&l, &r) == (n->op == OP_IS));
    } else if (n->op >= OP_ABOVE) {
        /* above / below / atleast / atmost: two numbers or two texts */
        int cmp;
        if (l.type == V_NUMBER && r.type == V_NUMBER)
            cmp = (l.number > r.number) - (l.number < r.number);
        else if (l.type == V_TEXT && r.type == V_TEXT)
            cmp = strcmp(l.text, r.text);
        else
            chatty_error(n->line, "I can only compare two numbers or two texts, not %s and %s",
                         val_type_name(&l), val_type_name(&r));
        int yes = n->op == OP_ABOVE   ? cmp > 0
                : n->op == OP_BELOW   ? cmp < 0
                : n->op == OP_ATLEAST ? cmp >= 0
                :                       cmp <= 0;
        result = val_bool(yes);
    } else if (n->op == OP_ADD && (l.type == V_TEXT || r.type == V_TEXT)) {
        /* if either side is text, + joins; a number is turned into text */
        if ((l.type != V_TEXT && l.type != V_NUMBER) || (r.type != V_TEXT && r.type != V_NUMBER))
            chatty_error(n->line, "I can only join text with a number or text, not %s and %s",
                         val_type_name(&l), val_type_name(&r));
        char *ls = val_to_text(&l);
        char *rs = val_to_text(&r);
        char *joined = xmalloc(strlen(ls) + strlen(rs) + 1);
        strcpy(joined, ls);
        strcat(joined, rs);
        free(ls);
        free(rs);
        result = val_text_take(joined);
    } else {
        double x = need_number(&l, n->a, n->line);
        double y = need_number(&r, n->b, n->line);
        switch (n->op) {
        case OP_ADD: result = val_number(x + y); break;
        case OP_SUB: result = val_number(x - y); break;
        case OP_MUL: result = val_number(x * y); break;
        case OP_DIV:
            if (y == 0) chatty_error(n->line, "can't divide by zero");
            result = val_number(x / y);
            break;
        default:     /* OP_MOD */
            if (y == 0) chatty_error(n->line, "can't divide by zero");
            result = val_number(fmod(x, y));
            break;
        }
    }
    val_free(&l);
    val_free(&r);
    return result;
}

/* "nums at 2" for a list, or one letter of a text */
static Value eval_index(Interp *in, const Node *n) {
    Value tmp;
    const Value *base = eval_borrow(in, n->a, &tmp);
    Value idx = eval(in, n->b);
    double d = need_number(&idx, n->b, n->line);
    Value result;

    if (base->type == V_LIST) {
        result = val_copy(&base->items[position(d, base->count, 0, n->line)]);
    } else if (base->type == V_TEXT) {
        result = letter_at(base->text, position(d, (int)strlen(base->text), 1, n->line));
    } else {
        type_error(n->line, expr_name(n->a), base, "a list or text");
    }
    val_free(&idx);
    val_free(&tmp);
    return result;
}

static Value eval(Interp *in, const Node *n) {
    switch (n->kind) {
    case N_NUMBER: return val_number(n->number);
    case N_STRING: return val_text(n->text);
    case N_BOOL:   return val_bool((int)n->number);

    case N_VAR: {
        Value *v = scope_find(in->current, n->text);
        if (!v) chatty_error(n->line, "I don't know \"%s\"", n->text);
        return val_copy(v);
    }
    case N_LIST: {
        Value list = val_list();
        for (int i = 0; i < n->nkids; i++) list_append(&list, eval(in, n->kids[i]));
        return list;
    }
    case N_BINARY: return eval_binary(in, n);

    case N_AND:
    case N_OR: {
        /* short-circuit: the right side runs only if it can change the answer */
        Value l = eval(in, n->a);
        int lb = need_bool(&l, n->a, n->line);
        if (n->kind == N_AND && !lb) return val_bool(0);
        if (n->kind == N_OR && lb) return val_bool(1);
        Value r = eval(in, n->b);
        return val_bool(need_bool(&r, n->b, n->line));
    }
    case N_NOT: {
        Value v = eval(in, n->a);
        return val_bool(!need_bool(&v, n->a, n->line));
    }
    case N_NEG: {
        Value v = eval(in, n->a);
        return val_number(-need_number(&v, n->a, n->line));
    }
    case N_INDEX: return eval_index(in, n);

    case N_SIZE:
    case N_LENGTH: {
        Value tmp;
        const Value *v = eval_borrow(in, n->a, &tmp);
        Value result;
        if (n->kind == N_SIZE) {
            if (v->type != V_LIST) type_error(n->line, expr_name(n->a), v, "a list");
            result = val_number(v->count);
        } else {
            if (v->type != V_TEXT) type_error(n->line, expr_name(n->a), v, "text");
            result = val_number((double)strlen(v->text));
        }
        val_free(&tmp);
        return result;
    }
    case N_CALL: {
        Value v = call_function(in, n);
        if (v.type == V_NOTHING)
            chatty_error(n->line, "\"%s\" gave back nothing, so it can't be used as a value", n->text);
        return v;
    }
    case N_BUILTIN: return eval_builtin(in, n);

    default:
        chatty_error(n->line, "internal error: node %d is not an expression", (int)n->kind);
    }
}

/* ------------------------------------------------------------------ */
/* Statements                                                           */
/* ------------------------------------------------------------------ */

/* Reads one line from the user (no newline). Returns NULL at end of input. */
static char *read_line(void) {
    size_t cap = 64, len = 0;
    char *buf = xmalloc(cap);
    int c;
    fflush(stdout);                       /* make sure any prompt is visible */
    while ((c = getchar()) != EOF && c != '\n') {
        if (len + 1 >= cap) { cap *= 2; buf = xrealloc(buf, cap); }
        buf[len++] = (char)c;
    }
    if (c == EOF && len == 0) { free(buf); return NULL; }
    if (len > 0 && buf[len - 1] == '\r') len--;          /* Windows line ends */
    buf[len] = '\0';
    return buf;
}

/* Does the text look like a Chatty number? ( -?digits[.digits] ) */
static int looks_like_number(const char *s, double *out) {
    const char *p = s;
    while (*p == ' ' || *p == '\t') p++;
    const char *start = p;
    if (*p == '-') p++;
    if (*p < '0' || *p > '9') return 0;
    while (*p >= '0' && *p <= '9') p++;
    if (*p == '.') {
        p++;
        if (*p < '0' || *p > '9') return 0;
        while (*p >= '0' && *p <= '9') p++;
    }
    const char *end = p;
    while (*p == ' ' || *p == '\t') p++;
    if (*p != '\0') return 0;
    char *copy = xmalloc((size_t)(end - start) + 1);
    memcpy(copy, start, (size_t)(end - start));
    copy[end - start] = '\0';
    *out = strtod(copy, NULL);
    free(copy);
    return 1;
}

/* Runs a loop body once and says whether the loop should end. */
static int loop_should_end(Status st, Status *result) {
    if (st == S_STOP) { *result = S_NORMAL; return 1; }
    if (st == S_GIVE) { *result = S_GIVE;   return 1; }
    return 0;                                  /* normal or skip: keep going */
}

static Status exec(Interp *in, const Node *n) {
    switch (n->kind) {

    case N_LET: {
        if (scope_find(in->current, n->text))
            chatty_error(n->line, "\"%s\" already exists, use set to change it", n->text);
        scope_add(in->current, n->text, eval(in, n->a));
        return S_NORMAL;
    }

    case N_SET: {
        Value v = eval(in, n->a);
        Value *var = scope_find(in->current, n->text);
        if (!var) chatty_error(n->line, "I don't know \"%s\"", n->text);
        if (!n->b) {                                   /* set x to ... */
            val_free(var);
            *var = v;
        } else {                                       /* set list at i to ... */
            Value idx = eval(in, n->b);
            double d = need_number(&idx, n->b, n->line);
            if (var->type == V_TEXT)
                chatty_error(n->line, "can't change the letters of \"%s\" (text can't be edited)", n->text);
            if (var->type != V_LIST) type_error(n->line, n->text, var, "a list");
            int i = position(d, var->count, 0, n->line);
            val_free(&var->items[i]);
            var->items[i] = v;
            val_free(&idx);
        }
        return S_NORMAL;
    }

    case N_SHOW: {
        /* work out every value first, so an error never leaves half a line */
        char **parts = xmalloc(sizeof(char *) * (size_t)n->nkids);
        for (int i = 0; i < n->nkids; i++) {
            Value v = eval(in, n->kids[i]);
            parts[i] = val_to_text(&v);
            val_free(&v);
        }
        for (int i = 0; i < n->nkids; i++) {
            if (i > 0) putchar(' ');
            fputs(parts[i], stdout);
            free(parts[i]);
        }
        putchar('\n');
        free(parts);
        return S_NORMAL;
    }

    case N_ASK: {
        char *line = read_line();
        if (!line)
            chatty_error(n->line, "I tried to read a value for \"%s\" but there is no more input", n->text);
        double num;
        if (looks_like_number(line, &num)) { set_variable(in, n->text, val_number(num)); free(line); }
        else set_variable(in, n->text, val_text_take(line));
        return S_NORMAL;
    }

    case N_ADD: {
        Value v = eval(in, n->a);
        Value *list = scope_find(in->current, n->text);
        if (!list) chatty_error(n->line, "I don't know \"%s\"", n->text);
        if (list->type != V_LIST) type_error(n->line, n->text, list, "a list");
        list_append(list, v);
        return S_NORMAL;
    }

    case N_WHEN: {
        Value c = eval(in, n->a);
        if (need_bool(&c, n->a, n->line)) return exec_block(in, n->b);
        if (n->c) return exec_block(in, n->c);
        return S_NORMAL;
    }

    case N_WHILE: {
        Status result = S_NORMAL;
        for (;;) {
            Value c = eval(in, n->a);
            if (!need_bool(&c, n->a, n->line)) break;
            if (loop_should_end(exec_block(in, n->b), &result)) break;
        }
        return result;
    }

    case N_TIMES: {
        Value c = eval(in, n->a);
        double count = need_number(&c, n->a, n->line);
        if (count != floor(count) || count < 0)
            chatty_error(n->line, "repeat needs a whole number of times (0 or more), not %g", count);
        Status result = S_NORMAL;
        for (double i = 0; i < count; i++)
            if (loop_should_end(exec_block(in, n->b), &result)) break;
        return result;
    }

    case N_FOREACH: {
        /* loop over a private copy, so changing the list inside the loop is safe */
        Value coll = eval(in, n->a);
        if (coll.type != V_LIST && coll.type != V_TEXT)
            type_error(n->line, expr_name(n->a), &coll, "a list or text");
        int total = coll.type == V_LIST ? coll.count : (int)strlen(coll.text);
        Status result = S_NORMAL;
        for (int i = 0; i < total; i++) {
            Value item = coll.type == V_LIST ? val_copy(&coll.items[i]) : letter_at(coll.text, i);
            set_variable(in, n->text, item);
            if (loop_should_end(exec_block(in, n->b), &result)) break;
        }
        val_free(&coll);
        return result;
    }

    case N_STOP: return S_STOP;
    case N_SKIP: return S_SKIP;

    case N_TEACH: {
        for (int i = 0; i < in->nfuncs; i++)
            if (strcmp(in->funcs[i]->text, n->text) == 0)
                chatty_error(n->line, "a function called \"%s\" already exists", n->text);
        if (in->nfuncs == in->capfuncs) {
            in->capfuncs = in->capfuncs ? in->capfuncs * 2 : 8;
            in->funcs = xrealloc(in->funcs, sizeof(Node *) * (size_t)in->capfuncs);
        }
        in->funcs[in->nfuncs++] = n;
        return S_NORMAL;
    }

    case N_GIVE:
        in->ret = eval(in, n->a);
        return S_GIVE;

    case N_CALLSTMT: {
        Value v = call_function(in, n->a);     /* the result is thrown away */
        val_free(&v);
        return S_NORMAL;
    }

    case N_BLOCK: return exec_block(in, n);

    default:
        chatty_error(n->line, "internal error: node %d is not a statement", (int)n->kind);
    }
}

/* Runs statements in order; stops early if one says stop / skip / give back. */
static Status exec_block(Interp *in, const Node *block) {
    for (int i = 0; i < block->nkids; i++) {
        Status st = exec(in, block->kids[i]);
        if (st != S_NORMAL) return st;
    }
    return S_NORMAL;
}

void run_program(const Node *program) {
    Scope global = { NULL, 0, 0 };
    Interp in = { NULL, 0, 0, &global, val_nothing(), 0 };
    exec_block(&in, program);
    scope_free(&global);
    free(in.funcs);
}

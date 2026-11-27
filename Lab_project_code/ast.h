/* ast.h - the syntax tree built by the parser and walked by the interpreter. */
#ifndef AST_H
#define AST_H

typedef enum {
    /* ---- expressions ---- */
    N_NUMBER,    /* number                         */
    N_STRING,    /* text                           */
    N_BOOL,      /* number = 1 (yeah) or 0 (nope)  */
    N_VAR,       /* text = variable name           */
    N_LIST,      /* kids = the items               */
    N_BINARY,    /* op, a = left, b = right        */
    N_AND,       /* a and b                        */
    N_OR,        /* a or b                         */
    N_NOT,       /* not a                          */
    N_NEG,       /* -a                             */
    N_INDEX,     /* a at b                         */
    N_SIZE,      /* size of a                      */
    N_LENGTH,    /* length of a                    */
    N_CALL,      /* text = function name, kids = arguments */
    N_BUILTIN,   /* text = random/sqrt/round/absolute, kids = arguments */
    /* ---- statements ---- */
    N_LET,       /* text = name, a = value                          */
    N_SET,       /* text = name, a = value, b = position (or NULL)  */
    N_SHOW,      /* kids = values to print                          */
    N_ASK,       /* text = name                                     */
    N_WHEN,      /* a = condition, b = then-block, c = else-block (or NULL) */
    N_WHILE,     /* a = condition, b = body                         */
    N_TIMES,     /* a = count, b = body                             */
    N_FOREACH,   /* text = loop variable, a = list/text, b = body   */
    N_STOP,
    N_SKIP,
    N_TEACH,     /* text = name, params, b = body                   */
    N_GIVE,      /* a = value                                       */
    N_ADD,       /* a = value, text = list name                     */
    N_CALLSTMT,  /* a = the N_CALL node                             */
    N_BLOCK      /* kids = statements                               */
} NodeKind;

typedef enum {
    OP_ADD, OP_SUB, OP_MUL, OP_DIV, OP_MOD,
    OP_IS, OP_ISNT, OP_ABOVE, OP_BELOW, OP_ATLEAST, OP_ATMOST
} BinOp;

/* One node type for everything keeps the code simple. Which fields are
   used depends on 'kind' (see the comments above). */
typedef struct Node {
    NodeKind kind;
    int line;                   /* for error messages */
    double number;
    char *text;
    BinOp op;
    struct Node *a, *b, *c;     /* child nodes */
    struct Node **kids;         /* list of children (statements, arguments, items) */
    int nkids;
    char **params;              /* function parameter names (N_TEACH) */
    int nparams;
} Node;

Node *new_node(NodeKind kind, int line);
void  node_add_kid(Node *parent, Node *kid);
void  node_free(Node *n);
void  node_print(const Node *n, int indent);   /* debug view: chatty --tree file.cht */

#endif

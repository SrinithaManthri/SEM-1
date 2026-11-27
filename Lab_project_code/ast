/* ast.c - creating, freeing and printing syntax tree nodes. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ast.h"
#include "common.h"

Node *new_node(NodeKind kind, int line) {
    Node *n = xmalloc(sizeof(Node));
    memset(n, 0, sizeof *n);
    n->kind = kind;
    n->line = line;
    return n;
}

void node_add_kid(Node *parent, Node *kid) {
    parent->kids = xrealloc(parent->kids, sizeof(Node *) * (size_t)(parent->nkids + 1));
    parent->kids[parent->nkids++] = kid;
}

void node_free(Node *n) {
    if (!n) return;
    free(n->text);
    node_free(n->a);
    node_free(n->b);
    node_free(n->c);
    for (int i = 0; i < n->nkids; i++) node_free(n->kids[i]);
    free(n->kids);
    for (int i = 0; i < n->nparams; i++) free(n->params[i]);
    free(n->params);
    free(n);
}

/* ---- printing the tree (handy for the report: the tree of 2 + 3 * 4) ---- */

static const char *op_symbol(BinOp op) {
    switch (op) {
        case OP_ADD: return "+";       case OP_SUB: return "-";
        case OP_MUL: return "*";       case OP_DIV: return "/";
        case OP_MOD: return "%";       case OP_IS: return "is";
        case OP_ISNT: return "isnt";   case OP_ABOVE: return "above";
        case OP_BELOW: return "below"; case OP_ATLEAST: return "atleast";
        case OP_ATMOST: return "atmost";
    }
    return "?";
}

void node_print(const Node *n, int indent) {
    for (int i = 0; i < indent; i++) printf("  ");

    switch (n->kind) {
        case N_NUMBER:   printf("Number %g\n", n->number); break;
        case N_STRING:   printf("Text \"%s\"\n", n->text); break;
        case N_BOOL:     printf("Bool %s\n", n->number ? "yeah" : "nope"); break;
        case N_VAR:      printf("Name %s\n", n->text); break;
        case N_LIST:     printf("List\n"); break;
        case N_BINARY:   printf("Binary %s\n", op_symbol(n->op)); break;
        case N_AND:      printf("And\n"); break;
        case N_OR:       printf("Or\n"); break;
        case N_NOT:      printf("Not\n"); break;
        case N_NEG:      printf("Negate\n"); break;
        case N_INDEX:    printf("Index (at)\n"); break;
        case N_SIZE:     printf("Size of\n"); break;
        case N_LENGTH:   printf("Length of\n"); break;
        case N_CALL:     printf("Call %s\n", n->text); break;
        case N_BUILTIN:  printf("Built-in %s\n", n->text); break;
        case N_LET:      printf("Let %s\n", n->text); break;
        case N_SET:      printf("Set %s%s\n", n->text, n->b ? " (at position)" : ""); break;
        case N_SHOW:     printf("Show\n"); break;
        case N_ASK:      printf("Ask %s\n", n->text); break;
        case N_WHEN:     printf("When%s\n", n->c ? " (with otherwise)" : ""); break;
        case N_WHILE:    printf("Repeat while\n"); break;
        case N_TIMES:    printf("Repeat times\n"); break;
        case N_FOREACH:  printf("Repeat for each %s\n", n->text); break;
        case N_STOP:     printf("Stop\n"); break;
        case N_SKIP:     printf("Skip\n"); break;
        case N_TEACH:
            printf("Teach %s(", n->text);
            for (int i = 0; i < n->nparams; i++)
                printf("%s%s", i ? ", " : "", n->params[i]);
            printf(")\n");
            break;
        case N_GIVE:     printf("Give back\n"); break;
        case N_ADD:      printf("Add to %s\n", n->text); break;
        case N_CALLSTMT: printf("Call statement\n"); break;
        case N_BLOCK:    printf("Block\n"); break;
    }

    if (n->a) node_print(n->a, indent + 1);
    if (n->b) node_print(n->b, indent + 1);
    if (n->c) node_print(n->c, indent + 1);
    for (int i = 0; i < n->nkids; i++) node_print(n->kids[i], indent + 1);
}

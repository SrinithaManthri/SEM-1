/* main.c - reads a .cht file and runs it through the pipeline:
   source text -> tokens (lexer) -> syntax tree (parser) -> result (interp).

   Usage:  chatty program.cht
           chatty --tokens program.cht    (show the tokens, for the report)
           chatty --tree program.cht      (show the syntax tree)          */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "common.h"
#include "lexer.h"
#include "parser.h"
#include "interp.h"

/* Reads a whole file into a malloc'd string. */
static char *read_file(const char *path) {
    FILE *f = fopen(path, "rb");
    if (!f) {
        fprintf(stderr, "Oops: I can't open \"%s\"\n", path);
        exit(1);
    }
    size_t cap = 4096, len = 0;
    char *buf = xmalloc(cap);
    size_t got;
    while ((got = fread(buf + len, 1, cap - len - 1, f)) > 0) {
        len += got;
        if (len + 1 >= cap) { cap *= 2; buf = xrealloc(buf, cap); }
    }
    buf[len] = '\0';
    fclose(f);
    return buf;
}

static void usage(void) {
    fprintf(stderr, "Usage: chatty [--tokens | --tree] program.cht\n");
    exit(1);
}

int main(int argc, char **argv) {
    int show_tokens = 0, show_tree = 0;
    const char *path = NULL;

    for (int i = 1; i < argc; i++) {
        if (strcmp(argv[i], "--tokens") == 0) show_tokens = 1;
        else if (strcmp(argv[i], "--tree") == 0) show_tree = 1;
        else if (!path) path = argv[i];
        else usage();
    }
    if (!path) usage();

    char *source = read_file(path);
    srand((unsigned)time(NULL));                 /* for random(a, b) */

    TokenList tokens = lex(source);
    if (show_tokens) {
        tokens_print(&tokens);
    } else {
        Node *program = parse(&tokens);
        if (show_tree) node_print(program, 0);
        else run_program(program);
        node_free(program);
    }
    tokens_free(&tokens);
    free(source);
    return 0;
}

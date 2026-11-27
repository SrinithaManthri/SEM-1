/* common.c - error reporting and safe memory helpers. */
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "common.h"

void chatty_error(int line, const char *fmt, ...) {
    va_list args;
    fflush(stdout);                      /* so earlier output appears first */
    fprintf(stderr, "Oops (line %d): ", line);
    va_start(args, fmt);
    vfprintf(stderr, fmt, args);
    va_end(args);
    fprintf(stderr, "\n");
    exit(1);                             /* non-zero exit code on error */
}

void *xmalloc(size_t n) {
    void *p = malloc(n ? n : 1);
    if (!p) { fprintf(stderr, "Oops: out of memory\n"); exit(1); }
    return p;
}

void *xrealloc(void *p, size_t n) {
    void *q = realloc(p, n ? n : 1);
    if (!q) { fprintf(stderr, "Oops: out of memory\n"); exit(1); }
    return q;
}

char *xstrdup(const char *s) {
    size_t len = strlen(s);
    char *copy = xmalloc(len + 1);
    memcpy(copy, s, len + 1);
    return copy;
}

/* common.h - error reporting and safe memory helpers shared by every stage. */
#ifndef COMMON_H
#define COMMON_H

#include <stddef.h>

/* Prints "Oops (line N): message" and stops the program with exit code 1.
   Every stage (lexer, parser, evaluator) reports errors through this one
   function, so the error style is always the same (guide section 9). */
#if defined(__GNUC__)
__attribute__((noreturn, format(printf, 2, 3)))
#endif
void chatty_error(int line, const char *fmt, ...);

/* malloc / realloc / strdup that stop with a message if memory runs out. */
void *xmalloc(size_t n);
void *xrealloc(void *p, size_t n);
char *xstrdup(const char *s);

#endif

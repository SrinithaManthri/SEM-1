/* lexer.c - stage 1 of the interpreter.
   Reads characters and produces tokens, each with a line number.
   Skips "btw" comments and turns reserved words into keyword tokens. */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "lexer.h"
#include "common.h"

/* Reserved words (guide section 4). They can't be used as names. */
static const char *KEYWORDS[] = {
    "let", "be", "set", "to", "show", "ask", "when", "otherwise",
    "repeat", "while", "times", "for", "each", "in", "stop", "skip",
    "teach", "with", "give", "back", "add", "end", "and", "or", "not",
    "is", "isnt", "above", "below", "atleast", "atmost", "yeah", "nope",
    "size", "length", "of", "at", "btw", NULL
};

/* Built-in function names are reserved too. */
static const char *BUILTINS[] = { "random", "sqrt", "round", "absolute", NULL };

static int in_list(const char *word, const char **list) {
    for (int i = 0; list[i] != NULL; i++)
        if (strcmp(word, list[i]) == 0) return 1;
    return 0;
}

int is_builtin_name(const char *word) { return in_list(word, BUILTINS); }

/* Adds one token to the end of the list (the text is copied). */
static void add_token(TokenList *tl, TokenType type, const char *text,
                      double number, int line) {
    if (tl->count == tl->capacity) {
        tl->capacity = tl->capacity ? tl->capacity * 2 : 64;
        tl->tokens = xrealloc(tl->tokens, sizeof(Token) * (size_t)tl->capacity);
    }
    Token *t = &tl->tokens[tl->count++];
    t->type = type;
    t->text = xstrdup(text);
    t->number = number;
    t->line = line;
}

/* Copies text between p and q into a new string. */
static char *slice(const char *p, const char *q) {
    size_t len = (size_t)(q - p);
    char *s = xmalloc(len + 1);
    memcpy(s, p, len);
    s[len] = '\0';
    return s;
}

/* Reads a "quoted text" starting at the opening quote. Supports \" and \n.
   Moves *pp to just after the closing quote and returns the contents. */
static char *lex_string(const char **pp, int line) {
    const char *p = *pp + 1;                 /* skip opening quote */
    const char *q = p;

    /* First find the closing quote (a backslash protects the next char). */
    while (*q && *q != '"' && *q != '\n') {
        if (*q == '\\' && q[1] && q[1] != '\n') q++;
        q++;
    }
    if (*q != '"') chatty_error(line, "this text is missing its closing quote");

    /* Then copy it, turning escapes into real characters. */
    char *out = xmalloc((size_t)(q - p) + 1);
    int n = 0;
    while (p < q) {
        if (*p == '\\') {
            p++;
            if (*p == '"')      out[n++] = '"';
            else if (*p == 'n') out[n++] = '\n';
            else chatty_error(line, "I don't know the escape \\%c in text (use \\\" or \\n)", *p);
            p++;
        } else {
            out[n++] = *p++;
        }
    }
    out[n] = '\0';
    *pp = q + 1;                             /* skip closing quote */
    return out;
}

TokenList lex(const char *source) {
    TokenList tl = { NULL, 0, 0 };
    const char *p = source;
    int line = 1;

    while (*p) {
        unsigned char c = (unsigned char)*p;

        if (c == '\n') {                                   /* end of statement */
            add_token(&tl, T_NEWLINE, "newline", 0, line);
            line++;
            p++;
        } else if (c == ' ' || c == '\t' || c == '\r') {   /* whitespace */
            p++;
        } else if (isdigit(c)) {                           /* number */
            const char *start = p;
            while (isdigit((unsigned char)*p)) p++;
            if (*p == '.' && isdigit((unsigned char)p[1])) {
                p++;
                while (isdigit((unsigned char)*p)) p++;
            }
            char *word = slice(start, p);
            add_token(&tl, T_NUMBER, word, strtod(word, NULL), line);
            free(word);
        } else if (isalpha(c) || c == '_') {               /* name or keyword */
            const char *start = p;
            while (isalnum((unsigned char)*p) || *p == '_') p++;
            char *word = slice(start, p);
            if (strcmp(word, "btw") == 0) {
                while (*p && *p != '\n') p++;              /* comment: skip the rest of the line */
            } else if (in_list(word, KEYWORDS) || is_builtin_name(word)) {
                add_token(&tl, T_KEYWORD, word, 0, line);
            } else {
                add_token(&tl, T_NAME, word, 0, line);
            }
            free(word);
        } else if (c == '"') {                             /* text */
            char *s = lex_string(&p, line);
            add_token(&tl, T_STRING, s, 0, line);
            free(s);
        } else if (strchr("+-*/%()[],", c)) {              /* symbol */
            char sym[2] = { (char)c, '\0' };
            add_token(&tl, T_SYMBOL, sym, 0, line);
            p++;
        } else {
            chatty_error(line, "I don't understand the character '%c'", c);
        }
    }

    add_token(&tl, T_NEWLINE, "newline", 0, line);   /* last line always ends */
    add_token(&tl, T_EOF, "end of program", 0, line);
    return tl;
}

void tokens_free(TokenList *tl) {
    for (int i = 0; i < tl->count; i++) free(tl->tokens[i].text);
    free(tl->tokens);
    tl->tokens = NULL;
    tl->count = tl->capacity = 0;
}

void tokens_print(const TokenList *tl) {
    static const char *names[] = { "NUMBER", "STRING", "NAME", "KEYWORD",
                                   "SYMBOL", "NEWLINE", "EOF" };
    printf("line  type     text\n");
    for (int i = 0; i < tl->count; i++) {
        const Token *t = &tl->tokens[i];
        printf("%-5d %-8s %s\n", t->line, names[t->type], t->text);
    }
}

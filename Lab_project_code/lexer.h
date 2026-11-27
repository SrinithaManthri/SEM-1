/* lexer.h - stage 1: turns source text into a list of tokens. */
#ifndef LEXER_H
#define LEXER_H

typedef enum {
    T_NUMBER,     /* 5  4.5            */
    T_STRING,     /* "hello"           */
    T_NAME,       /* side, total, x_1  */
    T_KEYWORD,    /* let, show, when ... (and the built-in names) */
    T_SYMBOL,     /* + - * / % ( ) [ ] , */
    T_NEWLINE,    /* end of a line     */
    T_EOF         /* end of the program */
} TokenType;

typedef struct {
    TokenType type;
    char *text;       /* the word / symbol / string contents (owned) */
    double number;    /* value, for T_NUMBER */
    int line;         /* line number, for error messages */
} Token;

typedef struct {
    Token *tokens;
    int count;
    int capacity;
} TokenList;

TokenList lex(const char *source);
void tokens_free(TokenList *list);
void tokens_print(const TokenList *list);   /* debug view: chatty --tokens file.cht */
int  is_builtin_name(const char *word);     /* random sqrt round absolute */

#endif

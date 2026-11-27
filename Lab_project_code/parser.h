/* parser.h - stage 2: turns the token list into a syntax tree. */
#ifndef PARSER_H
#define PARSER_H

#include "ast.h"
#include "lexer.h"

/* Parses a whole program. Returns an N_BLOCK node holding every top-level
   statement. On a syntax error it prints an "Oops (line N)" message and stops. */
Node *parse(const TokenList *tokens);

#endif

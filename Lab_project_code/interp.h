/* interp.h - stage 3: runs the syntax tree. */
#ifndef INTERP_H
#define INTERP_H

#include "ast.h"

/* Runs a whole program (the N_BLOCK returned by parse). On a runtime error
   it prints an "Oops (line N)" message and stops with a non-zero exit code. */
void run_program(const Node *program);

#endif

#ifndef FIRST_PASS_H
#define FIRST_PASS_H

#include "globals.h"
#include "symbol_table.h"
#include "code.h"

/*
 * Run the first pass on source file `filename`.
 * Builds the symbol table and partial code/data image.
 * Returns SUCCESS or FAILURE.
 */
int first_pass(const char *filename, SymbolTable *st, Memory *mem);

#endif /* FIRST_PASS_H */

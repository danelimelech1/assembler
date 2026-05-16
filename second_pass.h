#ifndef SECOND_PASS_H
#define SECOND_PASS_H

#include "globals.h"
#include "symbol_table.h"
#include "code.h"

/* External symbol reference (for .ext output file) */
typedef struct ExtRef {
    char         name[MAX_LABEL_LEN + 1];
    int          addr; /* address of the data word in code segment */
    struct ExtRef *next;
} ExtRef;

/*
 * Run the second pass on source file `filename`.
 * Completes code image, marks .entry symbols, collects extern refs.
 * Returns SUCCESS or FAILURE.
 */
int second_pass(const char *filename, SymbolTable *st, Memory *mem,
                ExtRef **ext_list);

void free_ext_list(ExtRef *list);

#endif /* SECOND_PASS_H */

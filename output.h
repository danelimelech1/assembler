#ifndef OUTPUT_H
#define OUTPUT_H

#include "globals.h"
#include "symbol_table.h"
#include "code.h"
#include "second_pass.h"

/*
 * Write the three output files (.ob, .ent, .ext) for a given source file.
 * base_name should be the source name WITHOUT extension (e.g. "prog" for prog.as).
 */
void write_output_files(const char *base_name, Memory *mem,
                        SymbolTable *st, ExtRef *ext_list);

#endif /* OUTPUT_H */

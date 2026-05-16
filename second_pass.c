#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "globals.h"
#include "utils.h"
#include "symbol_table.h"
#include "code.h"
#include "parser.h"
#include "second_pass.h"

static void add_ext_ref(ExtRef **list, const char *name, int addr) {
    ExtRef *ref = (ExtRef *)malloc(sizeof(ExtRef));
    if (!ref) return;
    strncpy(ref->name, name, MAX_LABEL_LEN);
    ref->name[MAX_LABEL_LEN] = '\0';
    ref->addr = addr;
    ref->next = *list;
    *list = ref;
}

/*
 * Encode a single operand's data word, store it at `addr` in the code image.
 * For relative addressing, `instr_addr` is the address of the first word of
 * the containing instruction.
 */
static void encode_operand_word(Operand *op, int addr, int instr_addr,
                                SymbolTable *st, Memory *mem,
                                ExtRef **ext_list,
                                const char *file, int lineno) {
    Symbol *sym;
    unsigned int word;

    switch (op->mode) {
        case MODE_IMMEDIATE:
            /* Already encoded in first pass; nothing to do */
            break;

        case MODE_DIRECT:
            sym = st_lookup(st, op->symbol);
            if (!sym) {
                report_errorf(file, lineno, "undefined symbol: %s", op->symbol);
                break;
            }
            if (sym->attributes & ATTR_EXTERN) {
                word = encode_direct(0, 1); /* value=0, external */
                mem_set_code(mem, addr, word);
                add_ext_ref(ext_list, op->symbol, addr);
            } else {
                word = encode_direct(sym->value, 0);
                mem_set_code(mem, addr, word);
            }
            break;

        case MODE_RELATIVE:
            sym = st_lookup(st, op->symbol);
            if (!sym) {
                report_errorf(file, lineno, "undefined symbol: %s", op->symbol);
                break;
            }
            if (sym->attributes & ATTR_EXTERN) {
                report_error(file, lineno,
                             "relative addressing cannot reference an external symbol");
                break;
            }
            {
                int dist = sym->value - instr_addr;
                word = encode_relative(dist);
                mem_set_code(mem, addr, word);
            }
            break;

        case MODE_REGISTER:
            /* No extra word for register mode */
            break;
    }
}

int second_pass(const char *filename, SymbolTable *st, Memory *mem,
                ExtRef **ext_list) {
    FILE      *fp;
    char       buf[MAX_LINE_LEN + 2];
    int        lineno = 0;
    int        cur_ic = INITIAL_IC; /* tracks IC position in the code image */
    ParsedLine line;

    fp = fopen(filename, "r");
    if (!fp) {
        fprintf(stderr, "Error: cannot open file '%s'\n", filename);
        g_has_errors = 1;
        return FAILURE;
    }

    while (fgets(buf, (int)sizeof(buf), fp)) {
        lineno++;

        if (strlen(buf) > MAX_LINE_LEN) {
            /* Skip over-long lines (already reported in first pass) */
            while (strlen(buf) == MAX_LINE_LEN + 1 && buf[MAX_LINE_LEN] != '\n') {
                if (!fgets(buf, (int)sizeof(buf), fp)) break;
            }
            continue;
        }

        if (!parse_line(buf, &line, filename, lineno))
            continue;

        if (line.kind == 0)
            continue;

        /* ---- Directive ---- */
        if (line.kind == 1) {
            if (line.dir_type == DIR_ENTRY) {
                /* Mark symbol as entry */
                Symbol *sym = st_lookup(st, line.dir_sym);
                if (!sym) {
                    report_errorf(filename, lineno,
                                  ".entry refers to undefined symbol: %s",
                                  line.dir_sym);
                } else {
                    sym->attributes |= ATTR_ENTRY;
                }
            }
            /* Other directives don't affect the code image */
            continue;
        }

        /* ---- Instruction ---- */
        if (line.kind == 2) {
            const InstrInfo *instr = line.instr;
            Operand *ops = line.ops;
            int instr_addr = cur_ic;
            int word_addr;

            /* Advance past first word */
            cur_ic++;
            word_addr = cur_ic;

            if (instr->nops == 2) {
                /* src operand */
                if (ops[0].mode != MODE_REGISTER && ops[0].mode != MODE_IMMEDIATE) {
                    encode_operand_word(&ops[0], word_addr, instr_addr,
                                       st, mem, ext_list, filename, lineno);
                }
                if (ops[0].mode != MODE_REGISTER)
                    cur_ic++;

                word_addr = cur_ic;

                /* dst operand */
                if (ops[1].mode != MODE_REGISTER && ops[1].mode != MODE_IMMEDIATE) {
                    encode_operand_word(&ops[1], word_addr, instr_addr,
                                       st, mem, ext_list, filename, lineno);
                }
                if (ops[1].mode != MODE_REGISTER)
                    cur_ic++;

            } else if (instr->nops == 1) {
                /* single operand (destination) */
                if (ops[0].mode != MODE_REGISTER && ops[0].mode != MODE_IMMEDIATE) {
                    encode_operand_word(&ops[0], word_addr, instr_addr,
                                       st, mem, ext_list, filename, lineno);
                }
                if (ops[0].mode != MODE_REGISTER)
                    cur_ic++;
            }
        }
    }

    fclose(fp);
    return g_has_errors ? FAILURE : SUCCESS;
}

void free_ext_list(ExtRef *list) {
    ExtRef *p = list, *next;
    while (p) {
        next = p->next;
        free(p);
        p = next;
    }
}
